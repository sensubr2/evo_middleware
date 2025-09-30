/*
Copyright (c) NDS Limited 2006

  P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef VG_CADRM_TYPES_H
#define VG_CADRM_TYPES_H

/**
* @mainpage VG CADRM Component Definitions 
* @author Julia Rabinovich
* @date 08/12/2013
* @version 0.24
*
* @file vg_cadrm_types.h
* @brief This file contains the definitions of types used by VG CADRM interfaces
*
*/

#include <stdint.h>

/*****************************************************************************\
Definitions
\*****************************************************************************/
/**
* @addtogroup VG_DECLARATION Common Declarations
* @{
**/
/**
* @addtogroup VG_TYPES Internal Types
* @{
**/
typedef uint32_t VG_STATUS;   /*!<  @brief VG CADRM API return status */
typedef uint32_t VG_ULONG;   /*!<  @brief VG CADRM 32-bits unsigned integer */
typedef uint16_t  VG_USHORT;  /*!<  @brief VG CADRM 16-bits unsigned integer */
typedef uint8_t  VG_UBYTE;   /*!<  @brief VG CADRM 8-bits unsigned integer */
typedef uintptr_t VG_UPOINTER; /*!<  @brief VG CADRM x-bits unsigned integer. The size depend on pointer size (32 or 64 bits) */
/** @}
* End of VG_TYPES group belonging
*/

/**
* @addtogroup VG_STATUS Function Return Values
* @{
*/
#define VG_STATUS_OK				      0x1000U /*!<  @brief request completed successfully */
#define VG_STATUS_INVALID_REQUEST	0x1010U /*!<  @brief request failed due to one or more invalid arguments */
#define VG_STATUS_OUT_OF_RESOURCES	0x1011U /*!<  @brief request failed due to insufficient buffer size provided by the caller */
#define VG_STATUS_FAIL				   0x1100U /*!<  @brief request failed */
#define VG_STATUS_NOT_SUPPORTED     0x1101U/*!<  @brief request not supported */

/** @}
* End of VG_STATUS group belonging
*/
/** @}
* End of VG_DECLARATION group belonging
*/

/*****************************************************************************
******************************************************************************
***					  VG  INTERFACE  CONTROL              						   ***
******************************************************************************
******************************************************************************/
/**
* @addtogroup VG_CTRL Component Control
* @{
**/
/**
* @addtogroup VG_INIT_TERM_STAGE Initialization/Termination Stages
* @{
*/
#define VG_UNDEF_STAGE			  0xFFU /*!<  @brief Invalid value for init/shut stages*/

/**
* @addtogroup VG_INIT_STAGE Initialization Stages
* @{
*/
#define VG_INIT_STAGE			  0x01U /*!<  @brief VG (CADRM) may interact with OS, Drivers and system components*/
#define VG_ACTIVE_STAGE			  0x03U /*!<  @brief VG (CADRM) may interact with all MW components */
#define VG_RUN_STAGE			     0x04U /*!<  @brief MW Components may interact with VG(CADRM)*/
#define VG_SUSPEND_RESUME_STAGE		      0x05U /*!<  @brief VG (CADRM) shall enter resume from suspended mode*/
/** @}
* End of VG_INIT_STAGE group belonging
*/
/**
* @addtogroup VG_TERM_STAGE Termination Stages
* @{
*/
#define VG_STANDBY_STAGE		0x10U /*!<  @brief VG (CADRM) shall enter standby mode.*/
#define VG_SHUTDOWN_STAGE		0x11U /*!<  @brief All resources used by VG (CADRM) shall be released  */
#define VG_SUSPEND_STANDBY_STAGE		0x12U /*!<  @brief VG (CADRM) shall enter standby suspended mode*/
/** @}
* End of VG_TERM_STAGE group belonging
*/
/** @}
* End of VG_INIT_TERM_STAGE group belonging
*/

/**
* @addtogroup VG_STAGE_STATUS  Stage Completion Status
* @{
*/
#define VG_STAGE_COMPLETED		0x00U /*!<  @brief initialization/shutdown stage has been successfully achieved */
#define VG_STAGE_FAILED	   	0x01U /*!<  @brief initialization/shutdown stage failed to be achieved*/
/** @}
* End of VG_STAGE_STATUS group belonging
*/
/** @}
* End of VG_CTRL group belonging
*/
/*****************************************************************************
******************************************************************************
***					 SESSION INTERFACE								   ***
******************************************************************************
******************************************************************************/
/**
* @addtogroup VG_SESSION_API  Content Processing Session
* @{
*/

/**
* @addtogroup VG_SESSION_NTF  Session Notification Types
* @{
*/
#define VG_SESSION_NOTIFICATION_CLOSE_ACK                   0x04U /*!<  @brief Notification confirming close session completion */
#define VG_SESSION_NOTIFICATION_COMMON                      0x05U /*!<  @brief Common content processing notification */
#define VG_SESSION_NOTIFICATION_CAPVR_CONFIGURED            0x06U /*!<  @brief CA PVR specific content processing notification */
#define VG_SESSION_NOTIFICATION_OWM_SHOW                    0x07U
#define VG_SESSION_NOTIFICATION_OWM_REMOVE                  0x08U
#define VG_SESSION_NOTIFICATION_OWM                         0x09U
/*#define VG_SESSION_NOTIFICATION_OWM_REISSUE                 0x0AU*/

/** @}
* End of VG_SESSION_NTF group belonging
*/

/**
* @addtogroup VG_SESSION_PROPERTIES  Session Property Values
* @{
*/
#define VG_SESSION_RECORDING_TYPE_PROPERTY                0x01U /*!<  @brief Property used for updating recording attributes */
#define VG_SESSION_PARENTAL_RATING_PROPERTY               0x02U /*!<  @brief Property used for updating parental rating attributes */
#define VG_SESSION_STREAMING_STATUS_PROPERTY              0x03U /*!<  @brief Property used for updating streaming status. See \ref VG_SESSION_STREAMING_STATE*/
#define VG_SESSION_STREAMING_POLICY_PROPERTY              0x04U /*!<  @brief Property used for updating streaming policy */
/** @}
* End of VG_SESSION_PROPERTIES group belonging
*/

/**
* @addtogroup VG_SESSION_DESC  Session Descriptors
* @{
*/
/* the tag values 0xF0 - 0xFF are reserved for internal use, for future, etc */
#define VG_SESSION_FIRST_RESERVED_DESC_TAG          0xF0U
#define VG_SESSION_LAST_RESERVED_DESC_TAG           0xFFU
#define VG_SESSION_DVB_SCRAMBLING_ALG_DESC_TAG		0x0EU /*!<  @brief DVB Scrambling Algorithm descriptor used in common and/or stream descriptor loops of PMT request */
#define VG_SESSION_DTCP_DESC_TAG						   0x0FU /*!<  @brief DTCP descriptor used in common and/or stream descriptor loops of PMT request */
#define VG_SESSION_MPEG_CA_DESC_TAG						0x10U /*!<  @brief Descriptor carryng MPEG CA descriptor associated with stream(s) */
#define VG_SESSION_GROUP_DESC_TAG						0x11U /*!<  @brief Descriptor used for grouping other descriptors in request/response */
#define VG_SESSION_LICENSE_IDENTIFIER_DESC_TAG     0x12U /*!<  @brief Descriptor carrying DRM license identifier associated with the content */
#define VG_SESSION_STREAMING_STATE_DESC_TAG        0x13U /*!<  @brief Descriptor carrying session content streaming state in response*/
#define VG_SESSION_OPERATION_DESC_TAG					0x14U /*!<  @brief Descriptor setting content processing operation attributes. See \ref VG_SESSION_CONTENT_SOURCE, \ref VG_SESSION_CONTENT_TARGET, \ref VG_SESSION_OPERATION, \ref VG_SESSION_PROTECTION */
#define VG_SESSION_RESOURCE_DESC_TAG					0x15U /*!<  @brief Descriptor setting resources allocated for  content processing. See \ref VG_SESSION_DEVICE */
#define VG_SESSION_MEDIA_CONNECTION_DESC_TAG			0x16U /*!<  @brief Descriptor setting MW media connnection associated with content processing */
#define VG_SESSION_CLIENT_DEVICE_DESC_TAG				0x17U /*!<  @brief TBD */
#define VG_SESSION_SSID_DESC_TAG                   0x18U /*!<  @brief Descriptor setting secure session ID associated with content processing. See \ref VG_SESSION_SSID, \ref VG_SECURE_SESSION_TYPES */
#define VG_SESSION_ASSET_DESC_TAG						0x19U /*!<  @brief Descriptor setting content asset ID */
#define VG_SESSION_PLAYBACK_DESC_TAG					0x1AU /*!<  @brief Descriptor setting additional info associated with recording. See \ref VG_SESSION_PLAYBACK_DESC_FLAGS */
#define VG_SESSION_RECORDING_DESC_TAG					0x1BU /*!<  @brief Descriptor setting additional info associated with playback. See \ref VG_SESSION_RECORDING_DESC_FLAGS */
#define VG_SESSION_COOKIE_DESC_TAG						0x1CU /*!<  @brief Descriptor carryng caller's cookie */
#define VG_SESSION_DRM_RESPONSE_BLOB_DESC_TAG      0x1DU /*!<  @brief Descriptor carrying CA blob - additional data reorted by DRM subcomponent */
#define VG_SESSION_OECM_FILE_DESC_TAG              0x1EU /*!<  @brief Descriptor carrying OECM file attributes. See \ref VG_SESSION_OECM_FILE_ATTRIBUTE_VALUES */
#define VG_SESSION_MEDIA_CONNECTION_ATTRIBUTES_DESC_TAG  0x1FU /*!<  @brief Descriptor carrying additional media connection attributes. See \ref VG_SESSION_MEDIA_CONNECTION_ATTRIBUTE_VALUES*/
#define VG_SESSION_OPERATION_STATUS_DESC_TAG       0x20U /*!<  @brief Descriptor carrying content processing status. See \ref VG_SESSION_OPERATION_STATUS*/
#define VG_SESSION_STREAM_DESC_TAG						0x22U /*!<  @brief Descriptor listing elementary stream. See \ref VG_SESSION_STREAM_ACTION */
#define VG_SESSION_STREAM_LIST_DESC_TAG            0x23U /*!<  @brief Descriptor listing number of elementary streams */
#define VG_SESSION_RECORDED_PID_DESC_TAG				0x24U /*!<  @brief Descriptor listing additional CA PIDs to be recorded*/
#define VG_SESSION_REQUEST_ID_DESC_TAG					0x25U /*!<  @brief Descriptor specifying PMT request ID associated with request/response */
#define VG_SESSION_CA_RESPONSE_BLOB_DESC_TAG			0x26U /*!<  @brief Descriptor carrying CA blob - additional data reorted by CA subcomponent */
#define VG_SESSION_UCCS_DESC_TAG                   0x27U /*!<  @brief Descriptor carrying UCCS attributes associated with the content.  See \ref VG_UCCS_ATTR*/
#define VG_SESSION_CA_CONDITION_DESC_TAG           0x28U /*!<  @brief Descriptor carrying CA condition associated with list of streams See \ref VG_SESSION_CA_COND_FLAGS_VALUES*/ 
#define VG_SESSION_HFECM_DESC_TAG                  0x29U /*!<  @brief Descriptor carrying HFECM associcated with teh content */
#define VG_SESSION_CA_OPERATION_STATUS_DESC_TAG    0x2AU /*!<  @brief Descriptor carrying CA operation status reported by CA subcomponent. See \ref  VG_SESSION_CA_OPERATION_STATUS*/    
#define VG_SESSION_SERVICE_INFO_DESC_TAG           0x2BU /*!<  @brief Descriptor carrying SI Service info. See \ref VG_SESSION_TRANSPORT */
#define VG_SESSION_PROGRAM_INFO_DESC_TAG           0x2CU /*!<  @brief Descriptor carrying Program ID as signaled in PMT */
#define VG_SESSION_DRM_OPERATION_STATUS_DESC_TAG   0x2DU /*!<  @brief Descriptor carrying DRM operation status reported by DRM subcomponent. See \ref VG_SESSION_DRM_OPERATION_STATUS */
#define VG_SESSION_CONTENT_TYPE_DESC_TAG           0x2EU /*!<  @brief Descriptor carrying Content type: VOD, OTT, etc. See \ref  VG_SESSION_CONTENT_TYPES*/
#define VG_SESSION_OECM_FILE_PROCESSING_STATUS_DESC_TAG 0x2FU /*!<  @brief Descriptor carrying result of OECM file retrieval or processing. See \ref  VG_SESSION_CONTENT_TYPES*/
#define VG_SESSION_ABR_REQUEST_COOKIE_DESC_TAG     0x30U /*!<  @brief Descriptor carrying cookie specified in ABR chunk processing request */
#define VG_SESSION_CCI_DESC_TAG                    0x31U /*!<  @brief Descriptor carrying CCI Byte associated with the content.  */
#define VG_SESSION_LICENSE_AUTH_TOKEN_DESC_TAG     0x32U /*!<  @brief Descriptor carrying DRM license authorization token. */
#define VG_SESSION_CA_LICENSE_DESC_TAG             0x33U /*!<  @brief Descriptor carrying a CA License blob. See \ref VGCA_CA_LICENSE_VALIDATION_METHOD*/
#define VG_SESSION_STREAMING_POLICY_DESC_TAG          0x34U /*!<  @brief Descriptor carrying Streaming Policy - Copy control information indicator for FTA. Interpreted per project. */
#define VG_SESSION_SHARED_RESOURCES_SESSION_DESC_TAG  0x35U 
#define VG_SESSION_OWM_DATA_DESC_TAG                 0x36U
#define VG_SESSION_VG_RESPONSE_BLOB_DESC_TAG        0x37U /*!<  @brief Descriptor carrying VGE blob - unified additional data reported by VGE */

/**
* @defgroup VG_SESSION_STREAMING_STATE  Content Streaming States
* Used in VG_SESSION_STREAMING_STATE_DESC_TAG
* @{
*/
#define VG_SESSION_STREAMING_STARTED_STATE                0x01U /*!<  @brief content streaming is started*/
#define VG_SESSION_STREAMING_STOPPED_STATE                0x02U /*!<  @brief content streaming is stopped*/
/** @}
* End of VG_SESSION_STREAMING_STATE group belonging
*/

/**
* @defgroup VG_SESSION_OECM_FILE_PROCESSING_STATUS  OECM File Processing Status Values
* Used in VG_SESSION_OECM_FILE_PROCESSING_STATUS_DESC_TAG
* @{
   */
#define VG_SESSION_OECM_FILE_PROCESSING_STATUS_OK                    0x01U /*!<  @brief OECM file sucessfully retrieved and/or parsed*/
#define VG_SESSION_OECM_FILE_PROCESSING_STATUS_FAILURE               0x02U /*!<  @brief OECM file retrieval and/or parsing failed*/
/** @}
* End of VG_SESSION_OECM_FILE_PROCESSING_STATUS group belonging
*/

/**
* @defgroup VG_UCCS_ATTR  Session UCCS Attributes
* Used in VG_SESSION_UCCS_DESC_TAG
* @{
*/
#define VG_SESSION_UCCS_ATTR_APS                0x01U /*!<  @brief APS. See possible values in \ref VG_SESSION_UCCS_ATTR_APS_VALUES*/
#define VG_SESSION_UCCS_ATTR_CGMSA              0x02U /*!<  @brief CGMSA*/
#define VG_SESSION_UCCS_ATTR_HDCP               0x03U /*!<  @brief HDCP. See possible values in \ref VG_SESSION_UCCS_ATTR_HDCP_VALUES*/
#define VG_SESSION_UCCS_ATTR_RC                 0x04U /*!<  @brief Recording Control. See possible values in \ref VG_SESSION_UCCS_ATTR_RC_VALUES*/
#define VG_SESSION_UCCS_ATTR_DRM_TID_OFFSET     0x05U /*!<  @brief DRM Template ID Offset*/
#define VG_SESSION_UCCS_ATTR_TM                 0x06U /*!<  @brief Trick Modes. See possible values in \ref VG_SESSION_UCCS_ATTR_TM_VALUES */
#define VG_SESSION_UCCS_ATTR_RCED               0x07U /*!<  @brief Recorded Content Expiration Date*/
#define VG_SESSION_UCCS_ATTR_RCEP               0x08U /*!<  @brief Recorded Content Expiration Period - This attribute is mutual exclusive with RCED attribute*/
#define VG_SESSION_UCCS_ATTR_RCRD               0x09U /*!<  @brief Recorded Content Rental Duration*/
#define VG_SESSION_UCCS_ATTR_DRM_DL_ID          0x0AU /*!<  @brief DRM Device List is a set of DRM device identities, defining the devices allowed to consume the content */
/*reserved                                      0x0BU /*!<  @brief RESERVED */
#define VG_SESSION_UCCS_ATTR_ICT                0x0CU /*!<  @brief Image Constraint Token. ee possible values in \ref VG_SESSION_UCCS_ATTR_ICT_VALUES*/
#define VG_SESSION_UCCS_ATTR_EMI                0x0DU /*!<  @brief Encryption Mode Indicator. See possible values in \ref VG_SESSION_UCCS_ATTR_EMI_VALUES*/
#define VG_SESSION_UCCS_ATTR_WM                 0x0EU /*!<  @brief Watermarking */
#define VG_SESSION_UCCS_ATTR_SPC                0x0FU /*!<  @brief Shared Planner Control*/
#define VG_SESSION_UCCS_ATTR_CADRM_EXP          0x10U /*!<  @brief CA to DRM Export*/
/*reserved                                      0x11U /*!<  @brief RESERVED */
/*reserved                                      0x12U /*!<  @brief RESERVED */
#define VG_SESSION_UCCS_ATTR_DOT                0x13U /*!<  @brief Digital Only Token. See possible values in \ref VG_SESSION_UCCS_ATTR_DOT_VALUES */
#define VG_SESSION_UCCS_ATTR_RCT                0x14U /*!<  @brief Redistribution Token */
#define VG_SESSION_UCCS_ATTR_DTCPIP_EXP         0x15U /*!<  @brief DTCP IP Export */

/**
* @defgroup VG_SESSION_UCCS_ATTR_TM_VALUES TM UCCS Attribute
* @ingroup VG_UCCS_ATTR
* @{
*/
#define VG_SESSION_UCCS_ATTR_TM_FF_ALLOWED              0x00U /*!<  @brief No fast forwarding restrictions */
#define VG_SESSION_UCCS_ATTR_TM_FF_X2                   0x01U /*!<  @brief Fast forwarding limited to 2x speed, visible content */
#define VG_SESSION_UCCS_ATTR_TM_FF_X4                   0x02U /*!<  @brief Fast forwarding limited to 4x speed, visible content */
#define VG_SESSION_UCCS_ATTR_TM_FF_X6                   0x03U /*!<  @brief Fast forwarding limited to 6x speed, visible content */
#define VG_SESSION_UCCS_ATTR_TM_FF_X8                   0x04U /*!<  @brief Fast forwarding limited to 8x speed, visible content */
#define VG_SESSION_UCCS_ATTR_TM_FF_X12                  0x05U /*!<  @brief Fast forwarding limited to 12x speed, visible content */
#define VG_SESSION_UCCS_ATTR_TM_FF_X30                  0x06U /*!<  @brief Fast forwarding limited to 30x speed, visible content */
#define VG_SESSION_UCCS_ATTR_TM_FF_NOT_ALLOWED          0x07U /*!<  @brief Fast forwarding is not allowed */
#define VG_SESSION_UCCS_ATTR_TM_NO_SKIP_FW_ALLOWED      0x08U /*!<  @brief No skipping forward allowed */
/** @}
* End of VG_SESSION_UCCS_ATTR_TM_VALUES group belonging
*/

/**
* @defgroup VG_SESSION_UCCS_ATTR_APS_VALUES APS UCCS Attribute
* @ingroup VG_UCCS_ATTR
* @{
*/
#define VG_SESSION_UCCS_ATTR_APS_ENCODING_OFF               0x00U /*!<  @brief APS Copy protection encoding off */
#define VG_SESSION_UCCS_ATTR_APS_ACG_ON_SPLIT_OFF           0x01U /*!<  @brief ACG process on, split burst off */
#define VG_SESSION_UCCS_ATTR_APS_ACG_ON_SPLIT_ON_2_LINE     0x02U /*!<  @brief ACG process on, 2 line split burst on */
#define VG_SESSION_UCCS_ATTR_APS_ACG_ON_SPLIT_ON_4_LINE     0x03U /*!<  @brief ACG process on, 4 line split burst on */
/** @}
* End of VG_SESSION_UCCS_ATTR_APS_VALUES group belonging
*/

/**
* @defgroup VG_SESSION_UCCS_ATTR_CGMSA_VALUES APS UCCS Attribute
* @ingroup VG_UCCS_ATTR
* @{
*/
#define VG_SESSION_UCCS_ATTR_CGMSA_COPY_ALWAYS              0x00U /*!<  @brief CGMSA Copying not restricted */
#define VG_SESSION_UCCS_ATTR_CGMSA_COPY_NO_MORE             0x01U /*!<  @brief CGMSA No further copying is permitted */
#define VG_SESSION_UCCS_ATTR_CGMSA_COPY_ONCE                0x02U /*!<  @brief CGMSA One generation copy is permitted */
#define VG_SESSION_UCCS_ATTR_CGMSA_COPY_NEVER               0x03U /*!<  @brief CGMSA Copying is prohibited */
/** @}
* End of VG_SESSION_UCCS_ATTR_CGMSA_VALUES group belonging
*/

/**
* @defgroup VG_SESSION_UCCS_ATTR_HDCP_VALUES HDCP UCCS Attribute
* @ingroup VG_UCCS_ATTR
* @{
*/
#define VG_SESSION_UCCS_ATTR_HDCP_CONSTRAINT_OFF        0x00U /*!<  @brief HDCP checking is not required */
#define VG_SESSION_UCCS_ATTR_HDCP_CONSTRAINT_ON         0x01U /*!<  @brief HDCP checking  is required */
/** @}
* End of VG_SESSION_UCCS_ATTR_HDCP_VALUES group belonging
*/

/**
* @defgroup VG_SESSION_UCCS_ATTR_RC_VALUES RC UCCS Attribute
* @ingroup VG_UCCS_ATTR
* @{
*/
#define VG_SESSION_UCCS_ATTR_RC_NO_RECORDING            0x00U /*!<  @brief Not recordable, non-time shiftable */
#define VG_SESSION_UCCS_ATTR_RC_TIME_SHIFT_ONLY         0x01U /*!<  @brief Time shift only */
#define VG_SESSION_UCCS_ATTR_RC_CONSTRAINT_OFF          0x02U /*!<  @brief Recordable */
/** @}
* End of VG_SESSION_UCCS_ATTR_RC_VALUES group belonging
*/

/**
* @defgroup VG_SESSION_UCCS_ATTR_EMI_VALUES EMI UCCS Attribute
* @ingroup VG_UCCS_ATTR
* @{
*/
#define VG_SESSION_UCCS_ATTR_EMI_CONSTRAINT_OFF         0x00 /*!< Copying not restricted */
#define VG_SESSION_UCCS_ATTR_EMI_COPY_NO_MORE           0x01 /*!< No further copying is permitted */
#define VG_SESSION_UCCS_ATTR_EMI_COPY_ONCE              0x02 /*!< One generation copy is permitted */
#define VG_SESSION_UCCS_ATTR_EMI_COPY_NEVER             0x03 /*!< Copying is prohibited */
/** @}
* End of VG_SESSION_UCCS_ATTR_EMI_VALUES group belonging
*/

/**
* @defgroup VG_SESSION_UCCS_ATTR_DOT_VALUES DOT UCCS Attribute
** @ingroup VG_UCCS_ATTR
 @{
*/
#define VG_SESSION_UCCS_ATTR_DOT_CONSTRAINT_OFF         0x00U /*!<  @brief No digital only constraint asserted */
#define VG_SESSION_UCCS_ATTR_DOT_CONSTRAINT_ON          0x01U /*!<  @brief Digital only constraint asserted. Output on analogue video outputs is prohibited */
/** @}
* End of VG_SESSION_UCCS_ATTR_DOT_VALUES group belonging
*/

/**
* @defgroup VG_SESSION_UCCS_ATTR_ICT_VALUES ICT UCCS Attribute
* @ingroup VG_UCCS_ATTR
* @{
*/
#define VG_SESSION_UCCS_ATTR_ICT_CONSTRAINT_OFF         0x00U /*!<  @brief High definition  video output is not restricted */
#define VG_SESSION_UCCS_ATTR_ICT_CONSTRAINT_ON          0x01U /*!<  @brief High definition video is restricted to HDCP secured devices only */
/** @}
* End of VG_SESSION_UCCS_ATTR_ICT_VALUES group belonging
*/

/**
* @defgroup VG_SESSION_UCCS_ATTR_DTCPIP_EXP_VALUES DTCPIP_EXPORT UCCS Attribute
* @ingroup VG_UCCS_ATTR
* @{
*/
#define VG_SESSION_UCCS_ATTR_DTCPIP_EXP_CONSTRAINT_ON   0x00U /*!<  @brief Do not allow content transfer */
#define VG_SESSION_UCCS_ATTR_DTCPIP_EXP_CONSTRAINT_OFF  0x01U /*!<  @brief Allow content transfer */
/** @}
* End of VG_SESSION_UCCS_ATTR_DTCPIP_EXP_VALUES group belonging
*/

/**
* @defgroup VG_SESSION_UCCS_ATTR_WM_VALUES WM UCCS Attribute
* @ingroup VG_UCCS_ATTR
* @{
*/
#define VG_SESSION_UCCS_ATTR_WM_DISABLE   0x00U /*!<  @brief WM disabled */
#define VG_SESSION_UCCS_ATTR_WM_ENABLE    0x01U /*!<  @brief WM enabled */
/** @}
* End of VG_SESSION_UCCS_ATTR_WM_VALUES group belonging
*/

/** @}
* End of VG_UCCS_ATTR group belonging
*/


/**
* @defgroup VG_SESSION_CONTENT_SOURCE  Session Content Source Types
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_OPERATION_DESC_TAG
* @{
*/
#define VG_SESSION_CONTENT_SOURCE_LINEAR					0x01U /*!<  @brief Broadcasted Linear Content*/
#define VG_SESSION_CONTENT_SOURCE_BDL						0x02U /*!<  @brief Broadcasted Download Content*/
#define VG_SESSION_CONTENT_SOURCE_PDL				      0x03U /*!<  @brief Progressive Download */
#define VG_SESSION_CONTENT_SOURCE_IPTV						0x04U /*!<  @brief Content from IPTV source */
#define VG_SESSION_CONTENT_SOURCE_LOCAL_STORAGE			0x05U /*!<  @brief Content from local storage */
#define VG_SESSION_CONTENT_SOURCE_NETWORK					0x06U /*!<  @brief Content from network */
/** @}
* End of VG_SESSION_CONTENT_SOURCE group belonging
*/
/**
* @defgroup VG_SESSION_CONTENT_TARGET  Session Content Target Types
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_OPERATION_DESC_TAG
* @{
*/
#define VG_SESSION_CONTENT_TARGET_NETWORK                   0x01U /*!<  @brief TBD */
#define VG_SESSION_CONTENT_TARGET_VIEWING                   0x02U /*!<  @brief TBD */
#define VG_SESSION_CONTENT_TARGET_LOCAL_STORAGE             0x03U /*!<  @brief TBD */
#define VG_SESSION_CONTENT_TARGET_REMOTE_STORAGE            0x04U /*!<  @brief TBD */
/** @}
* End of VG_SESSION_CONTENT_TARGET group belonging
*/

/**
* @defgroup VG_SESSION_OPERATION  Session Operation Types
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_OPERATION_DESC_TAG
* @{
*/
#define VG_SESSION_OPERATION_LIVE                       0x01U /*!<  @brief TBD */
#define VG_SESSION_OPERATION_RECORD                     0x02U /*!<  @brief TBD */
#define VG_SESSION_OPERATION_PLAYBACK                   0x03U /*!<  @brief TBD */   
#define VG_SESSION_OPERATION_DATA_CAPTURE               0x04U /*!<  @brief TBD */
#define VG_SESSION_OPERATION_EXPORT                     0x05U /*!<  @brief TBD */
#define VG_SESSION_OPERATION_IMPORT                     0x06U /*!<  @brief TBD */   
#define VG_SESSION_OPERATION_TRANSCODE                  0x07U /*!<  @brief TBD */
/** @}
* End of VG_SESSION_OPERATION group belonging
*/

/**
* @defgroup VG_SESSION_DEVICE  Session Devices Types
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_RESOURCE_DESC_TAG
* @{
*/
#define VG_SESSION_DEVICE_DEMUX							0x01U /*!<  @brief TBD */
#define VG_SESSION_DEVICE_TSCHANNEL						0x02U /*!<  @brief TBD */
#define VG_SESSION_DEVICE_REMUX							0x03U /*!<  @brief TBD */   
#define VG_SESSION_DEVICE_ICAM							0x04U /*!<  @brief TBD */
/** @}
* End of VG_SESSION_DEVICE group belonging
*/ 
/**
* @defgroup VG_SESSION_PROTECTION  Session Source/Target Protection Types
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_OPERATION_DESC_TAG
* @{
*/
#define VG_SESSION_NO_PROTECTION                            0x01U /*!<  @brief TBD */
#define VG_SESSION_CA_PROTECTION							0x02U /*!<  @brief TBD */
#define VG_SESSION_DRM_PROTECTION							0x03U /*!<  @brief TBD */   
#define VG_SESSION_DTCP_PROTECTION							0x04U /*!<  @brief TBD */
#define VG_SESSION_LINK_PROTECTION							0x05U /*!<  @brief TBD */
#define VG_SESSION_PLAYREADY_PROTECTION	   			        0x06U /*!<  @brief TBD */
#define VG_SESSION_CA_KEYS_DRM_PROTECTION	   			    0x07U /*!<  @brief TBD */

/** @}
* End of VG_SESSION_PROTECTION group belonging
*/ 
/**
* @defgroup VG_SESSION_SSID  Secure Session Identifier Type
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_SSID_DESC_TAG
* @{
*/
#define VG_SESSION_SSID_UNDEFINED							  0x00U /*!<  @brief Session identifier is not provided. This value is considered as invalid for session identifier type field */
#define VG_SESSION_SSID_ID      							     0x01U /*!<  @brief Session is identified by its ID */
#define VG_SESSION_SSID_TYPE        						  0x02U /*!<  @brief Session is identified by its type. See possible secure session types  */   
#define VG_SESSION_SSID_PEER_URL    						  0x03U /*!<  @brief Session is identified by peer URL */
/** @}
* End of VG_SESSION_SSID group belonging
*/

/**
* @defgroup VG_SECURE_SESSION_TYPES  Secure Session Type
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_SSID_DESC_TAG
* @{
*/
#define VG_SESSION_TYPE_DEFAULT							  0x00U /*!<  @brief Default (main) session established between the STB and DRM Server*/
/** @}
* End of VG_SECURE_SESSION_TYPES group belonging
*/

/**
* @defgroup VG_SESSION_STREAM_ACTION  Session PMT Stream Action Types
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_STREAM_DESC_TAG
* @{
*/
#define VG_SESSION_STREAM_ACTION_ADD						   0x01U /*!<  @brief TBD */
#define VG_SESSION_STREAM_ACTION_REMOVE						0x02U /*!<  @brief TBD */
#define VG_SESSION_STREAM_ACTION_UPDATE						0x03U /*!<  @brief TBD */   
/** @}
* End of VG_SESSION_STREAM_ACTION group belonging
*/ 

/**
* @defgroup VG_SESSION_TRANSPORT  Session Source Content Transport Types
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_SERVICE_INFO_DESC_TAG 
* @{
*/
#define VG_SESSION_SOURCE_TRANSPORT_DVB						0x01U /*!<  @brief TBD */
#define VG_SESSION_SOURCE_TRANSPORT_DSS						0x02U /*!<  @brief TBD */
#define VG_SESSION_SOURCE_TRANSPORT_A3						   0x03U /*!<  @brief TBD */   
#define VG_SESSION_SOURCE_TRANSPORT_ATSC                    0x04U /*!<  @brief TBD */   
/** @}
* End of VG_SESSION_TRANSPORT group belonging
*/ 

/**
* @defgroup VG_SESSION_CA_OPERATION_STATUS  Session CA Operation Status 
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_CA_OPERATION_STATUS_DESC_TAG 
@{
*/
#define VG_SESSION_CA_OPERATION_STATUS_FAILURE						0x01U /*!<  @brief CA part of the operation failed*/
#define VG_SESSION_CA_OPERATION_STATUS_UPDATED						0x02U /*!<  @brief CA part of the operation has updated status*/
#define VG_SESSION_CA_OPERATION_STATUS_UNDEFINED					0x80U /*!<  @brief operation does not involve CA */
/** @}
* End of VG_SESSION_CA_OPERATION_STATUS group belonging
*/	

/**
* @defgroup VG_SESSION_OPERATION_STATUS  Session Cumulative Operation Status 
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_OPERATION_STATUS_DESC_TAG
* @{
*/
#define VG_SESSION_OPERATION_STATUS_OK						0U /*!<  @brief  the operation completed successfully */
#define VG_SESSION_OPERATION_STATUS_FAILURE				1U /*!<  @brief TBD */
/** @}
* End of VG_SESSION_OPERATION_STATUS group belonging
*/	
/**
* @defgroup VG_SESSION_DRM_OPERATION_STATUS  Session DRM Operation Status 
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_DRM_OPERATION_STATUS_DESC_TAG 
* @{
*/
#define VG_SESSION_DRM_OPERATION_STATUS_FAILURE                 0x01U /*!<  @brief DRM part of the operation failed*/
#define VG_SESSION_DRM_OPERATION_STATUS_UPDATED                 0x02U /*!<  @brief DRM part of the operation has updated status */
#define VG_SESSION_DRM_OPERATION_STATUS_INTERMEDIATE_FAILURE    0x04U /*!<  @brief DRM part of the operation failed intermediately */
#define VG_SESSION_DRM_OPERATION_STATUS_UNDEFINED               0x80U /*!<  @brief operation does not involve DRM */
/** @}
* End of VG_SESSION_DRM_OPERATION_STATUS group belonging
*/	

/**
* @defgroup VG_SESSION_PLAYBACK_DESC_FLAGS  Session Playback Flag Values 
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_PLAYBACK_DESC_TAG 
* @{
*/
#define VG_SESSION_PLAYBACK_OF_MANUAL_RECORDING_FLAG				0x01U /*!<  @brief TBD */
#define VG_SESSION_REVIEW_BUFFER_PLAYBACK_FLAG						0x02U /*!<  @brief TBD */
/** @}
* End of VG_SESSION_PLAYBACK_DESC_FLAGS group belonging
*/	
/**
* @defgroup VG_SESSION_RECORDING_DESC_FLAGS  Session Recording Flag Values
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_RECORDING_DESC_TAG 
* @{
*/
#define VG_SESSION_APPEND_RECORDING_FLAG				     0x01U /*!<  @brief TBD */
#define VG_SESSION_REVIEW_BUFFER_RECORDING_FLAG			  0x02U /*!<  @brief TBD */
/** @}
* End of VG_SESSION_RECORDING_DESC_FLAGS group belonging
*/	
/**
* @defgroup VG_SESSION_CONTENT_TYPES  Content Type Values
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_CONTENT_TYPE_DESC_TAG 
* @{
*/
#define VG_SESSION_CONTENT_VOD_FLAG				       0x01U /*!<  @brief Content is VOD */
#define VG_SESSION_CONTENT_OTT_FLAG			          0x02U /*!<  @brief Content is OTT */
/** @}
* End of VG_SESSION_CONTENT_TYPES group belonging
*/	

/**
* @defgroup VG_SESSION_CA_COND_FLAGS_VALUES  Session CA Condition Flag Values
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_CA_CONDITION_DESC_TAG 
* @{
*/
#define VG_SESSION_CA_SOURCE_PSEUDO_CLEAR_FLAG            0x01U /*!<  @brief Content source was signaled as scrambled, but no matching CA information found */
#define VG_SESSION_CA_SOURCE_CLEAR_FLAG                   0x02U /*!<  @brief Content source was signaled as clear */
/** @}
/* End of VG_SESSION_CA_COND_FLAGS_VALUES group belonging
*/

/**
* @defgroup VG_SESSION_OECM_FILE_ATTRIBUTE_VALUES  Session OECM File Attribute Values
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_OECM_FILE_DESC_TAG 
* @{
*/
#define VG_SESSION_OECM_FILE_URL_ATTRIBUTE            0x01U /*!<  @brief Attribute carrying OECM file URL */
#define VG_SESSION_OECM_FILE_DATA_ATTRIBUTE           0x02U /*!<  @brief Attribute carrying OECM file buffer address */
#define VG_SESSION_OECM_FILE_SIZE_ATTRIBUTE           0x03U /*!<  @brief Attribute carrying OECM file size */
#define VG_SESSION_OECM_FILE_FECM_ATTRIBUTE           0x04U /*!<  @brief Attribute carrying FECM needed for aquiring OECM file */
/** @}
/* End of VG_SESSION_OECM_FILE_ATTRIBUTE_VALUES group belonging
*/

/**
* @defgroup VG_SESSION_MEDIA_CONNECTION_ATTRIBUTE_VALUES  Session Media Connection Attribute Values
* @ingroup VG_SESSION_DESC
* Used in VG_SESSION_MEDIA_CONNECTION_ATTRIBUTES_DESC_TAG 
* @{
*/
#define VG_SESSION_MEDIA_CONNECTION_HANDLE_ATTRIBUTE                 0x01U /*!<  @brief Attribute carrying external media connection handle */
#define VG_SESSION_MEDIA_CONNECTION_CONTEXT_HANDLE_ATTRIBUTE         0x02U /*!<  @brief Attribute carrying media connection context handle*/
#define VG_SESSION_MEDIA_CONNECTION_EXTERNAL_SESSION_ID_ATTRIBUTE    0x03U /*!<  @brief Attribute carrying external media connection session ID*/
/** @}
/* End of VG_SESSION_MEDIA_CONNECTION_ATTRIBUTE_VALUES group belonging
*/

/** @}
* End of VG_SESSION_DESC group belonging
*/
/**
* @addtogroup VG_SESSION_SPECIAL_VALUES  Special Values
* @{
*/
#define VG_SESSION_INVALID_CA_CONDITION_ID      0xFFFFFFFFU
#define VG_SESSION_UNDEFINED_TS_ID				0xFFFFU
#define VG_SESSION_UNDEFINED_ON_ID				0xFFFFU
#define VG_SESSION_UNDEFINED_SERVICE_ID			0xFFFFU
#define VG_SESSION_INVALID_SESSION_HANDLE		0xFFFFFFFFU
#define VG_SESSION_INVALID_STREAMING_POLICY     0xFFFFFFFFU

/** @}
* End of VG_SESSION_SPECIAL_VALUES group belonging
*/

/**
* @addtogroup VG_SESSION_OWM_ATTR
* @{
*/
#define VG_SESSION_OWM_BLOB_ATTR_ID             0x01
#define VG_SESSION_OWM_DEVICE_ID_ATTR_ID        0x02
#define VG_SESSION_OWM_SOURCE_ATTR_ID             0x03
/*#define VG_SESSION_OWM_CONTENT_TAG_ATTR_ID      0x04*/
/** @}
* End of VG_SESSION_OWM_ATTR group belonging
*/

/**
* @addtogroup VG_SESSION_OWM_SOURCE
* @{
*/
#define VG_SESSION_OWM_SOURCE_CA             0x01
#define VG_SESSION_OWM_SOURCE_DRM            0x02
/** @}
* End of VG_SESSION_OWM_SOURCE group belonging
*/



#define VG_SESSION_OWM_IMAGE_PNG_FORMAT      0x01
#define VG_SESSION_OWM_IMAGE_RGB32_FORAMT    0x02
/** @}
* End of VG_SESSION_API group belonging
*/	

#endif/* VG_CADRM_TYPES_H*/
