/*
	Copyright © 2014-2016 by Cisco Systems, Inc. All rights reserved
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

#ifndef VGC_COMMON_H_
#define VGC_COMMON_H_

/**
*
* @author Rabinovich Julia
* @date 30/06/2008
* @version 2.0.0
*
* @file vgc_common.h
* @brief VideoGuard Client Common Definitions
*
* This file contains the common type definitions for all VideoGuard Client Interfaces
*/

/** @addtogroup VGC_COMMON VGC Common Definitions
* The following definitions are common for all the interfaces under the VGC component
*  @{
*/



/** @brief VGC component interface numbers */
typedef enum VGC_IF_TAG
{
    VGC_IF_UNDEF = 0,   /*!< @brief enum undefined value. */
    VGC_IF_API,         /*!< @brief Conditional Access (VGC API) interface ID. */
    VGC_IF_HLP,         /*!< @brief Helper (VGC HLP) interface ID. */
    VGC_IF_RM,          /*!< @brief Resource Manager (VGC RM) interface ID. */
    VGC_IF_AI,          /*!< @brief Application Integrity (VGC AI) interface ID. */
    VGC_IF_RP,          /*!< @brief Secure Return Path (VGC SRP) interface ID. */
    VGC_IF_APSEC,       /*!< @brief Application Security (VGC APSEC) interface ID. */
    VGC_IF_PEC,         /*!< @brief Pre-Encrypted Content (VGC PEC) interface ID. */
    VGC_IF_BNS,         /*!< @brief Broadcast Notification Server (VGC BNS) interface ID. */
    VGC_IF_NTF,         /*!< @brief Notification Library (VGC NTF) interface ID. */
    VGC_IF_SSF,         /*!< @brief SSF Library (VGC SSF) interface ID. */
    VGC_IF_ABR,         /*!< @brief ABR Sessions(VGC ABR) interface ID. */
    VGC_IF_DRM,         /*!< @brief DRM interface ID. */
    VGC_IF_CFG,         /*!< @brief Configuration interface ID. */
    VGC_IF_DSAM,		/*!< @brief DSAM interface ID. */
    VGC_IF_SESSION,     /*!< @brief Content Session interface ID. */
    VGC_IF_LAST         /*!< @brief enum last value. */
} VGC_IF;

/** @addtogroup VGC_BINARY_QUERY_RESULT VGC Binary Query Result Definitions
* The values can be returned as a result of the binary query
*  @{
*/
#define VGC_YES          1U		/*!< @brief Positive answer to a binary query such as VGC_API_SubscriberConfig_IsCardPaired. */
#define VGC_NO           0U		/*!< @brief Negative answer to a binary query. */
/** @}
* End of group VGC_BINARY_QUERY_RESULT belonging
*/


/** @addtogroup VGC_COMMON_SPECIAL_PARAMETER_VALUES Definitions of Common Special Parameter Values
*  @{
*/
#define VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE				      (SYSTEMTIME_TIMEDATE)0U			    /*!< @brief Time/date information is undefined */
#define VGC_INVALID_OBJECT_HANDLE	                           0xFFFFFFFFU			     /*!< @brief Invalid object handle in all VGC interfaces */
#define VGC_API_PARENTAL_RATING_UNAVAILABLE                     0xFFU                               /*!< @brief Invalid rating in VGC_API_PpvAction object */

/** @}
* End of group VGC_COMMON_SPECIAL_PARAMETER_VALUES belonging
*/

/**
* @addtogroup VGC_URL_TYPE URL types
* @{
*/
#define VGC_DEFAULT_AUTHENTICATION_URL_TYPE		0x01U		/*!< @brief default communication session type. Note: all values up to 0x20 are reserved*/
#define VGC_LINEAR_URL_TYPE						0x02U		/*!< @brief communication session type for linear license acquisitions.*/
#define VGC_HOME_NETWORK_URL_TYPE				0x03U		/*!< @brief communication session type for internal domain communication.*/
#define VGC_CONCURRENCY_URL_TYPE				0x05U		/*!< @brief communication session type for concurrency token acquisitions.*/
#define VGC_DTCPIP_URL_TYPE						0x06U		/*!< @brief communication session type for DTCP-IP communication.*/
#define VGC_VOD_CONNECTION_URL_TYPE				0x08U		/*!< @brief communication session type for getting licenses for VOD*/ 
#define VGC_CDN_TOKEN_CONNECTION_URL_TYPE		0x09U		/*!< @brief communication session type for getting CDN tokens from manager.*/
#define VGC_LIGHT_PROXIMITY_URL_TYPE			0x0AU		/*!< @brief communication session type for establishing a proximity-only session*/
#define VGC_CONCURRENCY_BACKUP_CONNECTION_TYPE  0x0BU		/*!< @brief for concurrency backup DCCS server */
#define VGC_TLS_ACTIVATION_CONNECTION_TYPE		0x0CU		/*!< @brief for establishing a TLS connection with the SGW in activation that requires such a connection */
#define VGC_OOB_EMM_URL_TYPE					0xA0U		/*!< @brief OOB EMM URL type.*/

/** @}
* End of VGC_URL_TYPE group belonging
*/

/**
* @addtogroup VGC_TOKEN_TYPE TOKEN types
* @{
*/

#define VGC_TOKEN_TYPE_INVALID                   0x00U    /*!< @brief invalid type.*/
#define VGC_TOKEN_TYPE_GW_GENERATED              0x01U    /*!< @brief this token was generated by GW in home network environemnt*/
#define VGC_TOKEN_TYPE_TGS		                 0x02U    /*!< @brief TGS token, recived form TGS or any other server */
/** @}
*  @cond End of VGC_TOKEN_TYPE group belonging @endcond 
*/

/** @}
* End of group VGC_COMMON belonging
*/

#endif /* VGC_COMMON_H_ */


