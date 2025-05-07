/*
Copyright (c) NDS Limited 2006-2008

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef SYSTEMLOCATOR_H_INCLUDED
#define SYSTEMLOCATOR_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#include "system_common.h"
#include "systemlocator_xsi.h"
#include "systemlocator_xsi2.h"


/**
@if STANDALONE_ICD
@mainpage SYSTEMLOCATOR_API ICD Main Page
@par Darwin Platform components
- @ref SYSTEMLOCATOR_API
@endif
*/


/******************************************************************************/

/**
 * @defgroup SYSTEMLOCATOR_API SYSTEMLOCATOR_API : SYSTEMLOCATOR defines and functions
 * @{
 *
 * Locators contain information that uniquely identifies objects of common interest.
 *
 * The SYSTEMLOCATOR class represents objects used to locate other objects.
 *
 * A locator identifies an object in a manner that is
 * - opaque to the user
 * - protocol dependent
 * - efficient when locating the object in the database.
 *
 * Please note that Locators are intended to be opaque objects. In general, a component
 * should not read fields from a locator unless it has created the locator. The internal
 * structures of locators are liable to change on the request of the creators, and this
 * may cause "unauthorised" clients to fail.
 */


#define SYSTEMLOCATOR_IF_ID     ((uint32_t)(1U)) /*!< @brief Interface identifier */

#define SYSTEMLOCATOR_STATUS_OK               (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMLOCATOR_COMP_ID, SYSTEMLOCATOR_IF_ID, SEVERITY_NONE,    (uint32_t)0U))  /*!< @brief Success status for SYSTEMLOCATOR */
#define SYSTEMLOCATOR_STATUS_FAILED           (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMLOCATOR_COMP_ID, SYSTEMLOCATOR_IF_ID, SEVERITY_SEVERE,  (uint32_t)1U))  /*!< @brief Generic Failure status for SYSTEMLOCATOR */
#define SYSTEMLOCATOR_STATUS_BUFFER_TOO_SMALL (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMLOCATOR_COMP_ID, SYSTEMLOCATOR_IF_ID, SEVERITY_SEVERE,  (uint32_t)2U))  /*!< @brief Attempt to use a locator buffer of insufficient size */
#define SYSTEMLOCATOR_STATUS_NOT_INITIALISED  (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMLOCATOR_COMP_ID, SYSTEMLOCATOR_IF_ID, SEVERITY_SEVERE,  (uint32_t)3U))  /*!< @brief The system locator has not been initialised */

#define SYSTEMLOCATOR_NOT_IMPLEMENTED         (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMLOCATOR_COMP_ID, SYSTEMLOCATOR_IF_ID, SEVERITY_SEVERE,  (uint32_t)10U)) /*!< @brief Function not yet implemented */

typedef uint32_t SYSTEMLOCATOR_Handle; /*!< @brief Handle for SYSTEMLOCATOR objects */

#define SYSTEMLOCATOR_NULL_HANDLE             ((SYSTEMLOCATOR_Handle)0U) /*!< @brief Null handle */
#define SYSTEMLOCATOR_ILLEGAL_HANDLE          0xFFFFFFFFU /*!< @brief illegal handle value for SYSTEMLOCATOR */


/** @brief Protocols of SYSTEMLOCATOR objects.
 * The same class of objects is typically identified by a different set of identifiers
 * depending on the protocol that to which an object belongs.
*/
typedef uint32_t SYSTEMLOCATOR_Protocol;
#define SYSTEMLOCATOR_PROTOCOL_INVALID 0U
#define SYSTEMLOCATOR_PROTOCOL_DVB    1U /*!< @brief DVB object, the locator is in DVB format */
#define SYSTEMLOCATOR_PROTOCOL_OIG    2U /*!< @brief OIG object */
#define SYSTEMLOCATOR_PROTOCOL_LOCAL  3U /*!< @brief Local STB object */
#define SYSTEMLOCATOR_PROTOCOL_URI    4U /*!< @brief Object located by URI */

/****
#define SYSTEMLOCATOR_PROTOCOL_XSI    5U
#define SYSTEMLOCATOR_PROTOCOL_XSI2   6U
****/

/* IF CHANGING SEE SYSTEMLOCATOR_MAX_NUM_PROTOCOLS */

/** @brief Max number of available protocols */
/* MUST BE CHANGED IF THE LIST ABOVE CHANGES */
#define SYSTEMLOCATOR_MAX_NUM_PROTOCOLS 6U

/** @brief Type of locator.
 * The type of locator determines which class of objects it can locate.
*/
#define SYSTEMLOCATOR_TYPE_INVALID       0U
typedef uint32_t SYSTEMLOCATOR_Type;

/**
 * @brief References a network
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - #SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - #SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_NETWORK               1U

/**
 * @brief References a Transport Stream
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - #SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID
 *   - #SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID
 *   - #SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - #SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID
 *   - #SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID
 *   - #SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_TRANSPORT_STREAM      2U

/**
 * @brief References a Service
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - #SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID
 *   - #SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID
 *   - #SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID
 *   - #SYSTEMLOCATOR_PROPID_I_SERVICE_ID
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - #SYSTEMLOCATOR_PROPID_I_SERVICE_KEY
 *   - #SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_SERVICE               3U

/** @cond SHOW_DEPRECATED */
/**
 * @brief References a Programme.
 *
 * @deprecated This constant is deprecated as of I20
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - #SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID
 *   - #SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID
 *   - #SYSTEMLOCATOR_PROPID_I_SERVICE_ID
 *   - #SYSTEMLOCATOR_PROPID_I_EVENT_ID
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - #SYSTEMLOCATOR_PROPID_I_SERVICE_KEY
 *   - #SYSTEMLOCATOR_PROPID_I_EVENT_ID
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_PROGRAMME             4U
/** @endcond */

/**
 * @brief References a Programme Instance
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - #SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID
 *   - #SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID
 *   - #SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID
 *   - #SYSTEMLOCATOR_PROPID_I_SERVICE_ID
 *   - #SYSTEMLOCATOR_PROPID_I_EVENT_ID
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - #SYSTEMLOCATOR_PROPID_I_SERVICE_KEY
 *   - #SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID
 *   - #SYSTEMLOCATOR_PROPID_I_EVENT_ID
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE    5U

/** @cond SHOW_DEPRECATED */
/**
 * @brief References a Programme Collection
 *
 * @deprecated This constant is deprecated as of I20
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - #SYSTEMLOCATOR_PROPID_I_SERIES_ID
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION  6U
/** @endcond */

/**
 * @brief References a generic resource by means of a URI
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - #SYSTEMLOCATOR_PROPID_S_URI
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - N/A
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_URI_RESOURCE          8U

/**
 * @brief References a service together with its service component tags
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - #SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID
 *   - #SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID
 *   - #SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID
 *   - #SYSTEMLOCATOR_PROPID_I_SERVICE_ID
 *   - #SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - N/A
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_SERVICE_COMPONENTS    9U

/**
 * @brief References a carousel object
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - #SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID
 *   - #SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID
 *   - #SYSTEMLOCATOR_PROPID_I_SERVICE_ID
 *   - #SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG
 *   - #SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - N/A
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_CAROUSEL_OBJECT      10U

/**
 * @brief References a Video-On-Demand asset
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - #SYSTEMLOCATOR_PROPID_I_PROVIDER_ID
 *   - #SYSTEMLOCATOR_PROPID_I_ASSET_ID
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - N/A
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_VOD_ASSET            11U

/**
 * @brief References a software component
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - #SYSTEMLOCATOR_PROPID_I_COMPONENT_ID
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - N/A
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_SOFTWARE_COMPONENT   12U

/**
 * @brief References an output connection
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - #SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - N/A
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_OUTPUT_CONNECTION    13U

/**
 * @brief References an IP network port
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - #SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS
 *   - #SYSTEMLOCATOR_PROPID_I_PORT_ID
 *   - #SYSTEMLOCATOR_PROPID_S_HOST_NAME
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - N/A
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_IP_NETWORK_PORT      14U

/**
 * @brief References a file
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - #SYSTEMLOCATOR_PROPID_S_FILE
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - N/A
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_FILE                 16U

/**
 * @brief References a catalogue item
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - #SYSTEMLOCATOR_PROPID_I_ITEM_ID
 *   - #SYSTEMLOCATOR_PROPID_I_SESSION_ID
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - N/A
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_CATALOGUE_ITEM       17U

/**
 * @brief References a DVB URI
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - #SYSTEMLOCATOR_PROPID_S_DVB_URI
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - N/A
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_DVB_SI               18U

/**
 * @brief References a shared record
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - #SYSTEMLOCATOR_PROPID_I_ITEM_ID
 *   - #SYSTEMLOCATOR_PROPID_S_SHARED_RECORD
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - N/A
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_SHREC                20U

/**
 * @brief References a virtual file
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - #SYSTEMLOCATOR_PROPID_I_ITEM_ID
 *   - #SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - N/A
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_VFILE                21U

/**
 * @brief References an input connection
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - #SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - N/A
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_INPUT_CONNECTION     22U

/**
 * @brief References a PDL VOD Item
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - #SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - N/A
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM         23U

/**
 * @brief References a push VOD asset
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - #SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_PUSH_VOD_ITEM        24U

/**
 * @brief References a programme instance tracker
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - #SYSTEMLOCATOR_PROPID_I_TRACKING_ID
 *   - #SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */
#define SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE_TRACKER 25U

/**
 * @brief References a linked series
 *
 * The following fields are valid for the following protocols
 *
 * - #SYSTEMLOCATOR_PROTOCOL_DVB
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_OIG
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_LOCAL
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_URI
 *   - N/A
 * - #SYSTEMLOCATOR_PROTOCOL_XSI
 *   - #SYSTEMLOCATOR_PROPID_I_SERIES_ID
 *
 * @sa SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES
 */

#define SYSTEMLOCATOR_TYPE_SERIES               26U /*!< @brief locates a linked series */

/* IF CHANGING SEE SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES */

/** @brief Maximum numbber of object types */
/* MUST BE CHANGED IF THE LIST ABOVE CHANGES */
#define SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES    23U

#define SYSTEMLOCATOR_MAX_SIZE_ANY                   512U /*!< @brief max size for any object located by an externally defined URI locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_NETWORK                 3U /*!< @brief max size for a Network locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_TRANSPORT_STREAM        7U /*!< @brief max size for a Transport Stream locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_SERVICE                 9U /*!< @brief max size for a Service locator buffer */
/** @cond SHOW_DEPRECATED */
#define SYSTEMLOCATOR_MAX_SIZE_PROGRAMME               9U /*!< @brief max size for a Programme locator buffer
                                                               @deprecated This constant is deprecated as of I20,
                                                                           and will be removed from I22. */
#define SYSTEMLOCATOR_MAX_SIZE_PROGRAMME_COLLECTION    5U /*!< @brief max size for a ProgrammeCollection locator buffer
                                                               @deprecated This constant is deprecated as of I20,
                                                                           and will be removed from I22.*/
/** @endcond */
#define SYSTEMLOCATOR_MAX_SIZE_PROGRAMME_INSTANCE     11U /*!< @brief max size for a ProgrammeInstance locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE          512U /*!< @brief max size for a generic URI locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_DVB_URI_RESOURCE      256U /*!< @brief max size for a DVB URI locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_SERVICE_COMPONENTS    256U /*!< @brief max size for a service together with its service component tags locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_CAROUSEL_OBJECT       256U /*!< @brief max size for a carousel object locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_VOD_ASSET               9U /*!< @brief max size for a Video-On-Demand asset locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_SOFTWARE_COMPONENT      5U /*!< @brief max size for a software component locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_OUTPUT_CONNECTION       5U /*!< @brief max size for an output connection locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_INPUT_CONNECTION        5U /*!< @brief max size for an input connection locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_IP_NETWORK_PORT       256U /*!< @brief max size for an IP network port locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_FILE                  256U /*!< @brief max size for a file locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_CATALOGUE_ITEM          9U /*!< @brief max size for a catalogue item locator buffer */
#define SYSTEMLOCATOR_MAX_SIZE_SHREC                  74U /*!< @brief max size for a shared record locator */
#define SYSTEMLOCATOR_MAX_SIZE_VFILE                  74U /*!< @brief max size for a virtual file locator */
#define SYSTEMLOCATOR_MAX_SIZE_PUSH_VOD_ITEM           5U /*!< @brief max size for a push vod asset locator */
#define SYSTEMLOCATOR_MAX_SIZE_PDL_VOD_ITEM            5U /*!< @brief max size for a PDL VOD Item locator */
#define SYSTEMLOCATOR_MAX_SIZE_PROGRAMME_INSTANCE_TRACKER 7U /*!< @brief max size for a tracker locator */
#define SYSTEMLOCATOR_MAX_SIZE_SERIES                  5U /*!< @brief max size for a series locator */

/** @brief  Locator property identifiers.
 *
 * These identifiers are used for getting and setting properties of a locator.
 * The name a property identifier indicates if the property
 * is an integer (_I_) or a null-terminated array of characters (_S_).

 * IF CHANGING SEE #SYSTEMLOCATOR_PROPID_MAX_NUM_PROPS
*/
typedef uint32_t SYSTEMLOCATOR_Propid;

typedef uint32_t SYSTEMLOCATOR_propertyType;

#define SYSTEMLOCATOR_PROP_TYPE_INVALID  0U
#define SYSTEMLOCATOR_PROP_TYPE_INTEGER  1U
#define SYSTEMLOCATOR_PROP_TYPE_STRING   2U
#define SYSTEMLOCATOR_PROP_TYPE_LAST     3U

#define SYSTEMLOCATOR_PROP_ID_INVALID   (0x0U)

#define SYSTEMLOCATOR_GENERATE_PROP_ID(type, id) (((((uint32_t)type) & 0x0000FFFFU) << 16) |  \
                                                   (((uint32_t)id)   & 0x0000FFFFU))

#define SYSTEMLOCATOR_GENERATE_PROP_ID_I(id)         (SYSTEMLOCATOR_GENERATE_PROP_ID(SYSTEMLOCATOR_PROP_TYPE_INTEGER, id))

#define SYSTEMLOCATOR_PROPID_GET_TYPE(id)            (((uint32_t)id & 0xFFFF0000U) >> 16)

#define SYSTEMLOCATOR_PROPID_I_ASSET_ID              SYSTEMLOCATOR_GENERATE_PROP_ID_I(1) /*!< @brief asset id */
#define SYSTEMLOCATOR_PROPID_I_ITEM_ID               SYSTEMLOCATOR_GENERATE_PROP_ID_I(2) /*!< @brief item id*/
#define SYSTEMLOCATOR_PROPID_I_COMPONENT_ID          SYSTEMLOCATOR_GENERATE_PROP_ID_I(3) /*!< @brief software component id */
#define SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG         SYSTEMLOCATOR_GENERATE_PROP_ID_I(4) /*!< @brief stream component tag id */
#define SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS        SYSTEMLOCATOR_GENERATE_PROP_ID(SYSTEMLOCATOR_PROP_TYPE_STRING, 5) /*!< @brief stream component tags, as a string separated by "&" */
#define SYSTEMLOCATOR_PROPID_I_EVENT_ID              SYSTEMLOCATOR_GENERATE_PROP_ID_I(6) /*!< @brief event id */
/** @cond SHOW_DEPRECATED */
#define SYSTEMLOCATOR_PROPID_I_GROUP_ID              SYSTEMLOCATOR_GENERATE_PROP_ID_I(7) /*!< @brief group id
                                                             @deprecated This constant is deprecated as of I20,
                                                                         and will be removed from I22. */
#define SYSTEMLOCATOR_PROPID_I_INSTANCE_ID           SYSTEMLOCATOR_GENERATE_PROP_ID_I(8) /*!< @brief instance id
                                                             @deprecated This constant is deprecated as of I20,
                                                                         and will be removed from I22. */
/** @endcond */
#define SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS       SYSTEMLOCATOR_GENERATE_PROP_ID_I(9) /*!< @brief IPV4 address as a 32-bit unsigned number */
#define SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID   SYSTEMLOCATOR_GENERATE_PROP_ID_I(10) /*!< @brief original network id */
#define SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID  SYSTEMLOCATOR_GENERATE_PROP_ID_I(11) /*!< @brief output connection id */
#define SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS         SYSTEMLOCATOR_GENERATE_PROP_ID(SYSTEMLOCATOR_PROP_TYPE_STRING, 12) /*!< @brief path segments as a string */
#define SYSTEMLOCATOR_PROPID_I_PORT_ID               SYSTEMLOCATOR_GENERATE_PROP_ID_I(13) /*!< @brief port id */
#define SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID          SYSTEMLOCATOR_GENERATE_PROP_ID_I(14) /*!< @brief programme id */
#define SYSTEMLOCATOR_PROPID_I_PROVIDER_ID           SYSTEMLOCATOR_GENERATE_PROP_ID_I(15) /*!< @brief provider id */
#define SYSTEMLOCATOR_PROPID_I_SERIES_ID             SYSTEMLOCATOR_GENERATE_PROP_ID_I(16) /*!< @brief series id */
#define SYSTEMLOCATOR_PROPID_I_SERVICE_ID            SYSTEMLOCATOR_GENERATE_PROP_ID_I(17) /*!< @brief service id */
#define SYSTEMLOCATOR_PROPID_I_SERVICE_KEY           SYSTEMLOCATOR_GENERATE_PROP_ID_I(18) /*!< @brief service key */
#define SYSTEMLOCATOR_PROPID_I_SOURCE_ID             SYSTEMLOCATOR_GENERATE_PROP_ID_I(19) /*!< @brief source id */
#define SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID   SYSTEMLOCATOR_GENERATE_PROP_ID_I(20) /*!< @brief transport stream id */
#define SYSTEMLOCATOR_PROPID_S_HOST_NAME             SYSTEMLOCATOR_GENERATE_PROP_ID(SYSTEMLOCATOR_PROP_TYPE_STRING, 21) /*!< @brief host name or address in format defined by RFC 3986 */
#define SYSTEMLOCATOR_PROPID_S_FILE                  SYSTEMLOCATOR_GENERATE_PROP_ID(SYSTEMLOCATOR_PROP_TYPE_STRING, 22) /*!< @brief File path in format defined by RFC 3986 */
#define SYSTEMLOCATOR_PROPID_S_URI                   SYSTEMLOCATOR_GENERATE_PROP_ID(SYSTEMLOCATOR_PROP_TYPE_STRING, 23) /*!< @brief Unknown URI format encoded in format defined by RFC 3986 */
#define SYSTEMLOCATOR_PROPID_S_DVB_URI               SYSTEMLOCATOR_GENERATE_PROP_ID(SYSTEMLOCATOR_PROP_TYPE_STRING, 24) /*!< @brief DVB URI format encoded in format defined by RFC 3986 */
#define SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID    SYSTEMLOCATOR_GENERATE_PROP_ID_I(25) /*!< @brief carrier network id */
#define SYSTEMLOCATOR_PROPID_I_SESSION_ID            SYSTEMLOCATOR_GENERATE_PROP_ID_I(26) /*!< @brief Session ID */
#define SYSTEMLOCATOR_PROPID_S_SHARED_RECORD         SYSTEMLOCATOR_GENERATE_PROP_ID(SYSTEMLOCATOR_PROP_TYPE_STRING, 27) /*!< @brief shared record string */
#define SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE          SYSTEMLOCATOR_GENERATE_PROP_ID(SYSTEMLOCATOR_PROP_TYPE_STRING, 28) /*!< @brief virtual file string */
#define SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID   SYSTEMLOCATOR_GENERATE_PROP_ID_I(29) /*!< @brief input connection id */
#define SYSTEMLOCATOR_PROPID_I_TRACKING_ID           SYSTEMLOCATOR_GENERATE_PROP_ID_I(30)



/** @brief Max number of properties in id's */
/* MUST CHANGE THIS VALUE IF THE LIST ABOVE CHANGES */
#define SYSTEMLOCATOR_PROPID_MAX_NUM_PROPS 30U


/** @brief
 Initialises the system locator. This must be called before any of the
 other systemlocator interfaces are used

 This is a BLOCKING method.

 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SYSTEMLOCATOR_Init(void);

/** @brief
 Copies the properties from the source locator to the destination locator.
 The properties common to both locators are copied from the source locator
 to the destination locator. Properties NOT common to both locators
 will be ignored.

 This is a BLOCKING method.

 @param[in] destination_handle   The handle of the locator to be copied to.
 @param[in] source_handle The handle of the locator to be copied from.
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_CloneProperties(SYSTEMLOCATOR_Handle destination_handle,
                                            SYSTEMLOCATOR_Handle source_handle);

/** @brief
 Checks if the properties common to both locators are the same.
 Properties that are NOT common to both locators will be ignored.If there
 are no properties common to the locators being compared false will be written to
 match_ptr.

 This is a BLOCKING method.

 @param[in] handle_1    The handle of the first locator to be compared.
 @param[in] handle_2  The handle of the second locator to be compared.
 @param[out] match_ptr    Write true through this pointer if the common properties are the same or false if they are not.
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_CompareProperties(SYSTEMLOCATOR_Handle handle_1,
                                              SYSTEMLOCATOR_Handle handle_2,
                                              bool *match_ptr);
/** @brief
 Check if two locators identify the same object.

 This is a BLOCKING method.

 @param[in] handle               - The handle of the first locator
 @param[in] other_locator_handle - The handle of the second locator
 @param[out] match               - true if the two locators identify the same object
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_Compare(SYSTEMLOCATOR_Handle handle,
                                    SYSTEMLOCATOR_Handle other_locator_handle,
                                    bool *match);

/** @brief
 Create a locator from its external representation.

 when no longer needed the locator handle must be freed with #SYSTEMLOCATOR_Delete.

 This is a BLOCKING method.

 @param[in] external_representationPtr - A null terminated ASCII string containing
                                         the external representation of the locator {SIZENULL SIZECONST(256)}
 @param[out] handlePtr                 - The handle of the newly created locator {HANDLE}
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_Create(uint8_t *external_representationPtr,
                                   SYSTEMLOCATOR_Handle *handlePtr);

#ifdef __SYSTEMLOCATOR_ALLOC_DEBUG
#define  SYSTEMLOCATOR_Create(external_representationPtr, handlePtr) SYSTEMLOCATOR_CreateDebug(external_representationPtr, handlePtr, __FILE__, __LINE__)

SYSTEM_STATUS SYSTEMLOCATOR_CreateDebug(uint8_t *external_representationPtr,
                                        SYSTEMLOCATOR_Handle *handlePtr,
                                        const char * file,
                                        const int line);
#endif


/** @brief
 Create a locator of a given protocol and type.

 The locator is created with all relevant integer properties set to 0 and all string properties
 set to an empty string. The user can then set each property individually.

 When no longer needed the locator handle must be freed with #SYSTEMLOCATOR_Delete.

 This is a BLOCKING method.

 @param[in] protocol - The protocol of the locator to create
 @param[in] type     - The type of the locator to create
 @param[out] handle  - The handle of the newly created locator {HANDLE}
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/


SYSTEM_STATUS SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_Protocol protocol,
                                        SYSTEMLOCATOR_Type type,
                                        SYSTEMLOCATOR_Handle *handle);

#ifdef __SYSTEMLOCATOR_ALLOC_DEBUG
#define  SYSTEMLOCATOR_CreateEmpty(protocol, type, handle) SYSTEMLOCATOR_CreateEmptyDebug(protocol, type, handle, __FILE__, __LINE__)

SYSTEM_STATUS SYSTEMLOCATOR_CreateEmptyDebug(SYSTEMLOCATOR_Protocol protocol,
                                            SYSTEMLOCATOR_Type type,
                                            SYSTEMLOCATOR_Handle *handle,
                                            const char *file,
                                            const int line);
#endif


/** @brief
 Clone a locator.

 The clone has an independent life and must be eventually deleted.

 This is a BLOCKING method.

 @param[in] handle        - The handle of the locator to clone
 @param[out] clone_handle - The handle of the newly created clone {HANDLE}
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_Clone(SYSTEMLOCATOR_Handle handle,
                                  SYSTEMLOCATOR_Handle *clone_handle);

#ifdef __SYSTEMLOCATOR_ALLOC_DEBUG
#define  SYSTEMLOCATOR_Clone(handle,clone_handle) SYSTEMLOCATOR_CloneDebug(handle,clone_handle, __FILE__, __LINE__) /*!< @brief Debug version of SYSTEMLOCATOR_Clone() */

SYSTEM_STATUS SYSTEMLOCATOR_CloneDebug(SYSTEMLOCATOR_Handle handle,
                                        SYSTEMLOCATOR_Handle *clone_handle,
                                        const char *file,
                                        const int line); /*!< @brief Debug version of SYSTEMLOCATOR_Clone() */
#endif



/** @brief
 Delete a locator.

 Releases the resources used by the locator and invalidates its handle.
 Objects retrieved using this locator remain in existence after the locator
 itself is deleted, and must be eventually deleted with the
 Delete method of their own class.

 This is a BLOCKING method.

 @param[in] handle - The handle of the locator
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SYSTEMLOCATOR_Delete(SYSTEMLOCATOR_Handle handle);


#ifdef __SYSTEMLOCATOR_ALLOC_DEBUG
#define  SYSTEMLOCATOR_Delete(handle) SYSTEMLOCATOR_DeleteDebug(handle, __FILE__, __LINE__) /*!< @brief Debug version of SYSTEMLOCATOR_Delete() */

SYSTEM_STATUS SYSTEMLOCATOR_DeleteDebug(SYSTEMLOCATOR_Handle handle, const char *file, const int line); /*!< @brief Debug version of SYSTEMLOCATOR_Delete() */

#endif

/** @brief
 Get the type of the locator.

 This is a BLOCKING method.

 @param[in] handle        - The handle of the locator
 @param[out] locator_type - The type of the locator indicates which objects
                            can be retrieved from the locator
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_GetType(SYSTEMLOCATOR_Handle handle,
                                    SYSTEMLOCATOR_Type *locator_type);

/** @brief
 Get the protocol of the locator.

 This is a BLOCKING method.

 @param[in] handle            - The handle of the locator
 @param[out] locator_protocol - The protocol of the locator
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_GetProtocol(SYSTEMLOCATOR_Handle handle,
                                        SYSTEMLOCATOR_Protocol *locator_protocol);

/** @brief
 Get the size of the external representation of the locator.

 The size of the null terminated array of ASCII characters that represents the locator.

 This is a BLOCKING method.

 @param[in] handle - The handle of the locator
 @param[out] size  - The size of the representation, including the terminating null
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_GetSize(SYSTEMLOCATOR_Handle handle,
                                    uint32_t *size);

/** @brief
 Get the external URI representation of the locator.

 The representation is a null terminated array of ASCII characters.

 This is a BLOCKING method.

 @param[in] handle   - The handle of the locator
 @param[in] max_size - The maximum size of the returned array, including the terminator.
                       If the size is exceeded the string is truncated.
 @param[out] external_representation - The external representation can be used later to
                                       create another instance of the locator {SIZEPARAM(max_size) SIZECONST(256)}
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_GetURI(SYSTEMLOCATOR_Handle handle,
                                     uint32_t max_size,
                                     uint8_t *external_representation);
/** @brief
 Get an integer property of the locator.

 This is a BLOCKING method.

 @param[in] handle          - The handle of the locator
 @param[in] property_id     - The identifier of the desired property
 @param[out] property_value - The value the locator property
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_Handle handle,
                                               SYSTEMLOCATOR_Propid property_id,
                                               uint32_t *property_value);

/** @brief
 Set an integer property of the locator.

 This is a BLOCKING method.

 @param[in] handle         - The handle of the locator
 @param[in] property_id    - The identifier of the desired property
 @param[in] property_value - The new value the locator property
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_SetIntegerProperty(SYSTEMLOCATOR_Handle handle,
                                               SYSTEMLOCATOR_Propid property_id,
                                               uint32_t property_value);

/** @brief
 Get a string property of the locator.

 This is a BLOCKING method.

 @param[in] handle      - The handle of the locator
 @param[in] property_id - The identifier of the desired property
 @param[in] max_size    - The maximum size of the returned array, including the terminator.
                          If the size is exceeded the string is truncated.
 @param[out] property_value - The value of the property, a null terminated array of characters {SIZEPARAM(max_size) SIZECONST(256)}
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_GetStringProperty(SYSTEMLOCATOR_Handle handle,
                                               SYSTEMLOCATOR_Propid property_id,
                                               uint32_t max_size,
                                               uint8_t *property_value);

/** @brief
 Set a string property of the locator.

 This is a BLOCKING method.

 @param[in] handle         - The handle of the locator
 @param[in] property_id    - The identifier of the desired property
 @param[in] property_value - The new value of the property, a null terminated array of characters {SIZENULL SIZECONST(256)}
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_SetStringProperty(SYSTEMLOCATOR_Handle handle,
                                              SYSTEMLOCATOR_Propid property_id,
                                              uint8_t *property_value);
/** @brief
    Serializes the content of the Locator into the provided buffer.
    This creates an endian safe respresentation of the locator that can be transferred across IPC.
    The data serialized and copied into the buffer will not exceed the size passed in.
    The length of the serialized data copied into the buffer is returned in size.

    This is a BLOCKING method.

 @param[in] handle   - Handle to the locator buffer
 @param[out] buffer   - The buffer for serialized data to be copied to {SIZEPARAM(size) SIZECONST(512)}
 @param[in,out] size - Size of the buffer.  The number of bytes copied to the buffer is returned
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_Serialize(const SYSTEMLOCATOR_Handle handle,
                                      uint8_t* const buffer,
                                      uint32_t* const size);

#ifdef __SYSTEMLOCATOR_ALLOC_DEBUG
#define  SYSTEMLOCATOR_Serialize(handle,buffer,size) SYSTEMLOCATOR_SerializeDebug(handle,buffer,size, __FILE__, __LINE__)

SYSTEM_STATUS SYSTEMLOCATOR_SerializeDebug(const SYSTEMLOCATOR_Handle handle,
                                           uint8_t* const buffer,
                                           uint32_t* const size,
                                           const char *file,
                                           const int line);
#endif




/** @brief
    De-serializes the content of the serialized locator, creates the locator and returns a
    handle to the locator.
    The length of de-serialized data copied into the locator is returned in bytesRead.

    This is a BLOCKING method.

 @param[in] serializedBuffer - The buffer for serialized data to be copied from {SIZECONST(512)}
 @param[out] *handle         - Handle to the locator buffer.
 @param[out] *bytesReadPtr   - Number of bytes read from the serializedBuffer
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SYSTEMLOCATOR_DeSerialize(const uint8_t* const serializedBuffer,
                                        SYSTEMLOCATOR_Handle* const handle,
                                        uint32_t* const bytesReadPtr);

#ifdef __SYSTEMLOCATOR_ALLOC_DEBUG
#define  SYSTEMLOCATOR_DeSerialize(serializedBuffer,handle,bytesReadPtr) SYSTEMLOCATOR_DeSerializeDebug(serializedBuffer,handle,bytesReadPtr, __FILE__, __LINE__)

SYSTEM_STATUS SYSTEMLOCATOR_DeSerializeDebug(const uint8_t* const serializedBuffer,
                                            SYSTEMLOCATOR_Handle* const handle,
                                            uint32_t* const bytesReadPtr,
                                            const char *file,
                                            const int line);

#endif



/** @brief
    Returns the size of buffer required to hold a serialised locator

    This is a BLOCKING method

 @param[in] handle - Handle to the locator buffer
 @param[out] size  - Size of the buffer.in bytes required to store a serialised buffer
 @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_GetSerializedSize(const SYSTEMLOCATOR_Handle handle,
                                              uint32_t* const size);
/** @brief
    Terminates the system locator.

    This is a NON-BLOCKING method.

 @retval SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_Term(void);


/**  @brief Retrieves the standard component's version string, whose length cannot
  *  exceed #COMPONENT_MAX_VERSION_STRING_LENGTH.
  *
  *   This is a NON-BLOCKING method.
  *
  *  @param[out] pStaticVersionString null terminated version string
  *  @retval #SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
  *
  *
  */
SYSTEM_STATUS SYSTEMLOCATOR_GetVersionString(char* pStaticVersionString);


/* @} */

/******************************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* SYSTEMLOCATOR_H_INCLUDED */

