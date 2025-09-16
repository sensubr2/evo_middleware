/*****************************************************************************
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
/*****************************************************************************\
 \Purpose: This file contains the MW-specific data types.
\*****************************************************************************/

#ifndef TV_CORE_H
#define TV_CORE_H
/*---------------------------------------------------
   MW Specific Definitions main page
   --------------------------------------------------*/
/** @defgroup xtv_mw_defs MW Specific Definitions*/

/** @addtogroup xtv_mw_defs */
/* @{ */
/***************************************************************
 Structure Sizes
 ***************************************************************/

/* generic names for stream data sizes */
#define MW_MAX_EVENT_NAME   MW_MAX_EVENT_NAME   /*!< @brief The maximum size of event name */
#define MW_MAX_EVENT_SYNOPSIS   MW_MAX_EVENT_SYNOPSIS  /*!< @brief The maximum size of event synopsis */
#define MW_MAX_PIPS_DATA		MW_MAX_PIPS_DATA   /*!< @brief The maximum size of event purchase packets */
#define MW_MAX_PURCHASE_DATA_SIZE		MW_MAX_PURCHASE_DATA_SIZE /*!< @brief The maximum size of CA purchase packet */
#ifdef NOT_SKY_SPECIFIC
#define MW_MAX_SERIES_ID_SIZE         MW_MAX_SERIES_ID_SIZE        /*!< @brief The maximum size of series ID in DTV project */
#endif
#define MW_MAX_CATEGORY_DATA          MW_MAX_CATEGORY_DATA        /*!< @brief The maximum size of program category data */
#define MW_MAX_CREDIT_NAME_DATA         MW_MAX_CREDIT_NAME_DATA        /*!< @brief The maximum size of program credit name entries data */
#define MW_MAX_LANGS_NUM         MW_MAX_LANGS_NUM        /*!< @brief The maximum number of available EPG languages */
#define MW_CONFIG_INFO_SIZE         MW_CONFIG_INFO_SIZE        /*!< @brief The maximum size of middleware setup configuration data */
#define MW_SEMS_HANDLE_INVALID		MW_SEMS_HANDLE_INVALID 	/*!< @brief Invalid handle for the SEMS mechanism. */
#define MW_MAX_DEVICE_NAME_LEN MW_MAX_DEVICE_NAME_LEN /*!< @brief Maximum length of device name string */
#define MW_MAX_NODE_NAME_LEN MW_MAX_NODE_NAME_LEN /*!< @brief Maximum length of node name string */
#define MW_MAX_ACTIVITY_NAME_LEN MW_MAX_ACTIVITY_NAME_LEN /*!< @brief Maximum length of activity name string */
#ifdef NOT_SKY_SPECIFIC
#define MW_MAX_TIER_TABLE_LEN   MW_MAX_TIER_TABLE_LEN     /*!< @brief The maximum size of the tier table (DLA only).*/
#define SIZEOF_PRICE_STR        (12) /*!< @brief The maximum size of event price string. */
#endif

/** @brief The tag used when making calls to alarm. */
typedef XULONG    MW_ALARM_TAG;

/** @brief The handle for the monitored event, used by the SEMS mechanism. */
typedef XULONG    MW_SEMS_HANDLE;

 /***************************************************************/
 /** @brief    MW specific data regarding an #XCONNECTION. */
 /***************************************************************/
typedef struct MW_XCONN_INFO_
{
} MW_XCONN_INFO;

/** @brief MW specific stream component reference, for accessing a specific stream component on an #XCONNECTION.

 	It will normally include stream type and possibly some more specific reference in cases where more than
 	one elementary stream of the same type might be running.*/
typedef struct MW_STREAM_COMPONENT_REF_
{
} MW_STREAM_COMPONENT_REF;

/** @brief MW specific application descriptor.

	This structure will contain the parameters that identify the
 	application on that platform.*/
struct MW_APPLICATION_DESC_
{
} MW_APPLICATION_DESC;

 /** @brief MW specific streaming data.*/
struct MW_STREAM_DATA_
{
} MW_STREAM_DATA;


 /***************************************************************/
/** @brief  MW specific stream component data.
/***************************************************************/
typedef struct MW_STREAM_COMPONENT_DATA_
{
} MW_STREAM_COMPONENT_DATA;


/** @brief Structure of the cached data that complies with the middleware-specific format. */
struct MW_CACHED_PRIVATE_DATA_
{
} MW_CACHED_PRIVATE_DATA;

/** @brief Identifier for an event in the broadcast stream. */
struct MW_EVENT_REF_
{
} MW_EVENT_REF;

/** @brief Structure of the extended data that complies with the middleware-specific format. */
struct MW_EXTENDED_PRIVATE_DATA_
{
} MW_EXTENDED_PRIVATE_DATA;

/** @brief Identifier for middleware-specific locator information. */
struct MW_XLOCATOR_INFO_
{
} MW_XLOCATOR_INFO;



/***************************************************************/
 /** @brief Event configuration descriptor, see #XLOCATOR . */
/***************************************************************/
typedef struct XLOCATOR_EVENT_
{
} XLOCATOR_EVENT;


/***************************************************************/
 /** @brief Decoder configuration descriptor. See #XLOCATOR . */
/***************************************************************/
struct XLOCATOR_DECODER_
{
} XLOCATOR_DECODER;

/***************************************************************/
 /** @brief File descriptor, see #XLOCATOR . */
/***************************************************************/
struct XLOCATOR_FILE_
{
} XLOCATOR_FILE;

/***************************************************************/
 /** @brief Null locator  see #XLOCATOR . */
/***************************************************************/
struct XLOCATOR_NULL_
{
} XLOCATOR_NULL;

/***************************************************************/
 /** @brief IP program configuration descriptor, see #XLOCATOR . */
/***************************************************************/
typedef struct XLOCATOR_IP_PROGRAM_
{
} XLOCATOR_IP_PROGRAM;



/***************************************************************/
/** @brief    Configuration descriptor, to be defined by the TV
 * Core provider.
 * @ifnot DOC_48 XT-T048 contains information about building and
 *  formatting XLOCATOR descriptors. @endif
***************************************************************/

typedef struct XLOCATOR_
{
} XLOCATOR;

/** @brief Tier table status values*/
typedef enum MW_TIER_TABLE_STATUS_ {
} MW_TIER_TABLE_STATUS;

/* @} */

#endif /* TV_CORE_H */

