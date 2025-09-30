/*
	Copyright © 2018-2019 by Synamedia. All rights reserved

  P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#ifndef VGC_DRM_H_
#define VGC_DRM_H_


/*! @mainpage VGC DRM API - VideoGuard DRM API
*
******************
  @image html Synamedia_Logo.png

  @section Document Information & Copyright

        Document Title: VideoGuard DRM API   @n
        Document Number: VGDRM-API-2010    @n
        Revision: 3.00 @n
        Release date: 3 May 2016  @n
        Owner: Moti Glick  @n
        Writer: Moti Glick  @n
        Classification: Confidential    @n
        Restricted to: SYNAMEDIA & Approved Recipients  @n@n
        &copy;2014 SYNAMEDIA Systems, Inc. All rights reserved. @n@n
        
                
        SYNAMEDIA Systems, Inc. assumes no responsibility for errors or omissions that may appear in this publication. We reserve the right to change this publication at any time without notice. This document is not to be construed as conferring by implication, estoppel, or otherwise any license or right under any copyright or patent, whether or not the use of any information in this document employs an invention claimed in any existing or later issued patent.

        Information in this publication is subject to change without notice. No part of this publication may be reproduced or transmitted in any form, by photocopy, microfilm, xerography, or any other means, or incorporated into any information retrieval system, electronic or mechanical, for any purpose, without the express permission of SYNAMEDIA Systems, Inc.

 
  @section Scope
        This API describes the VideoGuard DRM application programming interface (API) between the VG DRM and high-level components. 
        The VG DRM is the resident SYNAMEDIA VideoGuard DRM software component. The VideoGuard Client (VGC) is a VG DRM client library providing the ability to communicate with the VG DRM from other processes.
        Although this API is used in various SYNAMEDIA middlewares, the main focus and examples are for Fusion.


 
*/

/** End of Main Page */

#include <stdint.h>
#include "vgc_platform.h"
#include "vgc_common.h"
#include "vgc_drm_status.h"
#include "vgc_in.h"

/**
* @addtogroup VGC_DRM_DECLARATION VGC DRM Definitions
* @{
**/

/** @addtogroup VGC_DRM_CONST Constants
*  @{
*/

#define VGC_DRM_ID_LEN                      8U      /*!< @brief Length of the IDs in the DRM system*/
#define VGC_DRM_KEY_SIZE                    16U     /*!< @brief Maximum Key size*/
#define VGC_DRM_MAX_CONTENT_KEYS            2U      /*!< @brief Maximum number of content keys in single license*/

#define VGC_DRM_INVALID_OBJECT_HANDLE       0U      /*!< @brief Invalid object handle for objects in VGC_DRM API*/

#define VGC_DRM_DEVICE_PROPERTIES_STR_MAX_LEN    DRM_DEVICE_PROPERTIES_STR_MAX_LEN      /*!< @brief maximum length of the device properties string.*/

#define VGC_DRM_VERSION_STRING_SIZE_MAX     256U    /*!< @brief Maximum size of the version string including NULL termination */
#define VGC_DRM_TIMESTAMP_STRING_SIZE_MAX   32U     /*!< @brief Maximum size of the timestamp string including NULL termination */

#define VGC_DRM_MAX_DEVICE_APP_NAME_LEN     100     /*!< @brief Maximum size of application release name set via VGC_DRM_Session_SetAppReleaseName */

/*
#define USERNAME_MAX_LENGTH     50
#define PASSWORD_MAX_LENGTH     50
#define FS_PATH_MAX_LENGTH      256
*/
#define VGC_DRM_LICENSE_IDENTIFIER_LEN      32U     /*!< @brief Length of license identifier*/
#define VGC_DRM_LICENSE_INFO_LEN            32U     /*!< @brief Length of license info blob*/
#define VGC_DRM_SUBLICENSE_INDEX_LEN        32U     /*!< @brief Length of sub-license index blob*/
#define VGC_DRM_MAX_LICENSE_BODY_LEN        102400U /*!< @brief Maximum length of license body */
#define VGC_DRM_TM_INFO_LEN                 2U      /*!< @brief Length of trick mode info */
#define VGC_DRM_DTCP_PCP_HEADER_LEN_MAX     34U     /*!< @brief DTCP PCP header size = 14 bytes, CMI size = 20 bytes */

#define VGC_DRM_MAX_STATUS_INFO_LEN         512U    /*!< @brief Maximum length of drm blob for status object */

#define VGC_DRM_GW_TOKEN_MAX_LEN            128U     /*!< @brief Maximum length of GW token */

#define VGC_DRM_CHUNK_PARAMS_MAX_URI_LENGTH 48U     /*!< @brief Maximum length of URI  */

#define VGC_DRM_STB_ID_LEN                  4U      /*!< @brief Length of the STB ID*/

#define	VGC_DRM_CHIP_ID_LEN					16U

#define VGC_DRM_VERSION_INVALID              0      /*!< @brief Invalid version */
#define VGC_DRM_VERSION_1                    1      /*!< @brief version 1 */    
#define VGC_DRM_VERSION_2                    2      /*!< @brief version 2 */


/** @}
*  @cond End of  VGC_DRM_CONST group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_MAINTENANCE_OPERATION Maintenance Operation Types
* @{
*/

#define VGC_DRM_MAINTENANCE_OPERATION_REFRESH_TIERS                     1U  /*!< @brief refresh the tier list*/
#define VGC_DRM_MAINTENANCE_OPERATION_PARTIAL_DEACTIVATION              2U  /*!< @brief remove all security data from DRM NV memory */
#define VGC_DRM_MAINTENANCE_OPERATION_FULL_DEACTIVATION                 3U  /*!< @brief remove all data from DRM NV memory */
#define VGC_DRM_MAINTENANCE_OPERATION_CLOSE_ALL_HN_CONNECTIONS          9U  /*!< @brief close all home network connections*/
#define VGC_DRM_MAINTENANCE_OPERATION_ADD_HARDENING_SERVICE_REQUEST     15U /*!< @brief request for adding support of specific hardening service/s */
                                                                            /*!< @brief Should be used along with relevant service/s id as "flags"; no "out" in this case. For possible services, please refer to \ref VGC_DRM_MAINTENANCE_SERVICE_FLAGS for the VGC_DRM_MAINTENANCE_SERVICE_*_HARDENING_FUNCTIONALITY definitions. */
#define VGC_DRM_MAINTENANCE_OPERATION_REMOVE_HARDENING_SERVICE_REQUEST  16U /*!< @brief request for removing support of specific hardening service/s */
                                                                            /*!< @brief Should be used along with relevant service/s id as "flags"; no "out" in this case. For possible services, please refer to \ref VGC_DRM_MAINTENANCE_SERVICE_FLAGS for the VGC_DRM_MAINTENANCE_SERVICE_*_HARDENING_FUNCTIONALITY definitions. */

/** @}
*  @cond End of VGC_DRM_MAINTENANCE_OPERATION group belonging @endcond 
*/

/** @addtogroup VGC_DRM_TDEFS  Type Definitions
*  @{
*/

/** @brief VGC DRM object handle*/
typedef uint32_t VGC_DRM_HANDLE;

/** @brief VGC DRM function return status */
typedef uint32_t VGC_DRM_STATUS;

/** @brief VGC DRM device ID */
typedef uint8_t VGC_DRM_DEVICE_ID[VGC_DRM_ID_LEN];

/** @brief VGC DRM STB ID LEN */
typedef uint8_t VGC_DRM_STB_ID[VGC_DRM_STB_ID_LEN];

/** @brief VGC DRM device type */
typedef enum
{
    VGC_DRM_DEVICE_CATEGORY_STB = 1,
    VGC_DRM_DEVICE_CATEGORY_MOBILE_PHONE,
    VGC_DRM_DEVICE_CATEGORY_MOBILE_TABLET,
    VGC_DRM_DEVICE_CATEGORY_PC,
    VGC_DRM_DEVICE_CATEGORY_NON_VGDRM_DRM,
    VGC_DRM_DEVICE_CATEGORY_ALL,
} VGC_DRM_DEVICE_CATEGORY;


/** @}
*  @cond End of  VGC_DRM_TDEFS group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_STATUS Return Values
* @{
*/

#define VGC_DRM_STATUS_OK                           (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_DRM,SEVERITY_NONE,0))       /*!< @brief Success status*/
#define VGC_DRM_STATUS_FAIL                         (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_DRM,SEVERITY_SEVERE,100))   /*!< @brief Failure status */
#define VGC_DRM_STATUS_NOT_SUPPORTED                (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_DRM,SEVERITY_SEVERE, 1))   /*!< @brief @brief Interface is not supported on this platform */
#define VGC_DRM_STATUS_NOT_AVAILABLE                (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_DRM,SEVERITY_SEVERE,2))   /*!< @brief Failure status */
#define VGC_DRM_STATUS_NOT_RUNNING                  (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_DRM,SEVERITY_SEVERE,3))   /*!< @brief Failure status */
#define VGC_DRM_STATUS_NOT_IMPLEMENTED              (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_DRM,SEVERITY_SEVERE, 4))  /*!< @brief Function not yet implemented */
#define VGC_DRM_STATUS_OBJECT_NOT_FOUND             (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_DRM,SEVERITY_SEVERE, 5)) /*!< @brief Object was not found */
#define VGC_DRM_STATUS_OUT_OF_RESOURCES             (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_DRM,SEVERITY_SEVERE, 30))   /*!< @brief No more resources are available */
#define VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE     (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_DRM,SEVERITY_SEVERE,6))     /*!< @brief Provided buffer is too small */
#define VGC_DRM_STATUS_INVALID_REQUEST              (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_DRM,SEVERITY_SEVERE, 7))   /*!< @brief One or more request parameters is invalid */
#define VGC_DRM_STATUS_PROPERTY_NOT_AVAILABLE       (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_DRM,SEVERITY_SEVERE, 8))   /*!< @brief Object Property is not available */
#define VGC_DRM_STATUS_NOT_ALLOWED                  (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_DRM,SEVERITY_SEVERE, 9))   /*!< @brief operation is not allowed by DRM */
#define VGC_DRM_STATUS_INVALID_CONFIGURATION        (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_DRM,SEVERITY_SEVERE, 10))   /*!< @brief configuration is invalid for the current request */
#define VGC_DRM_STATUS_SAC_NOT_ESTABLISHED          (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_DRM,SEVERITY_SEVERE, 11))   /*!< @brief Sac is not established */

/** @}
*  @cond End of VGC_DRM_STATUS group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_OPERATION Operation Types
* @{
*/
#define VGC_DRM_OPERATION_INVALID               0 /*!< @brief invalid operation */
#define VGC_DRM_OPERATION_DOWNLOAD              1U /*!< @brief Non real-time file download */
#define VGC_DRM_OPERATION_STREAMING             2U /*!< @brief Real-time streaming (with immediate viewing) */
#define VGC_DRM_OPERATION_PLAYBACK              3U /*!< @brief Playback of locally stored content */
#define VGC_DRM_OPERATION_RECORDING             4U /*!< @brief Streaming with simultaneous recording or progressive download */
#define VGC_DRM_OPERATION_MCAST_LOCALIZATION    5U /*!< @brief Use to support multi-cast localization */
#define VGC_DRM_OPERATION_MCAST_PLAY_LIVE       6U /*!< @brief Use to support multi-cast play (play live) */
#define VGC_DRM_OPERATION_LINEAR                7U /*!< @brief Use to support linear localization */
#define VGC_DRM_OPERATION_NET_PLAYBACK          8U /*!< @brief Playback of locally stored content to network device */
#define VGC_DRM_OPERATION_CHECK_PLAYBACK        9U /*!< @brief Check whether playback of locally stored content to network device is allowed*/
#define VGC_DRM_OPERATION_NET_LIVE              10U /*!< @brief Streaming of live content to network device */
#define VGC_DRM_OPERATION_CHECK_LIVE            11U /*!< @brief Check whether streaming of live content to network device is allowed*/
#define VGC_DRM_OPERATION_CHECK_RECORD          12U /*!< @brief Check whether recording of live content is allowed*/
#define VGC_DRM_OPERATION_DOMAIN_EXPORT         13U /*!< @brief Exporting of content to a domain member*/ 
#define VGC_DRM_OPERATION_RESUME_RECORDING      14U /*!< @brief Append*/ 
#define VGC_DRM_OPERATION_DOMAIN_IMPORT         15U /*!< @brief Importing of content from a domain member*/ 
#define VGC_DRM_OPERATION_RB_PLAYBACK           16U /*!< @brief Playback of review buffer*/ 
#define VGC_DRM_OPERATION_LEGACY_IMPORT         17U /* !< @brief Importing of 3rd party legacy content into VGDRM domain*/
#define VGC_DRM_OPERATION_RB_NET_PLAYBACK       18U /* !< @brief Playback of review buffer to the network */
#define VGC_DRM_OPERATION_LIVE                  19U /* !< @brief ocal live */
#define VGC_DRM_OPERATION_LIVE_FROM_GW          20U /* !< @brief Client device live played from another Home Network device */
#define VGC_DRM_OPERATION_TRANSCODE             30U /*!< @brief transcoding of recorded content for streaming*/
#define VGC_DRM_OPERATION_RB_TRANSCODE          31U /*!< @brief transcoding of review buffer for streaming (live to net transcoding is not yet supported) */
#define VGC_DRM_OPERATION_TRANSCODE_TO_DISK     32U /*!< @brief transcoding of recorded content for sideloading*/
#define VGC_DRM_OPERATION_RESUME_TRANSCODE_TO_DISK  33U /*!< @brief resuming transcoding of recorded content for sideloading*/
#define VGC_DRM_OPERATION_TRANSCODE_TRANSFER    34U /* !< @brief Transferring content previously transcoded to disk to network device */
#define VGC_DRM_OPERATION_CA_TRANSCODE          35U /*!< @brief transcoding of CA encrypted recorded content for streaming */
#define VGC_DRM_OPERATION_CA_RB_TRANSCODE       36U /*!< @brief transcoding of CA encrypted review buffer for streaming (live to net transcoding is not yet supported) */
#define VGC_DRM_OPERATION_CA_TRANSCODE_TO_DISK          37U /*!< @brief transcoding of CA encrypted recorded content for sideloading */
#define VGC_DRM_OPERATION_CA_RESUME_TRANSCODE_TO_DISK   38U /*!< @brief resuming transcoding of CA encrypted recorded content for sideloading */

#define VGC_DRM_OPERATION_DOWNLOAD_FROM_GW      39U /*!< @brief for side loading use meanwhile playback */
#define VGC_DRM_OPERATION_LIVE_EVENT            40U /*!< @brief for event that happen in specific live time */

#define VGC_DRM_OPERATION_PLAY_ENC_SOURCE_TO_NET        42U /*!< @brief streaming encrypted source content to network device    */
#define VGC_DRM_OPERATION_PLAY_RB_ENC_SOURCE_TO_NET     43U /*!< @brief streaming review buffer encrypted source content to network device  */
#define VGC_DRM_OPERATION_PLAY_CLR_SOURCE_TO_NET        44U /*!< @brief streaming clear source content to network device    */
#define VGC_DRM_OPERATION_PLAY_RB_CLR_SOURCE_TO_NET     45U /*!< @brief streaming review buffer clear source content to network device  */

#define VGC_DRM_OPERATION_TEE_LINEAR_PLAYBACK	46 /*!< @brief local playback of linear content protected for TEE(i.e VSSS) where TEE process content & license */
#define VGC_DRM_OPERATION_TEE_VOD_PLAYBACK	47     /*!< @brief local playback of VOD content protected for TEE(i.e VSSS) where TEE process content & license */


#define VGC_DRM_OPERATION_STANDARD_HLS_STREAMING    60U /*!< @brief steaming of standard HLS VOD */
#define VGC_DRM_OPERATION_CA_DOWNLOAD           62U /* !< @brief Downloading content protected with CA (i.e. DVB-CSA + ECW) but use DRM license to protect the BRs and CW */
#define VGC_DRM_OPERATION_CA_PLAYBACK           63U /*!< @brief local playback of content protected with CA (i.e. DVB-CSA + ECW) but use DRM license to protect the BRs and CW */


#define VGC_DRM_OPERATION_DTCPIP_LIVE_EXPORT    90U /*!< @brief exporting live content (through RB) to DTCP device */
#define VGC_DRM_OPERATION_DTCPIP_RECORD_EXPORT  91U /*!< @brief exporting recorded content to DTCP device */
#define VGC_DRM_OPERATION_DTCPIP_IMPORT         92U /*!< @brief playback of DTCP content */

#define VGC_DRM_OPERATION_PLAYREADY_PLAYBACK    102U /*!< @brief playback of PlayReady protected content*/

/** @}
*  @cond End of VGC_DRM_OPERATION group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_DEVICE_LINK_TYPE Link Types
* @{
*/
#define VGC_DRM_DEVICE_LINK_TYPE_UNKNOWN        0xFFFFFFFFU /*!< @brief Link Type for this client is unknown*/
#define VGC_DRM_DEVICE_LINK_TYPE_CLEAR          0U /*!< @brief Video can be send to this client in clear*/
#define VGC_DRM_DEVICE_LINK_TYPE_DRM            1U /*!< @brief Video must be send to this client protected by VGDRM DRM*/
#define VGC_DRM_DEVICE_LINK_TYPE_DTCP           2U /*!< @brief Video must be send to this client protected DTCP */
/** @}
*  @cond End of VGC_DRM_DEVICE_LINK_TYPE group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_TEMPLATE_ID_TYPE Template ID Types
* @{
*/

#define VGC_DRM_TEMPLATE_ID_TYPE_TEMPLATE     0U /*!< @brief Caller pass the template ID itself to create license */
#define VGC_DRM_TEMPLATE_ID_TYPE_CHANNEL      1U /*!< @brief Caller pass the channel service ID in order to create license. DRM should have mapping table between channel and template ID*/
#define VGC_DRM_TEMPLATE_ID_TYPE_DVB_TRIPLET  2U /*!< @brief Caller pass DVB triplet in order to create license. DRM should have mapping table between DVB triplet and template */
/** @}
*  @cond End of VGC_DRM_TEMPLATE_ID_TYPE group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_LICENSE_POLARITY Polarity Types
* @{
*/

#define VGC_DRM_LICENSE_POLARITY_EVEN     1U /*!< @brief Key for even polarity */
#define VGC_DRM_LICENSE_POLARITY_ODD      2U /*!< @brief Key for odd polarity */
/** @}
*  @cond End of VGC_DRM_LICENSE_POLARITY group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_LOCAL_KEY_TYPE Local Key Types
* @{
*/

#define VGC_DRM_LOCAL_KEY_TYPE_PLAIN      1U  /*!< @brief Local key is 16 bytes of actual CW */
#define VGC_DRM_LOCAL_KEY_TYPE_3RD_PARTY  2U  /*!< @brief Local key blob used by 3rd party security */
#define VGC_DRM_LOCAL_KEY_TYPE_VGS        3U  /*!< @brief Local key is blob contain VGS ECM/EMM to be used by VideoGuard CA verifier */
/** @}
*  @cond End of VGC_DRM_LOCAL_KEY_TYPE group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_LICENSE_PROTECTION Protection Flags
* Note: the protection flag is bitmap.
* @{
*/

#define VGC_DRM_MACROVISION_REQUIRED        0x01U /*!< @brief specify that macrovision is required */
#define VGC_DRM_HDCP_REQUIRED               0x02U /*!< @brief specify that HDCP/HDMI protection is required */
#define VGC_DRM_CGMSA_REQUIRED              0x04U /*!< @brief specify that CGMS-A is required */

/** @}
*  @cond End of VGC_DRM_LICENSE_PROTECTION group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_CGMSA CGMS-A Values
* @{
*/

#define VGC_DRM_CGMSA_FREE     0x00U /*!< @brief CCI bits copy freely */
#define VGC_DRM_CGMSA_NOMORE   0x01U /*!< @brief CCI bits copy no more */
#define VGC_DRM_CGMSA_ONCE     0x02U /*!< @brief CCI bits copy once */
#define VGC_DRM_CGMSA_NEVER    0x03U /*!< @brief CCI bits copy never */
#define VGC_DRM_CGMSA_VALID    0x04U /*!< @brief CGMS-A value is valid */
/** @}
*  @cond End of VGC_DRM_CGMSA group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_PACKAGE_TYPE Package Types
* @{
*/

#define VGC_DRM_PACKAGE_TYPE_NSA          1U /*!< @brief content encryption is done using NSA*/
#define VGC_DRM_PACKAGE_TYPE_DES_ECB      2U /*!< @brief content encryption is done using DES in ECB mode on TS level*/
#define VGC_DRM_PACKAGE_TYPE_AES_ECB      3U /*!< @brief content encryption is done using AES in ECB mode on TS level*/
#define VGC_DRM_PACKAGE_TYPE_AES_CBC      4U /*!< @brief content encryption is done using AES in CBC mode on TS level*/
#define VGC_DRM_PACKAGE_TYPE_AES_CBC_BULK 5U /*!< @brief content encryption is done using AES in CBC mode on bulk level*/
#define VGC_DRM_PACKAGE_TYPE_AES_ECB_BULK 6U /*!< @brief content encryption is done using AES in ECB mode on bulk level*/
#define VGC_DRM_PACKAGE_TYPE_AES_CTR      7U /*!< @brief content encryption is done using AES in CTR mode*/

/** @}
*  @cond End of VGC_DRM_PACKAGE_TYPE group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_STATUS_BLOB_TYPE Status Blob Types
* @{
*/

#define VGC_DRM_STATUS_BLOB_TYPE_UNDEFINED  0U  /*!< @brief undefined status blob type */
#define VGC_DRM_STATUS_BLOB_TYPE_BIN        1U  /*!< @brief status blob is binary data */
#define VGC_DRM_STATUS_BLOB_TYPE_XML        2U  /*!< @brief status blob is build as an XML */

/** @}
*  @cond End of VGC_DRM_STATUS_BLOB_TYPE group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_DEVICE_TYPE Device Types
* @{
*/

#define VGC_DRM_DEVICE_TYPE_VGS_GATEWAY     0x00000100U /*!< @brief device type is VGDRM gateway with VGS H/W support*/
#define VGC_DRM_DEVICE_TYPE_NSK_GATEWAY     0x00000101U /*!< @brief device type is VGDRM gateway with NSK2 H/W support*/
#define VGC_DRM_DEVICE_TYPE_SC_GATEWAY      0x00000102U /*!< @brief device type is VGDRM gateway with smart-card support*/
#define VGC_DRM_DEVICE_TYPE_AV_GATEWAY      0x00000110U /*!< @brief device type is VGDRM gateway with AV chip support*/
#define VGC_DRM_DEVICE_TYPE_NAGRA_GATEWAY   0x00000111U /*!< @brief device type is VGDRM gateway with Nagra H/W support*/
#define VGC_DRM_DEVICE_TYPE_VGS_STB         0x00000140U /*!< @brief device type is VGDRM client STB with VGS H/W support*/
#define VGC_DRM_DEVICE_TYPE_NSK_STB         0x00000141U /*!< @brief device type is VGDRM client STB with NSK2 support*/
#define VGC_DRM_DEVICE_TYPE_SC_STB          0x00000142U /*!< @brief device type is VGDRM client STB with smart-card support*/
#define VGC_DRM_DEVICE_TYPE_AV_STB          0x00000160U /*!< @brief device type is VGDRM client STB with AV chip support*/
#define VGC_DRM_DEVICE_TYPE_NAGRA_STB       0x00000161U /*!< @brief device type is VGDRM client STB with Nagra H/W support*/
/** @}
*  @cond End of VGC_DRM_DEVICE_TYPE group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_STATUS_INFO_TYPE Status Info Types
* @{
*/
#define VGC_DRM_STATUS_INFO_TYPE_UNDEFINED      0U  /*!< @brief undefined status info type */
#define VGC_DRM_STATUS_INFO_TYPE_OSD_TEXT       1U  /*!< @brief status info is null terminated OSD text */
#define VGC_DRM_STATUS_INFO_TYPE_CA_BLOB        2U  /*!< @brief status info is CA BLOB */
#define VGC_DRM_STATUS_INFO_TYPE_SESSION_STATUS 3U  /*!< @brief status info has 32-bit session status_flags and 32-bit session drms_error */
#define VGC_DRM_STATUS_INFO_TYPE_PLAYREADY      5U  /*!< @brief status info is the custom data from license server */
#define VGC_DRM_STATUS_INFO_TYPE_STANDARD_AES   6U  /*!< @brief status info is the custom data from license server */
/** @}
*  @cond End of VGC_DRM_STATUS_INFO_TYPE group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_LICENSE_TM_INFO Trick Mode Info Declarations
* @{
*/
/*the folowing definitions are bitmap*/
#define VGC_DRM_LICENSE_TM_INFO_FF_INFO_VALID               0x01U  /*!< @brief fast forward information is valid and applied for whole event */
#define VGC_DRM_LICENSE_TM_INFO_FR_INFO_VALID               0x02U  /*!< @brief fast rewind information is valid and applied for whole event */
#define VGC_DRM_LICENSE_TM_INFO_FF_INFO_VALID_FOR_AD_ONLY   0x04U  /*!< @brief fast forward information is valid and applied for advertisement only */
#define VGC_DRM_LICENSE_TM_INFO_FR_INFO_VALID_FOR_AD_ONLY   0x08U  /*!< @brief fast rewind information is valid and applied for advertisement only  */
/** @}
*  @cond End of VGC_DRM_LICENSE_TM_INFO group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_LICENSE_TM_RESTRICTIONS_INFO_INDEX Trick Mode Restrictions Mask
* @{
*/

#define VGC_DRM_LICENSE_TM_RESTRICTIONS_INFO_INDEX_SPEED_BYTE   0U  /*!< @brief index of the speed limitation byte  */
#define VGC_DRM_LICENSE_TM_RESTRICTIONS_INFO_INDEX_SEEK_BYTE    1U  /*!< @brief index of the seek limitation byte  */
/** @}
*  @cond End of VGC_DRM_LICENSE_TM_RESTRICTIONS_INFO_INDEX group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_LICENSE_TM_RESTRICTIONS Trick Mode Restrictions
* @{
*/
/*speed byte definitions*/
#define VGC_DRM_LICENSE_TM_RESTRICTIONS_ALLOWED                 0U  /*!< @brief fast forward/rewind is allowed */
#define VGC_DRM_LICENSE_TM_RESTRICTIONS_LIMITED_SPEED_2         1U  /*!< @brief fast forward/rewind is limited to 2x speed  */
#define VGC_DRM_LICENSE_TM_RESTRICTIONS_LIMITED_SPEED_4         2U  /*!< @brief fast forward/rewind is limited to 4x speed  */
#define VGC_DRM_LICENSE_TM_RESTRICTIONS_LIMITED_SPEED_6         3U  /*!< @brief fast forward/rewind is limited to 6x speed  */
#define VGC_DRM_LICENSE_TM_RESTRICTIONS_LIMITED_SPEED_8         4U  /*!< @brief fast forward/rewind is limited to 8x speed  */
#define VGC_DRM_LICENSE_TM_RESTRICTIONS_LIMITED_SPEED_12        5U  /*!< @brief fast forward/rewind is limited to 12x speed  */
#define VGC_DRM_LICENSE_TM_RESTRICTIONS_LIMITED_SPEED_30        6U  /*!< @brief fast forward/rewind is limited to 30x speed  */
#define VGC_DRM_LICENSE_TM_RESTRICTIONS_NOT_ALLOWED             7U  /*!< @brief fast forward/rewind is not allowed */

/*seek byte definitions*/
#define VGC_DRM_LICENSE_TM_RESTRICTIONS_SEEK_ALLOWED            0U  /*!< @brief forward/rewind skipping is allowed */
#define VGC_DRM_LICENSE_TM_RESTRICTIONS_SEEK_NOT_ALLOWED        1U  /*!< @brief forward/rewind skipping is not allowed */
/** @}
*  @cond End of VGC_DRM_LICENSE_TM_RESTRICTIONS group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_LIC_EXCEPTION_TYPE License Exception Types
* @{
*/
#define VGC_DRM_LIC_EXCEPTION_TYPE_NO_EXCEPTION 0U /*!< @brief No exception */
#define VGC_DRM_LIC_EXCEPTION_TYPE_CA           1U /*!< @brief CA expection */
#define VGC_DRM_LIC_EXCEPTION_TYPE_PLAYREADY    2U /*!< @brief PLAYREADY expection */
#define VGC_DRM_LIC_EXCEPTION_TYPE_CA_INFO      3U /*!< @brief CA_INFO expection */
#define VGC_DRM_LIC_EXCEPTION_TYPE_STANDARD_HLS 4U /*!< @brief HLS exception */
/** @}
*/
/*  @cond End of VGC_DRM_LIC_EXCEPTION_TYPE group belonging  @endcond */ 

/**

* @addtogroup VGC_DRM_RTT_STATUS RTT Status Info
* @{
*/
/* rtt_status values                                
   used in the function VGC_DRM_Session_GetProximityInfo as optional values for the parameter 'rtt_status' */
#define VGC_DRM_RTT_STATUS_VALID                0U /*!< @brief indicate that the 'last_rtt' parameter is valid              */
#define VGC_DRM_RTT_STATUS_INVALID              1U /*!< @brief indicate that the first proximity did not finish yet or the session status is not STATUS_OK              
                                                               (except of communication error), therefore the 'last_rtt' parameter is not relevant  */
#define VGC_DRM_RTT_STATUS_COMMUNICATION_ERROR  2U /*!< @brief indicate that the session status is a communication error, therefore the 'last_rtt' parameter is not relevant    */

/** @}
*  @cond End of VGC_DRM_RTT_STATUS group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_CONFIG_PROPERTY_ID Property Types
* @{
*/
#define VGC_DRM_CONFIG_PROPERTY_ID_RTT                  0x00000001U /*!< @brief set the value of RTT used in proximity check */
#define VGC_DRM_CONFIG_PROPERTY_ID_PROXIMITY_PERIOD     0x00000002U /*!< @brief set the delay between two consequent proximity checks */
/** @}
*  @cond End of VGC_DRM_CONFIG_PROPERTY_ID group belonging @endcond 
*/

/**
* @addtogroup VGC_DRM_LICENSE_TOKEN_TYPE Token Types
* @{
*/
/*old values for legacy*/
#define VGC_DRM_LICENSE_TOKEN                  0x00066U /*(102)*/ 
#define VGC_DRM_LICENSE_3PARTY_TOKEN           0x00067U /*(103) this token is gigo to DRMA and DRMS*/
/* new values with ranges , */
#define VGC_DRM_LICENSE_VGDRM_TGS_TOKEN        0x10001U
#define VGC_DRM_LICENSE_VGDRM_SAML_TOKEN       0x10002U
#define VGC_DRM_LICENSE_VGDRM_MOREGA_TOKEN     0x10003U
#define VGC_DRM_LICENSE_VGDRM_CLIENT_TOKEN     0x10004U
#define VGC_DRM_LICENSE_VGDRM_TRUSTED_ID_TOKEN 0x10005U
/** @}
*  @cond End of VGC_DRM_LICENSE_TOKEN_TYPE group belonging @endcond 
*/

/** @}
*  @cond End of VGC_DRM_DECLARATION group belonging @endcond 
**/
/*  @cond End of VGC_DRM_DECLARATION group belonging  @endcond  *********************************************/


/* Enum that defines the different types of object related information exposed when 'VGC_DRM_ObjectInfoNotify' is invoked */
typedef enum
{
    VGC_DRM_OBJECT_INFO_TYPE_REVOCATION_MESSAGE,
} VGC_DRM_OBJECT_INFO_TYPES;

/* Possible values for 'info_subtype' exposed when 'VGC_DRM_ObjectInfoNotify' is invoked with VGC_DRM_OBJECT_INFO_TYPES of #VGC_DRM_OBJECT_INFO_TYPE_REVOCATION_MESSAGE */
#define VGC_DRM_OBJECT_INFO_TYPE_REVOCATION_MESSAGE_IDENTIFY    1
#define VGC_DRM_OBJECT_INFO_TYPE_REVOCATION_MESSAGE_VERIFY      2

/** @defgroup VGC_DRM_FUNCTIONS DRM Functions
*@{
*/

#ifdef __cplusplus
extern "C" 
{
#endif

/*****************************************************************************\
Functions prototypes
The following functions divided into logical groups represented by classes.
\*****************************************************************************/

/** @addtogroup VGC_DRM_InterfaceControl InterfaceControl Class
*@{
*/

/*===========================================================================*/
/**  @brief Init method of the VGC_DRM Interface_Control class.
This method initializes the VGC_DRM interface of the VGC.
@retval #VGC_DRM_STATUS_OK if the initialization was done successfully, or
@retval #VGC_DRM_STATUS_FAIL if the initialization failed.
*/
VGC_DRM_STATUS VGC_DRM_Init ( void );
/*===========================================================================*/
/**  @brief Term method of the VGC_DRM Interface_Control class.
This method terminates the VGC_DRM interface of the VGC.
@retval #VGC_DRM_STATUS_OK
*/
VGC_DRM_STATUS VGC_DRM_Term ( void );

/*===========================================================================*/
/**  @brief VGC DRM generic prototype for Client Notification Callback.
This callback is called by the VGC_DRM in order to notify its
client about any object status change. Client receiving this callback
must switch the context and call corresponding status/data retrieval
methods of the specified object.
The client is not allowed to the context of this callback for calling
any VGC DRM functions or its own functions that may take significant
time to process or block. The callback must return immediately.
*/
typedef VGC_DRM_STATUS VGC_DRM_ClientNotify ( VGC_DRM_HANDLE obj_handle );

/*===========================================================================*/
/**  @brief Generic prototype for Client Notification Callback, called by the DRM in order to notify its client about new 
information available for an object.
Client receiving this callback must copy the data to its own allocated buffer, switch context and continue processing
on its own context.
The client is not allowed to use the context of this callback for calling any DRM function or its own functions that
may take significant time to process or block - the callback must return immediately.

Parameters:
obj_handle - the handle of the object the notification is raised on
info_type - the type of the information, see #VGC_DRM_OBJECT_INFO_TYPES for optional values
info_subtype - more concrete information regarding the type of info. Values depend on the value of #VGC_DRM_OBJECT_INFO_TYPES
info - a binary buffer containing the new information now available on the object
info_len - the length of the info buffer
*/
typedef void VGC_DRM_ObjectInfoNotify(uint32_t obj_handle, VGC_DRM_OBJECT_INFO_TYPES info_type, uint32_t info_subtype, const uint8_t *info, uint32_t info_len); 

/*===========================================================================*/
/**  @brief SetObjectClientNotify  method
This method sets the ObjectClientNotify  property

@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_DRM_ClientNotify function; a NULL pointer removes the notification function.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_NOT_SUPPORTED if requested object type does not support client notifications, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_SetObjectClientNotify (VGC_DRM_HANDLE obj_handle, VGC_DRM_ClientNotify *pNotify );

/*===========================================================================*/
/**  @brief VGC_DRM_SetObjectInfoNotify  method
Generic Client Notification Callback setting - sets callback function that notifies the
object owner with new information now available on an object.

parameters:
obj_handle - the object handle the notification function will be set to
p_info_notification - a pointer to the notification function to be called when new information is available,
                      see #VGC_DRM_ObjectInfoNotify for prototype. a NULL pointer removes the notification function.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
int32_t VGC_DRM_SetObjectInfoNotify(uint32_t obj_handle, VGC_DRM_ObjectInfoNotify *p_info_notification);

/*===========================================================================*/
/**  @brief SetObjectClientData  method
This method Associates client specific data with requested object instance

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] client_data - contains the client specific data.{COOKIE}

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_SetObjectClientData (VGC_DRM_HANDLE obj_handle, void *client_data);

/*===========================================================================*/
/**  @brief GetObjectClientData  method
This method Retrieve client specific data from requested object instance.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] p_client_data - pointer to the variable that receives the client specific data.{COOKIE}

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_GetObjectClientData(VGC_DRM_HANDLE obj_handle, OUT void **p_client_data);

/** @}
*  @cond End of VGC_DRM_InterfaceControl group belonging @endcond 
*/


/** @addtogroup VGC_DRM_License License Class
*@{
*/

/*===========================================================================*/
/**  @brief Creates an instance of the License object and returns its handle to the client.
VGC allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_DRM_STATUS_OK if the object is created successfully, or
@retval #VGC_DRM_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_DRM_STATUS VGC_DRM_License_CreateObject ( OUT VGC_DRM_HANDLE *obj_handle );


/*===========================================================================*/
/**  @brief Destroys the specified instance of the License object.
VGC_DRM releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_DRM_STATUS_OK if the object was destroyed or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_DRM_STATUS VGC_DRM_License_DestroyObject ( VGC_DRM_HANDLE obj_handle );

/*===========================================================================*/
/**  @brief This method retrieves the Status property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] status_flags - pointer to the "uint32_t" variable that receives the status_flags value. See \ref VGC_DRM_LICENSE_STATUS_FLAGS for possible values
@param[out] extended_status - pointer to the "uint32_t" variable that receives the extended status from DRM.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetStatus ( VGC_DRM_HANDLE obj_handle, OUT uint32_t *status_flags, OUT uint32_t *extended_status );


/*===========================================================================*/
/**  @brief AssignSessionObject method of the License class.
This method assigns session object to this license object for the cases where
the license object requires communication with the VG DRM Server.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] session_obj_handle - contains the session object handle value for this request.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_AssignSessionObject ( VGC_DRM_HANDLE obj_handle, VGC_DRM_HANDLE session_obj_handle );

/*===========================================================================*/
/**  @brief Prepare method of the License class.
This method causes VGC DRM to process the license. This is done according to the
operation set via VGC_DRM_License_SetOperation. This call is non-blocking and the
processing is performed asynchronously. When processing is finished, VGC DRM will
call the object notification routine set via VGC_DRM_SetObjectClientNotify.

@param[in] obj_handle - handle of the object on which this operation has to be performed.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_Prepare ( VGC_DRM_HANDLE obj_handle );


/*===========================================================================*/
/**  @brief This method sets the AssetId property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] asset_id - array that contains the asset_id value.
                      The format of the asset ID is ASCII NULL terminated string.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetAssetId ( VGC_DRM_HANDLE obj_handle, IN uint8_t *asset_id );


/*===========================================================================*/
/**  @brief This method sets the Operation property of the License object.
defines operation for which the license will be prepared. This call is mandatory.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] operation - contains the operation value for this request. See \ref VGC_DRM_OPERATION for possible values

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetOperation ( VGC_DRM_HANDLE obj_handle, int32_t operation );


/*===========================================================================*/
/**  @brief This method sets the TemplateId property of the License object.
TemplateId used to decide which license template to use when creating new license.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] id_type - contains the template_id type value for this request. See \ref VGC_DRM_TEMPLATE_ID_TYPE for possible values
@param[in] template_id - contains the template_id value for this request.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetTemplateId ( VGC_DRM_HANDLE obj_handle, uint32_t id_type, uint32_t template_id );


/*===========================================================================*/
/**  @brief This method sets the Expiration Date property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] exp_date - contains the expiration date for this license. Time should be in SVP time format.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetExpirationDate ( VGC_DRM_HANDLE obj_handle, uint32_t exp_date );


/*===========================================================================*/
/**  @brief This method sets the PackageType property of the License object.
this property define the scrambling type of the content.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] pack_type - contains the pack_type value for this request. See \ref VGC_DRM_PACKAGE_TYPE for for possible values

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetPackageType ( VGC_DRM_HANDLE obj_handle, uint8_t pack_type );

/*===========================================================================*/
/**  @brief This method sets the DisplayProtectionInfo property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] protection_flags - contains the protection_flags value for this request. See \ref VGC_DRM_LICENSE_PROTECTION for possible values.
@param[in] cgmsa_value - contains the cgmsa_value value for this request. See \ref VGC_DRM_CGMSA for possible values.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetDisplayProtectionInfo    ( VGC_DRM_HANDLE obj_handle, uint8_t protection_flags, uint8_t cgmsa_value );


/*===========================================================================*/
/**  @brief This method sets the BusinessRules property of the License object.
this method used to set the application business rules in the license.
this is not instead of setting all other license attributes. In case of conflict
between the BR and the other license parameters, the license parameters override the BR.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] buf - array with business rules.
@param[in] length - contains the size of the business rules array.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetBusinessRules ( VGC_DRM_HANDLE obj_handle, IN_ARRAY uint8_t *buf, uint32_t length );


/*===========================================================================*/
/**  @brief This method sets the OfferInfo property of the License object.
supplies offer specific information for required asset. The offer info is not always required,
but if offer info is required it must be set before VGC_DRM_License_Prepare call.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] offer_packet - array with offer info value (I.e. FECM, HFECM).
@param[in] pack_length - contains the size of the offer_packet.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetOfferInfo ( VGC_DRM_HANDLE obj_handle, IN_ARRAY uint8_t *offer_packet, uint32_t pack_length );

/*===========================================================================*/
/**  @brief This method sets the OfferInfo property of the License object.
supplies offer specific information for required asset. The offer info is not always required,
but if offer info is required it must be set before VGC_DRM_License_Prepare call.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] token_type - Type of token used for requesting a license 
@param[in] token - array with token value 
@param[in] token_length - contains the size of the token.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetToken ( VGC_DRM_HANDLE obj_handle, uint32_t token_type, IN_ARRAY uint8_t *token, uint32_t token_length );

/*===========================================================================*/
/**  @brief This method sets the LocalLicense property of the License object.
It supplies the content license that was locally stored after last recording/localization.
Usually this function is used when using license for playback

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] local_license - array with local DRM license.
@param[in] length - contains the size of the DRM license.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetLocalLicense ( VGC_DRM_HANDLE obj_handle, IN_ARRAY uint8_t *local_license, uint32_t length );


/*===========================================================================*/
/**  @brief This method sets the partial License property of the License object.
It supplies the content license that was created during the first part of content processing operation 
which was interrupted and now needs to be continued. This license should be supplied in addition to the 
original license supplied as a source for the first part of the content processing operation.
Usually this function is used when using license for resuming an operation such as transcode to disk.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] partial_license - array with DRM license.
@param[in] length - contains the size of the DRM license.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetPartialLocalLicense ( VGC_DRM_HANDLE obj_handle, const uint8_t *partial_license, uint32_t length );



/*===========================================================================*/
/**  @brief This method sets the CaInfo property of the License object.
This method is used to set any CA related information blob that should be used on license processing

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_info - array with CA info blob.
@param[in] length - contains the size of the ca blob.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetCaInfo ( VGC_DRM_HANDLE obj_handle, IN_ARRAY uint8_t *ca_info, uint32_t length );



/*===========================================================================*/
/**  @brief This method retrieves the LocalLicenseLength property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] length - length of the local license associated with the license object.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetLocalLicenseLength ( VGC_DRM_HANDLE obj_handle, OUT uint32_t *length );

/*===========================================================================*/
/**  @brief This method retrieves the ClientLicenseLength property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] length - length of the client license associated with the license object.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetClientLicenseLength ( VGC_DRM_HANDLE obj_handle, OUT uint32_t *length );


/*===========================================================================*/
/**  @brief This method retrieves the LocalLicense property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] license - buffer receiving the local license associated with this license object.
@param[in] length - specifies the size of the license allocated by the caller on entrance.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE if the supplied license is too small, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetLocalLicense ( VGC_DRM_HANDLE obj_handle, OUT_ARRAY uint8_t *license, uint32_t length );


/*===========================================================================*/
/**  @brief This method retrieves the ClientLicense property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] license - buffer receiving the client license associated with this license object.
@param[in] length - specifies the size of the license allocated by the caller on entrance.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE if the supplied license is too small, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetClientLicense ( VGC_DRM_HANDLE obj_handle, OUT_ARRAY uint8_t *license, uint32_t length );


/*===========================================================================*/
/**  @brief This method retrieves the ContentRequestTicketLength property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] length - length of the Request Ticket associated with the license object.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetContentRequestTicketLength ( VGC_DRM_HANDLE obj_handle, OUT uint32_t *length );


/*===========================================================================*/
/**  @brief This method retrieves the ContentRequestTicket property of the License object.
this method returns content request ticket needed by the client in order to request
the content (or content access info such as URL) from content delivery system

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] buf - buffer receiving the local request ticket associated with this license object.
@param[in] length - specifies the size of the request ticket allocated by the caller on entrance.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE if the supplied request ticket buffer is too small, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetContentRequestTicket ( VGC_DRM_HANDLE obj_handle, OUT_ARRAY uint8_t *buf, uint32_t length );


/*===========================================================================*/
/**  @brief This method retrieves the BusinessRulesLength property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] length - length of the application business rules associated with the license object.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetBusinessRulesLength ( VGC_DRM_HANDLE obj_handle, OUT uint32_t *length );


/*===========================================================================*/
/**  @brief This method retrieves the BusinessRules property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] buf - buffer receiving the application business rules associated with this license object.
@param[in] length - specifies the size of the application business rules allocated by the caller on entrance.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE if the supplied BR buffer is too small, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetBusinessRules ( VGC_DRM_HANDLE obj_handle, OUT_ARRAY uint8_t *buf, uint32_t length );


/*===========================================================================*/
/**  @brief This method retrieves the ExpirationDate property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] exp_date - contains the exp_date of the license associated with this license object. The time is in SVP format.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetExpirationDate ( VGC_DRM_HANDLE obj_handle, OUT uint32_t* exp_date );


/*===========================================================================*/
/**  @brief This method retrieves the PackageType property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] pack_type - pointer to the pack_type value associated with this license object. See \ref VGC_DRM_PACKAGE_TYPE for for possible values.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetPackageType ( VGC_DRM_HANDLE obj_handle, OUT uint8_t *pack_type );

/* @cond EXCLUDE ===========================================================================*/
/*===========================================================================*/
/**  @brief This method sets the LocalKey property of the License object.
This method set the local encryption key when generating local license. This routine
can be called VGC_DRM_MAX_CONTENT_KEYS times

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] polarity_flags - contains the polarity_flags value for this request. See \ref VGC_DRM_LICENSE_POLARITY for possible values.
@param[in] type - type of the key. See \ref VGC_DRM_LOCAL_KEY_TYPE for possible values.
@param[in] key - array containing the key (CW).
@param[in] length - contains the size of the key array.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetLocalKey ( VGC_DRM_HANDLE obj_handle, uint8_t polarity_flags, uint8_t type, IN uint8_t* key, uint32_t length );


/*===========================================================================*/
/**  @brief This method retrieves the properties of the LocalKey property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] count - contains the number of available keys (i.e. odd/even).
@param[out] type - type of the key. See \ref VGC_DRM_LOCAL_KEY_TYPE for possible values.
@param[out] length - length of the local key associated with the license object.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetLocalKeyProperties ( VGC_DRM_HANDLE obj_handle, OUT uint32_t* count, OUT uint8_t* type, OUT uint32_t* length);

/*===========================================================================*/
/**  @brief This method retrieves the LocalKey property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] key_index - contains the index of the key to obtain.
@param[out] polarity_flags - buffer that receives the polarity_flags value. See \ref VGC_DRM_LICENSE_POLARITY for possible values.
@param[out] key - buffer that receives the key (CW) associated with this index in this license.
@param[in,out] length - specifies the allocated size for the key array on entrance and the actual returned data size upon return.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetLocalKey ( VGC_DRM_HANDLE obj_handle, uint32_t key_index, OUT uint8_t *polarity_flags, OUT_ARRAY uint8_t* key, IN_OUT uint32_t length);
/** @endcond */

/*===========================================================================*/
/**  @brief This method retrieves the DisplayProtectionInfo property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] protection_flags - pointer to the "uint8_t" variable that receives the protection_flags value. See \ref VGC_DRM_LICENSE_PROTECTION for possible values.
@param[out] cgmsa_value - pointer to the "uint8_t" variable that receives the cgmsa_value value. See \ref VGC_DRM_CGMSA for possible values.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetDisplayProtectionInfo ( VGC_DRM_HANDLE obj_handle, OUT uint8_t *protection_flags, OUT uint8_t *cgmsa_value );

/*===========================================================================*/
/**  @brief This method retrieves trick mode information from the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] trick_play_info - pointer to the "uint8_t" variable that receives the trick mode information value. See \ref VGC_DRM_LICENSE_TM_INFO for possible values.
@param[out] fast_forward_info  - pointer to a "uint8_t" array in the length of #VGC_DRM_TM_INFO_LEN that receives the fast forward restriction information value. See \ref VGC_DRM_LICENSE_TM_RESTRICTIONS for possible values.
@param[out] fast_rewind_info - pointer to a "uint8_t" array in the length of #VGC_DRM_TM_INFO_LEN that receives the fast backward restriction information value. See \ref VGC_DRM_LICENSE_TM_RESTRICTIONS for possible values.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetTrickPlayInfo(VGC_DRM_HANDLE obj_handle, OUT uint8_t* trick_play_info, OUT uint8_t fast_forward_info[VGC_DRM_TM_INFO_LEN], OUT uint8_t fast_rewind_info[VGC_DRM_TM_INFO_LEN]);

/*===========================================================================*/
/**  @brief This method retrieves the Identifier property of the License object.
this method is used to get a license object Identifier that can be used to create copy of
this license object in other VGC/VGV

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] identifier - buffer that receives the identifier value.
@param[in,out] length - specifies the allocated size for the identifier array on entrance and the actual returned data size upon return..

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE if the supplied response buffer is too small, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetIdentifier ( VGC_DRM_HANDLE obj_handle, OUT_ARRAY uint8_t *identifier, IN_OUT uint32_t* length);


/*===========================================================================*/
/**  @brief This method retrieves the CaInfoLength property of the License object.
This method is used to get the length of the CA related information blob that is associated with this license object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] length - contains the length value of the CA blob.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetCaInfoLength ( VGC_DRM_HANDLE obj_handle, OUT uint32_t* length );


/*===========================================================================*/
/**  @brief This method retrieves the CaInfo property of the License object.
This method is used to get the CA related information blob that is associated with this license object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] ca_info - buffer that receives the ca_info value.
@param[in] length - specifies the size of the application business rules allocated by the caller on entrance.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE if the supplied CA blob buffer is too small, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetCaInfo ( VGC_DRM_HANDLE obj_handle, OUT_ARRAY uint8_t *ca_info, uint32_t length );

/*===========================================================================*/
/**  @brief This method sets the TokenRef property of the License object.
This routine is used to associate between license token (received via the routine VGC_DRM_License_GetIdentifier)
and player connection handle as passed to the application by the player. This is done in order make the
application use only one handler for all MW related requests. When the application want to get the license,
it call VGC_DRM_License_CreateObjectByRef to create license object.

@param[in] ref_handle - contains the player connection handle to be associated with license token.
@param[in] identifier - contains the license token received via the routine VGC_DRM_License_GetIdentifier.
@param[in] identifier_len - contains the token length for this request.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetIdentifierRef(uint32_t ref_handle, IN_ARRAY uint8_t* identifier, uint32_t identifier_len);

/*===========================================================================*/
/**  @brief RemoveIdentifierRef method of the License class.
This routine is used to remove the associate between license token and release the related resources.

@param[in] ref_handle - contains a player connection handle that was associated with license token.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_RemoveIdentifierRef(uint32_t ref_handle);

/*===========================================================================*/
/**  @brief CreateObjectByRef method of the License class.
This method creates License object (same as VGC_DRM_License_CreateObject) based on player reference.
It intended to be used by the application. The new object will be copy of the license object which
the token was created from. The ref_handle should be associated with a license token before calling
this routing and the license the token was created from should be still valid when calling this API.

@param[in] ref_handle - contains the player connection handle previously associated with license token.
@param[in] obj_handle - pointer to the license object handle to be returned to a client.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid ref handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_CreateObjectByRef(uint32_t ref_handle, OUT VGC_DRM_HANDLE* obj_handle);

/*===========================================================================*/
/**  @brief CreateObjectByToken method of the License class.
This method creates License object (same as VGC_DRM_License_CreateObject) based on license token.
It intended to be used by the MW components in case that license was created by CADRM component. 
The new object will be copy of the license object which the token was created from. The license the 
token was created from should be still valid when calling this API.

@param[in] identifier - contains the license token received via VGC_DRM_License_GetIdentifier.
@param[in] identifier_len - contains the token length.
@param[out] obj_handle - pointer to the license object handle to be returned to a client.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid token was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_CreateObjectByIdentifier(uint8_t* identifier, uint32_t identifier_len, VGC_DRM_HANDLE* obj_handle);

/*===========================================================================*/
/**  @brief GetSublicenseIndex method of the License class.
This method gets the index of the current sublicense that is being recorded.

@param[in] obj_handle - license handle for which the sublicense index is to be retrieved
@param[out] sublicense_index - buffer receiving the index of the current sublicense. Maximium length is #VGC_DRM_SUBLICENSE_INDEX_LEN.
@param[in,out] length - length of buffer for index 

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetSublicenseIndex(VGC_DRM_HANDLE obj_handle, uint8_t *sublicense_index, uint32_t* length);

/*===========================================================================*/
/**  @brief SetSublicenseIndex method of the License class.
This method sets the index of the current sublicense that is being played back.

@param[in] obj_handle - license handle for which the sublicense index is to be retrieved
@param[in] sublicense_index - index of the current sublicense
@param[in] length - length of the index blob.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_SetSublicenseIndex(VGC_DRM_HANDLE obj_handle, uint8_t *sublicense_index, uint32_t length);

/*===========================================================================*/
/**  @brief SetCopyControlData method of the License class.

@param[in] obj_handle - license handle for which the UCCS data will be set
@param[in] copy_control_data - UCCS BR data to be set
@param[in] copy_control_data_len - length of UCCS BR data

@retval #VGC_DRM_STATUS_OK if the operation completed successfully
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/

VGC_DRM_STATUS VGC_DRM_License_SetLicenseCopyControlData(VGC_DRM_HANDLE obj_handle, uint8_t* copy_control_data, int32_t copy_control_data_len);

/*===========================================================================*/
/**  @brief This method enforces license exception. If set, license preparation will just set the related exception in the 
                                license status flags and will not process the license. Exception info will be part of the DRM status blob.

@param[in] obj_handle - handle of a license object.
@param[in] exception_type - type of the exception. See \ref VGC_DRM_LIC_EXCEPTION_TYPE for possible values. 
                            If type is VGC_DRM_LIC_EXCEPTION_TYPE_NO_EXCEPTION, exception info should be NULL.
@param[in] lic_exception_info - blob set by the exception creator to be used by the application later when processing the exception. 
@param[in] exception_info_len - length of the exception info blob.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.

*/
VGC_DRM_STATUS VGC_DRM_License_SetException(VGC_DRM_HANDLE obj_handle, uint32_t exception_type, const uint8_t* lic_exception_info, uint32_t exception_info_len);

/*===========================================================================*/
/** @brief This function is used to get the length of the copy control data as defined by VGDRM UCCS (Unified Copy Control System).

@param[in]  obj_handle - license object handle
@param[out] p_data_len - length of UCCS data.

@retval #VGC_DRM_STATUS_OK
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetLicenseCopyControlDataLength(VGC_DRM_HANDLE obj_handle, int32_t* p_data_len);

/*===========================================================================*/
/** @brief This function is used to get the copy control data as defined by VGDRM UCCS (unified Copy control system). 
If called with insufficient buffer, error will be return and non of the output parameters will be updated.

@param[in]  obj_handle - license object handle
@param[out] p_copy_control_data - UCCS descriptor as defined in UCCS spec: VERN3-DSN-371 section 5.
@param[in] copy_control_data_len - length of UCCS data.

@retval #VGC_DRM_STATUS_OK
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_License_GetLicenseCopyControlData(VGC_DRM_HANDLE obj_handle, uint8_t *p_copy_control_data, int32_t copy_control_data_len);

/*===========================================================================*/
/** @brief This function is used to set the license revival reason 

@param[in]  obj_handle - license object handle,
@param[in]  reason - license revival reason.

@retval #VGC_DRM_STATUS_OK
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/

VGC_DRM_STATUS VGC_DRM_License_SetReviveReason(VGC_DRM_HANDLE obj_handle, int32_t reason);

/** @}
    *  @cond End of VGC_DRM_License group belonging @endcond 
    */


/** @addtogroup VGC_DRM_Localization Localization
*@{
*/

/*===========================================================================*/
/** @brief This function creates localization object

@param[in,out]  obj_handle 

@retval #VGC_DRM_STATUS_OK
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Localization_CreateObject ( VGC_DRM_HANDLE *obj_handle );

/*===========================================================================*/
/** @brief This function destroys localization object

@param[in]  obj_handle 

@retval #VGC_DRM_STATUS_OK
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Localization_DestroyObject ( VGC_DRM_HANDLE obj_handle );

/*===========================================================================*/
/** @brief This function assigns license object to a localization object using the license identifier (retrieved by calling VGC_DRM_License_GetIdentifier). 

@param[in]  obj_handle - handle of the localization object
@param[in]  lic_identifier - license identifier.
@param[in]  length - length of license identifier

@retval #VGC_DRM_STATUS_OK
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Localization_AssignLicenseByIdentifier ( VGC_DRM_HANDLE obj_handle, uint8_t *lic_identifier, int32_t length);


/*===========================================================================*/
/** @brief This function retrieves localization object stratus 

@param[in]  obj_handle - handle of the localization object
@param[out] status_flags
@param[out] reserved - NOT in use

@retval #VGC_DRM_STATUS_OK
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Localization_GetStatus ( VGC_DRM_HANDLE obj_handle, uint32_t *status_flags, uint32_t *reserved );

/** @}
    * End of VGC_DRM_Localization group belonging
*/

/** @addtogroup VGC_DRM_Playback Playback
*@{
*/

/*===========================================================================*/
/** @brief This function creates playback object

@param[in,out]  obj_handle 

@retval #VGC_DRM_STATUS_OK
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Playback_CreateObject ( VGC_DRM_HANDLE *obj_handle );

/*===========================================================================*/
/** @brief This function destroys playback object

@param[in]  obj_handle 

@retval #VGC_DRM_STATUS_OK
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Playback_DestroyObject ( VGC_DRM_HANDLE obj_handle );

/*===========================================================================*/
/** @brief This function assigns license object to a playback object using the license identifier (retrieved by calling VGC_DRM_License_GetIdentifier). 

@param[in]  obj_handle - handle of the playback object
@param[in]  lic_identifier - license identifier.
@param[in]  length - length of license identifier

@retval #VGC_DRM_STATUS_OK
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Playback_AssignLicenseByIdentifier ( VGC_DRM_HANDLE obj_handle, uint8_t *lic_identifier, int32_t length);


/*===========================================================================*/
/** @brief This function retrieves playback object stratus 

@param[in]  obj_handle - handle of the playback object
@param[out] status_flags
@param[out] reserved - NOT in use

@retval #VGC_DRM_STATUS_OK
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Playback_GetStatus ( VGC_DRM_HANDLE obj_handle, uint32_t *status_flags, uint32_t *reserved );

/** @}
    * End of VGC_DRM_Playback group belonging
*/


/** @addtogroup VGC_DRM_Session Session Class
*@{
*/

/*===========================================================================*/
/**  @brief Creates an instance of the Session object and returns its handle to the client.
VGC allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_DRM_STATUS_OK if the object is created successfully, or
@retval #VGC_DRM_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_DRM_STATUS VGC_DRM_Session_CreateObject ( OUT VGC_DRM_HANDLE *obj_handle );


/*===========================================================================*/
/**  @brief Destroys the specified instance of the Session object.
VGC_DRM releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_DRM_STATUS_OK if the object was destroyed or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_DRM_STATUS VGC_DRM_Session_DestroyObject ( VGC_DRM_HANDLE obj_handle );

/*===========================================================================*/
/**  @brief SetConnectionProperties method of the Session class.
This method sets the connection properties for a specific session object. 
Those properties will be used when any communication is done using this object.

@param[in] obj_handle - handle of the object to assign the parameter to.
@param[in] url_type - contains the url_type value for this request. See \ref VGC_URL_TYPE for list of possible values
@param[in] server_host - NULL terminated ASCII string representing the server host name.
@param[in] server_port - contains the port value for this request.
@param[in] server_target - NULL terminated ASCII string representing the server target application. 

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Session_SetConnectionProperties (VGC_DRM_HANDLE      obj_handle, 
                                                        uint32_t            url_type,
                                                        IN_ARRAY uint8_t    *server_host,
                                                        uint16_t            server_port,
                                                        IN_ARRAY uint8_t    *server_target);

/*===========================================================================*/
/**  @brief ConnectToServer method of the Session class.
This method instruct the VGC DRM to connect to the DRMS. This should be called after
SGW/AUTH IP was configured and physical connection is available. This call is non-blocking
and the connection is made asynchronously. When processing is finished, VGC DRM will call
the object notification routine set via VGC_DRM_SetObjectClientNotify.

@param[in] obj_handle - handle of the object on which this operation has to be performed.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Session_ConnectToServer ( VGC_DRM_HANDLE obj_handle );

/*===========================================================================*/
/**  @brief PerformProximityCheck method of the Session class.
This method instruct the VGC DRM to perform proximity check. This should be called after
server IP was configured (via VGC_DRM_Session_SetConnectionProperties) and physical connection 
is available. This call is non-blocking and the check is made asynchronously. When processing
is finished, VGC DRM will call the object notification routine set via VGC_DRM_SetObjectClientNotify.

@param[in] obj_handle - handle of the object on which this operation has to be performed.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Session_PerformProximityCheck ( VGC_DRM_HANDLE obj_handle );

/*===========================================================================*/
/**  @brief This method retrieves the Status property of the Session object.
After Client Notification callback is called, client is expected to call this function
(only from its own context) in order to retrieve the latest session object status.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] status_flags - pointer to the "uint32_t" variable that receives the status_flags value. See \ref VGC_DRM_SESSION_STATUS_FLAGS for possible values
@param[out] extended_status  - pointer to the "uint32_t" variable that receives the extended status from DRM.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Session_GetStatus ( VGC_DRM_HANDLE obj_handle, OUT uint32_t *status_flags, OUT uint32_t *extended_status );


/*===========================================================================*/
/**  @brief This method retrieves the unique Id property of the Session object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] session_id - buffer that receives the session_id value.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Session_GetId ( VGC_DRM_HANDLE obj_handle, OUT uint32_t *session_id );

/*===========================================================================*/
/**  @brief This method used to join a session with specific ID. mainly used with HN session that was created by other side.

@param[in] obj_handle - handle of the session object on which this operation has to be performed.
@param[in] connection_type - type of the connection this session should use. See \ref VGC_URL_TYPE for list of possible values
@param[in] session_id - id of an existing session this object should join.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Session_JoinRunningSessionById(VGC_DRM_HANDLE obj_handle, uint8_t connection_type, uint32_t session_id);
/*===========================================================================*/
/**  @brief This method used to join a running session.

@param[in] obj_handle - handle of the session object on which this operation has to be performed.
@param[in] connection_type - type of the connection of the session this session should join. See \ref VGC_URL_TYPE for list of possible values

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Session_JoinRunningSession ( VGC_DRM_HANDLE obj_handle, uint8_t connection_type );

/*===========================================================================*/
/**  @brief This method gets the length of the additional headers that will be generated on message protection. those headers are required by 
            the protocol between STB and SGW. client should call this before calling VGC_DRM_Session_ProtectHttpForwardRequest in order to know 
            how much to allocate for the header parameter.

@param[in] obj_handle - handle of the session object on which this operation has to be performed.
@param[in] body_len - length of the request body.
@param[in] url_len - length of the target (I.e. application server) URL.
@param[out] headers_len - length of DRM HTTP headers required to be added to the HTTP request.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Session_GetHttpForwardRequestHeaderLen(VGC_DRM_HANDLE obj_handle, uint32_t body_len, uint32_t url_len, OUT uint32_t* headers_len);

/*===========================================================================*/
/**  @brief This method Protect (Encrypt or sign) message using DRM SAC keys. Message will be encrypted unless there is no body. 
            In such case the target_url will be signed along with other headers. Current assumption: After each call to NDS_ProtectHttpForwardRequest 
            there should be the corresponding call to NDS_RecoverHttpForwardRequest, without another call to NDS_ProtectHttpForwardRequest in between!!.

@param[in] obj_handle - handle of the session object on which this operation has to be performed.
@param[in] num_data_items - number of data items required to be protected. All items will be concatenate one after the other and be protected as one buffer.
@param[in,out] data_items - array of data items to be protected. Number of items in this list is "num_data_items". each item is in the length of corresponding data_item_len.
@param[in] data_item_len - array data items length in the length of "num_data_items".
@param[in] target_url - NULL terminated string containing the application server URL.
@param[out] headers - NULL terminated string in the HTTP headers structure (I.e. "\r\n" between headers) including T051 additional headers. 
                      Client should add those headers to the request on send.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Session_ProtectHttpForwardRequest(   VGC_DRM_HANDLE      obj_handle, 
                                                            uint32_t            num_data_items, 
                                                            IN_OUT uint8_t      **data_items, 
                                                            uint32_t            *data_item_len, 
                                                            uint8_t             *target_url, 
                                                            OUT uint8_t         *headers);
/*===========================================================================*/
/**  @brief This method recover (decrypt or check signature) message using DRM SAC keys.
            Current assumption: After each call to NDS_ProtectHttpForwardRequest there should be the corresponding call to NDS_RecoverHttpForwardRequest,
                    without another call to NDS_ProtectHttpForwardRequest in between!!

@param[in] obj_handle - handle of the session object on which this operation has to be performed.
@param[in] num_data_items - number of data items required to be recovered. All items will be concatenate one after he other and be recovered as one buffer.
@param[in,out] data_items - array of data items to be recovered. Number of items in this list is "num_data_items". each item is in the length of corresponding data_item_len.
@param[in,out] data_item_len - array data items length in the length of "num_data_items". item length may be shortened by DRMA
@param[in] headers - NULL terminated string in the HTTP headers structure (I.e. "\r\n" between headers) it should include all received headers, 
                      including status and other standard headers.
@param[in] http_status - integer with a http status, if the status is one of the headers this should be set to 0.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/

VGC_DRM_STATUS VGC_DRM_Session_RecoverHttpForwardRequest(   VGC_DRM_HANDLE      obj_handle, 
                                                            uint32_t            num_data_items, 
                                                            IN_OUT uint8_t      **data_items, 
                                                            IN_OUT uint32_t     *data_item_len, 
                                                            uint8_t             *headers, 
                                                            int32_t             http_status);

/*===========================================================================*/
/**  @brief This method gets the length of the protected message that will be generated on message protection. The client should call this before calling 
       VGC_DRM_Session_ProtectHomeNetworkMessage in order to know how much memory to allocate for the message buffer.

@param[in] obj_handle - handle of the session object on which this operation has to be performed.
@param[in,out] p_msg_len - length of the message as input. the output will be the required buffer size for the protected message.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Session_GetHomeNetworkMessageLength(VGC_DRM_HANDLE obj_handle, IN_OUT uint32_t* p_msg_len);

/*===========================================================================*/
/**  @brief This method protects (Encrypt and sign) a message using DRM SAC4 keys. 

@param[in] obj_handle - handle of the session object on which this operation has to be performed.
@param[in] p_clear_msg - message to be protected.
@param[out] p_protected_msg - protected message. length of message can be longer after protection then the original length. Client must allocate the buffer. 
                            The length will be the original message length, plus a small, non-fixed overhead.
                            Length of this buffer can be retrieved through call to VGC_DRM_Session_GetHomeNetworkMessageLength.
@param[in,out] p_msg_len - length of the message to be protected as input. will be updated to reflect the actual length after protection.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Session_ProtectHomeNetworkMessage(VGC_DRM_HANDLE obj_handle, IN const uint8_t* p_clear_msg, OUT uint8_t* p_protected_msg, IN_OUT uint32_t* p_msg_len);
/*===========================================================================*/
/**  @brief This method recovers (decrypt and check signature) a message using DRM SAC4 keys.

@param[in] obj_handle - handle of the session object on which this operation has to be performed.
@param[in] p_protected_msg - message to be recovered. 
@param[out] p_clear_msg - recovered message. length of message can be shorter after recovering then the original length. 
                        user must allocate this buffer before the call, to the size of the protected message.
@param[in,out] p_msg_len - length of the message to be recovered as input. will be updated to reflect the actual length after recovering.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/

VGC_DRM_STATUS VGC_DRM_Session_RecoverHomeNetworkMessage(VGC_DRM_HANDLE obj_handle, IN const uint8_t* p_protected_msg, OUT uint8_t* p_clear_msg, IN_OUT uint32_t* p_msg_len);


/*===========================================================================*/
/**  @brief This method sets the application release version, which is sent to the HE within the NDS-User-Agent header *
            If the set application name contains the characters '/' or '-', which are used as separators
            in the headend, they will be replaced with '_' 

@param[in] obj_handle - handle of the maintenance object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE 
@param[in] app_name – a NULL terminated string containing the application release version. 
Max size including NULL terminator is #VGC_DRM_MAX_DEVICE_APP_NAME_LEN

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_SetAppReleaseName (VGC_DRM_HANDLE obj_handle, const char *app_name);


/*===========================================================================*/
/**  @brief This method retrieves the properties string of the device at the other side of the session. used with HN sessions only.

@param[in] obj_handle - handle of the session object, must be of type #VGC_HOME_NETWORK_URL_TYPE.
@param[out] properties_str - null-terminated ASCII or ASCIIZ containing the device properties string of the peer on the other side of the session.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Session_GetPeerPropertiesStr(uint32_t obj_handle, OUT uint8_t* properties_str);

/*===========================================================================*/
/**  @brief GetProximityInfo method of the session class.
This method returns the last proximity diagnostic data: the minimal RTT from the last proximity and the time of the last proximity.

@param[in]  obj_handle      - handle of the session object on which the proximity has been performed
@param[out] p_last_try_time     - the last time a proximity try was done in SVP time
@param[out] p_rtt_status        – indicates if the 'last_rtt' data is valid. see 'VGC_DRM_RTT_STATUS_*' for optional values
@param[out] p_last_rtt      - relevant only if 'rtt_status' is VGC_DRM_RTT_STATUS_VALID. the minimal RTT in the last proximity try in milliseconds

@retval #VGC_DRM_STATUS_OK                  if the operation completed successfully and the params last_try_time and rtt_status are valid, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND    if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST     if one or more parameters are invalid (i.e. if rtt_status or last_rtt or last_try_time is NULL)
@retval #VGC_DRM_STATUS_NOT_AVAILABLE       if the proximity data is not yet available
@retval #VGC_DRM_STATUS_FAIL                if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Session_GetProximityInfo ( VGC_DRM_HANDLE obj_handle, OUT uint32_t *p_last_try_time, OUT uint32_t *p_rtt_status, OUT uint32_t *p_last_rtt);

/** @brief VGC DRM authentication format type */
typedef enum
{
      VGC_DRM_AUTHENTICATION_FORMAT_TYPE_INVALID = 0,
      VGC_DRM_AUTHENTICATION_FORMAT_TYPE_JSON = 1,
} VGC_DRM_AUTHENTICATION_FORMAT_TYPE;


/*===========================================================================*/
/**  @brief: GetAuthenticationResponseLength of the session class
This method returns the authentication response length
Prerequisites: Sac was opened

@param[in]      obj_handle                          -   the session handle
@param[out]     p_length                            -   the length of the response

@retval         #VGC_DRM_STATUS_OK                  -   if the response has been computated successfully
@retval         #VGC_DRM_STATUS_INVALID_REQUEST     -   if one of the parameters was wrong
@retval         #VGC_DRM_STATUS_SAC_NOT_ESTABLISHED -   if SAC was not established, thus the response length can't be computed
@retval         #VGC_DRM_STATUS_OBJECT_NOT_FOUND    -   if an invalid object handle was passed
@retval         #VGC_DRM_STATUS_FAIL                -   in any other error case
*/
VGC_DRM_STATUS VGC_DRM_Session_GetAuthenticationResponseLength(VGC_DRM_HANDLE obj_handle, OUT uint32_t *p_length);

/*===========================================================================*/
/**  @brief: GetAuthenticationResponse of the session class
This method gets the authentication response for client authentication.
Prerequisites: 
1. Sac was opened
2. The function NDS_GetAuthenticationResponseLength must be called prior NDS_GetAuthenticationResponse
in order to allocate the appropriate size for the authentication response buffer.

@param[in]      obj_handle                          -   the session handle
@param[in]      type                                -   for use to expose different response formats (currently only JSON supported )
@param[in]      challenge                           -   the challenge to be given by the client
@param[out]     auth_resp                           -   buffer to be filled with the generated response
@param[in]      resp_length                         -   contains the length of auth_resp buffer

@retval         #VGC_DRM_STATUS_OK                  -   if the response has been computated successfully
@retval         #VGC_DRM_STATUS_SAC_NOT_ESTABLISHED -   if SAC was not established, thus the response can't be computed
@retval         #VGC_DRM_STATUS_OBJECT_NOT_FOUND    -   if an invalid object handle was passed
@retval         #VGC_DRM_STATUS_INVALID_REQUEST     -   if one of the parameters was wrong
@retval         #VGC_DRM_STATUS_FAIL                -   in any other error case

*/ 
VGC_DRM_STATUS VGC_DRM_Session_GetAuthenticationResponse( VGC_DRM_HANDLE obj_handle,
                                                         VGC_DRM_AUTHENTICATION_FORMAT_TYPE type,                                      
                                                         const uint8_t challenge[16], 
                                                         OUT uint8_t *auth_resp, 
                                                         uint32_t resp_length );

/** @}
    * End of VGC_DRM_Session group belonging
    */

/** @addtogroup VGC_DRM_Device Device Class
*@{
*/

/*===========================================================================*/
/**  @brief Creates an instance of the Device object and returns its handle to the client.
VGC allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.
Device object is used to represent a client device in the HN who wants to consume content from the server.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_DRM_STATUS_OK if the object is created successfully, or
@retval #VGC_DRM_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_DRM_STATUS VGC_DRM_Device_CreateObject (  VGC_DRM_HANDLE *obj_handle );


/*===========================================================================*/
/**  @brief Destroys the specified instance of the Device object.
VGC_DRM releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_DRM_STATUS_OK if the object was destroyed or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_DRM_STATUS VGC_DRM_Device_DestroyObject ( VGC_DRM_HANDLE obj_handle );


/*===========================================================================*/
/**  @brief This method sets the DeviceId property of the Device object.
This call causes an asynchronous check of whether this device is a member of the domain.
When processing finished, VGC DRM will call the object notification routine set via
VGC_DRM_SetObjectClientNotify

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] device_id - array of size #VGC_DRM_ID_LEN contains the device ID this object is representing.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Device_SetDeviceId ( VGC_DRM_HANDLE obj_handle, VGC_DRM_DEVICE_ID device_id );


/*===========================================================================*/
/**  @brief This method retrieves the Status property of the Device object.
After Client Notification callback is called, client is expected to call this function
(only from its own context) in order to retrieve the latest device object status.
This function returns status bit flags indicating whether or not the device is part of
the domain as well as some additional error conditions.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] status_flags - pointer to the "uint32_t" variable that receives the status_flags value. See \ref VGC_DRM_DEVICE_STATUS_FLAGS for possible values
@param[out] reserved - pointer to the "uint32_t" variable that receives the reserved value.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Device_GetStatus ( VGC_DRM_HANDLE obj_handle, OUT uint32_t *status_flags, OUT uint32_t *reserved );


/*===========================================================================*/
/**  @brief This method retrieves the LinkType property of the Device object.
This method is used by the MW application in order to know how should the content
be protected when sending it to the HN client

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] link_type - pointer to the "uint32_t" variable that receives the link_type value. See \ref VGC_DRM_DEVICE_LINK_TYPE for possible values

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Device_GetLinkType( VGC_DRM_HANDLE obj_handle, OUT uint32_t *link_type);

/** @}
    *  @cond End of VGC_DRM_Device group belonging @endcond 
    */


/** @addtogroup VGC_DRM_Maintenance Maintenance Class
*@{
*/

/*===========================================================================*/
/**  @brief Creates an instance of the Maintenance object and returns its handle to the client.
VGC allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.
Maintenance object is used to control the DRM  component and get information on it (I.e. status)

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_DRM_STATUS_OK if the object is created successfully, or
@retval #VGC_DRM_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_CreateObject ( OUT VGC_DRM_HANDLE *obj_handle );


/*===========================================================================*/
/**  @brief Destroys the specified instance of the Maintenance object.
VGC_DRM releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_DRM_STATUS_OK if the object was destroyed or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_DestroyObject ( VGC_DRM_HANDLE obj_handle );

/*===========================================================================*/
/** @brief read Last known VGDRM secure time. This time is based on the time received from the SGW if SAC was opened. 
If SAC was not opened, then secure time might still be available, but in that case it will be based on system time and therefore not fully accurate. 
It is the callers responsibility to make sure SAC is open before reading the time and using it.

@param[in] obj_handle - handle of the DRM object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[out] sec_time - DRM secure time in SVP format (i.e. number of minutes from 00:00:00 (UTC) 1/1/1997)
@param[out] seconds - number of seconds in the minute. Not available for now and will be always zero.
@param[out] flags – currently not in use. Will currently be set to zero.

@retval #VGC_DRM_STATUS_OK if the time was received successfully
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an a valid object handle was passed but object was not found
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_NOT_AVAILABLE if time is not available - will be the case if the device was never activated, or was deactivated
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/

VGC_DRM_STATUS VGC_DRM_Maintenance_GetLastKnownTime ( VGC_DRM_HANDLE obj_handle, uint32_t *sec_time, uint32_t *seconds, uint32_t *flags);

/*===========================================================================*/
/**  @brief This method retrieves the Status property of the Maintenance object.
After Client Notification callback is called, client is expected to call this function
(only from its own context) in order to retrieve the latest maintenance object status.
This function returns status bit flags indicating the DRM component status.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] status_flags - pointer to the "uint32_t" variable that receives the status_flags value. See \ref VGC_DRM_MAINTENANCE_STATUS_FLAGS for possible values
@param[out] extended_status  - pointer to the "uint32_t" variable that receives the extended status from DRM. This value is valid only if status flag is NOT OK

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/

VGC_DRM_STATUS VGC_DRM_Maintenance_GetStatus ( VGC_DRM_HANDLE obj_handle, OUT uint32_t *status_flags, OUT uint32_t *extended_status  );

/*===========================================================================*/
/**  @brief This method retrieves the unique Device Id of this STB.

@param[in] obj_handle - handle of the object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[out] device_id - array of size #VGC_DRM_ID_LEN contains the device_id for this request.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_GetDeviceId ( VGC_DRM_HANDLE obj_handle, OUT VGC_DRM_DEVICE_ID device_id );


/*===========================================================================*/
/**  @brief This method retrieves the Domain Id of the domain this device belongs to.

@param[in] obj_handle - handle of the object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[in] domain_id - array of size #VGC_DRM_ID_LEN contains the domain_id for this request.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_GetDomainId ( VGC_DRM_HANDLE obj_handle, OUT VGC_DRM_DEVICE_ID domain_id );


/*===========================================================================*/
/**  @brief This method retrieves the applicative device Type of the device.

@param[in] obj_handle - handle of the object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[out] device_type - pointer to the "uint32_t" variable that receives the device_type value. See \ref VGC_DRM_DEVICE_TYPE for possible values.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_GetDeviceType ( VGC_DRM_HANDLE obj_handle, OUT uint32_t *device_type );


/*===========================================================================*/
/**  @brief This method sets the domain Id for the device.
Setting the domain ID doesn't make a device part of this domain.
This is used by the VGC_DRM to specify the domain it want to be belong to when connecting with H/E.

@param[in] obj_handle - handle of the object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[in] domain_id - array of size #VGC_DRM_ID_LEN contains the domain_id for this request.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_SetDomainId ( VGC_DRM_HANDLE obj_handle, IN VGC_DRM_DEVICE_ID domain_id );

/*===========================================================================*/
/**  @brief This method sets custom data for the device.

@param[in] obj_handle - handle of the object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[in] custom_data - buffer containing the custom data.
@param[in] custom_data_len - length of the data in the custom data buffer.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_SetPRBaseCustomData (VGC_DRM_HANDLE obj_handle, IN const uint8_t *custom_data, IN uint32_t custom_data_len);
/*===========================================================================*/
/**  @brief This method retrieves the unique Device properties string.

@param[in] obj_handle - handle of the object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[out] properties_str - null-terminated ASCII or ASCIIZ containing the device properties string. caller should allocate this buffer. Max length is #VGC_DRM_DEVICE_PROPERTIES_STR_MAX_LEN

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/

VGC_DRM_STATUS VGC_DRM_Maintenance_GetDevicePropertiesStr(uint32_t obj_handle, OUT uint8_t* properties_str);
/*===========================================================================*/
/**  @brief This method use to validate the properties string of an other device.

@param[in] obj_handle - handle of the object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[in] properties_str - null-terminated ASCII or ASCIIZ containing the other device properties string.
@param[out] status_flags - pointer to the "uint32_t" variable that receives the status_flags value. See \ref VGC_DRM_DEVICE_STATUS_FLAGS for possible values

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_CheckDevicePropertiesStr(uint32_t obj_handle, uint8_t* properties_str, OUT uint32_t* status_flags);

/*===========================================================================*/
/**  @brief This method retrieves the number of devices of a certain category in the domain device list. If type is VGC_DRM_DEVICE_CATEGORY_ALL all devices in the domain will be returned. 
The list do not contain the device the request is being done on.

@param[in] obj_handle - handle of the object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[in] device_category -  the category of devices which the list length is required for. See \ref VGC_DRM_DEVICE_CATEGORY for list of possible values.
           If the device_category is not in the \ref VGC_DRM_DEVICE_CATEGORY list then the function will return device_id_list_len zero.
@param[out] p_device_id_list_len - number of devices of the required type in the domain list.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_PROPERTY_NOT_AVAILABLE if the domain list is not available, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_GetDomainDeviceListLen ( VGC_DRM_HANDLE obj_handle, uint32_t device_category, OUT uint32_t *p_device_id_list_len );

/*===========================================================================*/
/**  @brief This method retrieves the list of devices of a certain category in the domain device list. If type is VGC_DRM_DEVICE_CATEGORY_ALL all devices in the domain will be returned. 
The list do not contain the device the request is being done on.

@param[in] obj_handle - handle of the object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[in] device_category -  the category of devices which the list is required for. See \ref VGC_DRM_DEVICE_CATEGORY for list of possible values.
           If the device_category is not in the \ref VGC_DRM_DEVICE_CATEGORY list then the function will return device_id_list_len zero and empty device_id_list.
@param[in] p_device_id_list_len - number of devices buffers in the p_device_id_list array.
                                  should be set according to the return value in call to #VGC_DRM_Maintenance_GetDomainDeviceListLen
@param[out] p_device_id_list_len - actual number of devices in the p_device_id_list array. must be less or equal to the input.
@param[out] p_device_id_list - array of device IDs (each in the length of #VGC_DRM_ID_LEN)
                               allocated by the caller and contain list of all device of the required type up to 'p_device_id_list_len'.

Note: In case that device list is updated between the call to #VGC_DRM_Maintenance_GetDomainDeviceListLen and #VGC_DRM_Maintenance_GetDomainDeviceList there may be a difference 
        in the value of p_device_id_list_len between input and output. if the list becomes longer, only the first p_device_id_list_len device will be reported. 
        next time the client call #VGC_DRM_Maintenance_GetDomainDeviceListLen it will get the new list length.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_PROPERTY_NOT_AVAILABLE if the domain list is not available, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_GetDomainDeviceList ( VGC_DRM_HANDLE obj_handle, uint32_t device_category, IN_OUT uint32_t* p_device_id_list_len, OUT_ARRAY VGC_DRM_DEVICE_ID* p_device_id_list);

/*===========================================================================*/
/*  @brief This method retrieves the unique Id of this chip of the chip when the device security is based on hardware.
 
@param[in] obj_handle - handle of the object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[out] p_chip_id - array of size #VGC_DRM_CHIP_ID_LEN contains the chip_id for this request.
@param[out] p_chip_id_len - on IN - size of allocated buffer for the chip id in bytes. on OUT - actual size of the chip id, which must be less than the allocated size.
 
@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE if the supplied chip id buffer is too small, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_GetChipId ( VGC_DRM_HANDLE obj_handle,  uint8_t *p_chip_id,  uint32_t *p_chip_id_len );


/*===========================================================================*/
/**  @brief This method is used to request a maintenance operation to be done by DRMA.

@param[in] obj_handle - handle of a maintenance object. can be #VGC_DRM_INVALID_OBJECT_HANDLE.
@param[in] operation - required operation to be performed. See \ref VGC_DRM_MAINTENANCE_OPERATION for possible values.
@param[in,out] flags - pointer to the "uint32_t" variable that receives the "flags" value. usage (in, out or both) and optional values depends on "operation".

@retval #VGC_DRM_STATUS_OK the request is being processed, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the request cannot be processed.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_RequestOperation(uint32_t obj_handle, uint32_t operation, uint32_t *flags);

/*===========================================================================*/
/**  @brief VGC_DRM_Maintenance_SetListenerProperties method
This method sets the IP and port used to listen to incoming requests for the specific URL types.
Note: this is asynchronous routine, i.e. returning OK doesn't means that listening actually starts.

@param[in] obj_handle - handle of the object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[in] connection_type - contains the url_type value for this request. See \ref VGC_URL_TYPE for list of possible values. 
                                                                      This function should be called with one of those two options: VGC_HOME_NETWORK_URL_TYPE, VGC_DTCPIP_URL_TYPE
@param[in] ip_address - NULL terminated ASCII string in the IPV4 format (x.x.x.x) representing the local STB IP address to open the listener on.
@param[in] port - contains the port number to open the listener on.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/

VGC_DRM_STATUS VGC_DRM_Maintenance_SetListenerProperties(uint32_t obj_handle, uint8_t connection_type, char* ip_address, uint16_t port);

/*===========================================================================*/
/**  @brief This method sets configuration properties for DRM Agent.
Each call set only one property. if property is set twice, latest set override the previous one. 
this property is saved in NVRAM and will be used form now on as override for any configuration DRMA has from config file.

@param[in] obj_handle - handle of the object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[in] property_id - ID of the property, See \ref VGC_DRM_CONFIG_PROPERTY_ID for possible values.
@param[in] property_value - value of the property. This will be translated inside DRMA based on the property_id. 
           current not implemented - If set to NULL it means remove the previous set value form NVRAM and revert back to use internal DRMA configuration.
@param[in] property_length - length of the data in the property_value buffer. should be zero if property_value is NULL.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_NOT_ALLOWED if setting this property is not allowed by DRM, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_SetConfigProperty (VGC_DRM_HANDLE obj_handle, IN uint32_t property_id, IN_ARRAY const void* property_value, IN uint32_t property_length);

/*===========================================================================*/
/**  @brief This method gets a Gateway token used for activation an home network DRM device.

@param[in] obj_handle - handle of the object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[out] token - buffer allocated by the caller that contain the token. length of this buffer should be #VGC_DRM_GW_TOKEN_MAX_LEN
@param[in,out] token_len - specifies the allocated size for the token array on entrance and the actual returned token size upon return.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE if the supplied response buffer is too small, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_PROPERTY_NOT_AVAILABLE if this device is not a GW, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_GetGatewayToken ( VGC_DRM_HANDLE obj_handle, OUT uint8_t* token, IN_OUT uint32_t* token_len);

/*===========================================================================*/
/**  @brief This method retrieves the unique Id of this STB. 
 
 @param[in] obj_handle - handle of the object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
 @param[out] stb_id - array of size #VGC_DRM_STB_ID_LEN contains the stb_id for this request.
  
  @retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
  @retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
  @retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
  @retval #VGC_DRM_STATUS_FAIL if the operation failed.
  */
VGC_DRM_STATUS VGC_DRM_Maintenance_GetStbId ( VGC_DRM_HANDLE obj_handle, OUT VGC_DRM_STB_ID stb_id );

/*===========================================================================*/
/** @brief This routine is used to get a version string for the DRM Agent that uniquely identifies the build.
           In addition to including the major and minor version gotten by NDS_GetDrmAgentVersionString(), this 
           routine provides a string containing sufficient information to uniquely identify the DRM Agent source.
           The timestamp is a string with the compilation date and time.

@param[in]  obj_handle - handle of the maintenance object on which this operation has to be performed. Can be #VGC_DRM_INVALID_OBJECT_HANDLE
@param[out] version_string   - version ASCIIZ string
@param[out] timestamp_string - timestamp ASCIIZ string

@retval #VGC_DRM_STATUS_OK if the version string was provided successfully
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an a valid object handle was passed but object was not found
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid
*/
VGC_DRM_STATUS VGC_DRM_Maintenance_GetVersionString(VGC_DRM_HANDLE obj_handle, 
                                                    uint8_t version_string[VGC_DRM_VERSION_STRING_SIZE_MAX],
                                                    uint8_t timestamp_string[VGC_DRM_TIMESTAMP_STRING_SIZE_MAX]);



/** @}
    *  @cond End of VGC_DRM_Maintenance group belonging @endcond 
    */

/** @addtogroup VGC_DRM_Status Status Class
*@{
*/

/*===========================================================================*/
/**  @brief Creates an instance of the Status object and returns its handle to the client.
VGC allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_DRM_STATUS_OK if the object is created successfully, or
@retval #VGC_DRM_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_DRM_STATUS VGC_DRM_Status_CreateObject ( OUT VGC_DRM_HANDLE *obj_handle );

/*===========================================================================*/
/**  @brief Destroys the specified instance of the Status object.
VGC_DRM releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_DRM_STATUS_OK if the object was destroyed or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_DRM_STATUS VGC_DRM_Status_DestroyObject ( IN VGC_DRM_HANDLE obj_handle );

/*===========================================================================*/
/**  @brief This method passes the drm blob.  VGC_DRM parses it and sets the
relevant properties of the status object. The EPG will later query to get those
properties. This blob was generated originally in DRMA and received via the CASI.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] blob_type - type of the blob. See \ref VGC_DRM_STATUS_BLOB_TYPE for possible values 
@param[in] status_blob - array with status blob.
@param[in] length - contains the size of the status blob, can be any size up to \ref VGC_DRM_MAX_STATUS_INFO_LEN.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_OUT_OF_RESOURCES if there is not enough memory to allocate to save the status info
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Status_SetStatusBlob ( IN VGC_DRM_HANDLE obj_handle, IN uint8_t blob_type, IN_ARRAY uint8_t *status_blob, IN uint32_t length );

/*===========================================================================*/
/**  @brief This method sets the reference handle property of the Status object.
This routine is used to associate between status blob (received via the routine VGC_DRM_Status_SetStatusBlob)
and player connection handle as passed to the application by the player. This is done in order make the
application use only one handler for all MW related requests. When the application want to get the specific error,
it call ****** to create license object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ref_handle - contains the player connection handle to be associated with status blob.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Status_SetRefHandle(IN VGC_DRM_HANDLE obj_handle, IN uint32_t ref_handle);


/*===========================================================================*/
/**  @brief GetStatus method of the status class.
This method retrieves the specific license status, the type of the status info
and the length of the status info (all originally received from VG Session).
In some cases (according to the specific status_flags) additional information is available. 
In such case the status_info_len parameter will indicate the length of the status info to be used by the application. 
The specific info is dependent on the status_flags and can be retrieved by calling #VGC_DRM_Status_GetStatusInfoByRef.

@param[in] obj_handle - contains the status object handle.
@param[out] status_flags - pointer to the "uint32_t" variable that receives the status_flags value. See \ref VGC_DRM_LICENSE_STATUS_FLAGS for possible values
@param[out] status_info_type - pointer to the "uint32_t" variable that receives the status_info_type value. See \ref VGC_DRM_STATUS_INFO_TYPE for possible values
@param[out] status_info_len - length of the status_info.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Status_GetStatus(IN uint32_t obj_handle, OUT uint32_t* status_flags, OUT uint32_t* status_info_type, uint32_t* status_info_len);

/*===========================================================================*/
/**  @brief GetStatus method of the status class.
This method retrieves the specific license status, the type of the status info
and the length of the status info (all originally received from VG Session).
In some cases (according to the specific status_flags) additional information is available. 
In such case the status_info_len parameter will indicate the length of the status info to be used by the application. 
The specific info is dependent on the status_flags and can be retrieved by calling #VGC_DRM_Status_GetStatusInfoByRef.

@param[in] obj_handle - contains the status object handle.
@param[out] status_flags - pointer to the "uint32_t" variable that receives the status_flags value. See \ref VGC_DRM_LICENSE_STATUS_FLAGS for possible values
@param[out] extended_status - pointer to the "uint32_t" variable that receives the extended status value.
@param[out] status_info_type - pointer to the "uint32_t" variable that receives the status_info_type value. See \ref VGC_DRM_STATUS_INFO_TYPE for possible values
@param[out] status_info_len - length of the status_info.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Status_GetFullStatus(IN uint32_t obj_handle, OUT uint32_t* status_flags, OUT uint32_t* extended_status, OUT uint32_t* status_info_type, uint32_t* status_info_len);

/*===========================================================================*/
/**  @brief GetStatusInfo method of the status class.
This method returns the additional status information to be used by the application.
The specific info depends on the status_flags.  Should be called if 
VGC_DRM_Status_GetStatus returns a non-zero value for status_info_len.

@param[in] obj_handle - contains the status object handle.
@param[out] status_info - buffer allocated by the caller to contain the extended license info. Buffer size can be determined by calling #VGC_DRM_Status_GetStatus
@param[in] status_info_len - length of the status_info buffer.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE if the supplied status info is too small, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Status_GetStatusInfo(IN uint32_t obj_handle, OUT_ARRAY void* status_info, IN uint32_t status_info_len);

/*===========================================================================*/
/**  @brief GetStatusByRef method of the status class.
This method retrieves the specific license status, the type of the status info
and the length of the status info (all originally received from VGV in CASI).
In some cases (according to the specific status_flags) additional information is available. 
In such case the status_info_len parameter will indicate the length of the status info to be used by the application. 
The specific info is dependent on the status_flags and can be retrieved by calling #VGC_DRM_Status_GetStatusInfoByRef.

@param[in] ref_handle - contains the player connection handle.
@param[out] status_flags - pointer to the "uint32_t" variable that receives the status_flags value. See \ref VGC_DRM_LICENSE_STATUS_FLAGS for possible values
@param[out] status_info_type - pointer to the "uint32_t" variable that receives the status_info_type value. See \ref VGC_DRM_STATUS_INFO_TYPE for possible values
@param[out] status_info_len - length of the status_info.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Status_GetStatusByRef(IN uint32_t ref_handle, OUT uint32_t* status_flags, OUT uint32_t* status_info_type, uint32_t* status_info_len);

/*===========================================================================*/
/**  @brief GetStatusByRef method of the status class.
This method retrieves the specific license status, the type of the status info
and the length of the status info (all originally received from VGV in CASI).
In some cases (according to the specific status_flags) additional information is available. 
In such case the status_info_len parameter will indicate the length of the status info to be used by the application. 
The specific info is dependent on the status_flags and can be retrieved by calling #VGC_DRM_Status_GetStatusInfoByRef.

@param[in] ref_handle - contains the player connection handle.
@param[out] status_flags - pointer to the "uint32_t" variable that receives the status_flags value. See \ref VGC_DRM_LICENSE_STATUS_FLAGS for possible values
@param[out] extended_status - pointer to the "uint32_t" variable that receives the extended status value.
@param[out] status_info_type - pointer to the "uint32_t" variable that receives the status_info_type value. See \ref VGC_DRM_STATUS_INFO_TYPE for possible values
@param[out] status_info_len - length of the status_info.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Status_GetFullStatusByRef(IN uint32_t ref_handle, OUT uint32_t* status_flags, OUT uint32_t* extended_status, OUT uint32_t* status_info_type, uint32_t* status_info_len);

/*===========================================================================*/
/**  @brief GetStatusInfoByRef method of the status class.
This method returns the additional status information to be used by the application.
The specific info depends on the status_flags.  Should be called if 
VGC_DRM_Status_GetStatusByRef returns a non-zero value for status_info_len.

@param[in] ref_handle - contains the player connection handle.
@param[out] status_info - buffer allocated by the caller to contain the extended license info. Buffer size can be determined by calling #VGC_DRM_Status_GetStatus
@param[in] status_info_len - length of the status_info buffer.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE if the supplied status info is too small, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_Status_GetStatusInfoByRef(IN uint32_t ref_handle, OUT_ARRAY void* status_info, IN uint32_t status_info_len);

/*===========================================================================*/
/**  @brief This function starts a VGDRM security resource. Typically the resource is needed for using third-party technology 
            such as PlayReady, or DTCP, where the technology in the client is secured using VGDRM
@param[in]  obj_handle       - Can be #VGC_DRM_INVALID_OBJECT_HANDLE. Otherwise it must be a valid playback object handle 
@param[out] security_handle  - a unique security handle. The caller is expected to call VGC_DRM_Playback_StopSecurityResource with 
                               this handle when the usage that requires the security resource is complete

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_Playback_StartSecurityResource (VGC_DRM_HANDLE obj_handle, uint32_t *security_handle);

/*===========================================================================*/
/**  @brief This function stops a VGDRM security resource. 
@param[in]  obj_handle       - Can be #VGC_DRM_INVALID_OBJECT_HANDLE. Otherwise it must be a valid playback object handle 
@param[in]  security_handle  - the unique security handle that was returned in the call to VGC_DRM_Playback_StartSecurityResource

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_Playback_StopSecurityResource (VGC_DRM_HANDLE obj_handle, uint32_t security_handle);

/** @}
*  @cond End of VGC_DRM_Status group belonging @endcond 
*/


#ifdef __cplusplus
}
#endif

/** @}
*  @cond End of VGC_DRM_FUNCTIONS group belonging @endcond 
**/

#endif

