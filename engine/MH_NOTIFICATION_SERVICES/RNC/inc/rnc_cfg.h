/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef RNC_CFG_H_
#define RNC_CFG_H_

#include "system_common.h"
#include "systemstring.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C"
{
#endif

/** @cond PUBLIC_API */

/**
  * @addtogroup RNC_CFG
  * @{
  */

/******************************************************************************/
/** @brief RNC_CFG interface id.*/
#define RNC_CFG_IF_ID  (2u)

/** @brief RNC_CFG return type. */
typedef SYSTEM_STATUS RNC_CFG_STAT;

/** @brief RNC_CFG interface return status values. */
#define RNC_CFG_STATUS_OK				(SYSTEM_MAKE_COMPONENT_STATUS(RNC_COMP_ID, RNC_CFG_IF_ID, SEVERITY_NONE,	0))/*!< @brief success*/
#define RNC_CFG_STATUS_FAILURE			(SYSTEM_MAKE_COMPONENT_STATUS(RNC_COMP_ID, RNC_CFG_IF_ID, SEVERITY_SEVERE,	1))/*!< @brief general failure*/
#define RNC_CFG_STATUS_NOT_SUPPORTED	(SYSTEM_MAKE_COMPONENT_STATUS(RNC_COMP_ID, RNC_CFG_IF_ID, SEVERITY_WARNING,	2))/*!< @brief in case of RNC disabled*/
#define RNC_CFG_STATUS_LIST_FULL		(SYSTEM_MAKE_COMPONENT_STATUS(RNC_COMP_ID, RNC_CFG_IF_ID, SEVERITY_SEVERE,	3))/*!< @brief client list is full, can't register more clients*/

/** @brief RNC_CFG handle. */
typedef uint32_t RNC_CFG_EXT_PORT_LISTENER_H;
#define RNC_CFG_EXT_PORT_LISTENER_H_ILLEGAL ((RNC_CFG_EXT_PORT_LISTENER_H)0xffffffff)/*!< @brief illegal value for RNC_CFG_EXT_PORT_LISTENER_H*/

typedef enum
{
    RNC_CFG_DELIVERY_CHANNEL_IP,
    RNC_CFG_DELIVERY_CHANNEL_MPEG,
    RNC_CFG_DELIVERY_CHANNEL_LAST
} RNC_CFG_DELIVERY_CHANNEL;

typedef enum
{
    RNC_CFG_SIGNAL_ATM_SERVICES_UP=0,
    RNC_CFG_SIGNAL_ATM_SERVICES_DOWN,
    RNC_CFG_SIGNAL_LAST
} RNC_CFG_SIGNAL;

/*===========================================================================*/
/**  @brief A callback function to receive external port changed notifications.
  *
  *  @param[in] listener_h - client handle
  *  @param[in] ext_port - external port value
  *  @param[in] prv_data - the private data of the client.
  *                        this is the value that is given by the client in @seRNC_CFG_RegisterExternalPortChangedListener()
  *
  *  @retval void
  */
/*===========================================================================*/
typedef void (* RNC_CFG_EXT_PORT_LISTENER_CB) (	RNC_CFG_EXT_PORT_LISTENER_H listener_h,
												uint16_t ext_port,
												uint32_t prv_data);

#define RNC_CFG_EXT_PORT_LISTENER_CB_NULL ((RNC_CFG_EXT_PORT_LISTENER_CB)NULL)/*!< @brief NULL pointer to function for RNC_CFG_EXT_PORT_LISTENER_CB*/

/** @brief RNC_CFG listener handle. */
typedef uint32_t RNC_CFG_LISTENER_H;
#define RNC_CFG_LISTENER_H_ILLEGAL ((RNC_CFG_LISTENER_H)0xffffffff)/*!< @brief illegal value for RNC_CFG_LISTENER_H*/

/** @brief RNC notify types. */
typedef uint32_t RNC_CFG_EVENT_TYPE;
#define RNC_CFG_EVENT_TYPE_UNDEF ((RNC_CFG_EVENT_TYPE)0u)
#define RNC_CFG_EVENT_TYPE_ON_DEMAND_SERVER_CONNECTION_FAILED  ((RNC_CFG_EVENT_TYPE)1u) /*!< @brief The on demand server connection failed*/
#define RNC_CFG_EVENT_TYPE_LAST ((RNC_CFG_EVENT_TYPE)10u)

typedef union RNC_CFG_EVENT_DATA_TAG
{
      uint32_t http_status_code;
} RNC_CFG_EVENT_DATA;

/*TMS filtering info*/
typedef struct RNC_CFG_TMS_INFO_TAG
{
    uint32_t filtering_mode;
    uint16_t filtering_pid;
} RNC_CFG_TMS_INFO;

/*===========================================================================*/
/**  @brief A callback function to receive RNC changed notifications.
  *
  *  @param[in] listener_h - client handle
  *  @param[in] type - event type
  *  @param[in] data - pointer to event data
  *  @param[in] prv_data - the private data of the client.
  *                        this is the value that is given by the client in @seRNC_CFG_RegisterEventListener()
  *
  *  @retval void
  */
/*===========================================================================*/
typedef void (* RNC_CFG_LISTENER_CB) (	RNC_CFG_LISTENER_H	listener_h,
										RNC_CFG_EVENT_TYPE	type,
										RNC_CFG_EVENT_DATA	*data,
										uint32_t			prv_data);

#define RNC_CFG_LISTENER_CB_NULL ((RNC_CFG_LISTENER_CB)NULL)/*!< @brief NULL pointer to function for RNC_CFG_LISTENER_CB*/
/*===========================================================================*/
/**  @brief Initializes the RNC_CFG interface.
  *   All clients should call this before any further calls.
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_Init (void);

/*===========================================================================*/
/**  @brief Terminates the RNC_CFG interface.
  *   No other call is allowed after this call.
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_Term (void);

/*===========================================================================*/
/**  @brief Configure the CPE id
  *  Really set only if configuration [SETTINGS][UNIQUE_ADDRESSING_ID_TYPE]=0
  *
  *  @param[in] cpe_id - The CPE id.
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_SetCpeId(uint32_t cpe_id);
RNC_CFG_STAT RNC_CFG_SetCpeIdStr(char* cpe_id_str);

/*===========================================================================*/
/**  @brief Get current external port
  *
  *  @param[out] is_port_mapping_configured - true if the port mapping configured,
  *                                   otherwise -- false
  *  @param[out] ext_port - external port value
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_GetExternalPort(int* is_port_mapping_configured, uint16_t* ext_port);

/*===========================================================================*/
/**  @brief Register a callback function.
  *
  *  @param[in] cb - callback function for receive external port changed notifications.
  *  @param[in] prv_data - client private information. will be send back with the notification i.e. @seRNC_CFG_EXT_PORT_LISTENER_CB().
  *  @param[out] listener_h - return the handle for callback function.
  *                           This handle should be used when calling to @seRNC_CFG_UnregisterExternalPortChangedListener()
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_CFG_STATUS_LIST_FULL if list of registers is full.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_RegisterExternalPortChangedListener(RNC_CFG_EXT_PORT_LISTENER_CB cb,
														 uint32_t prv_data,
														 RNC_CFG_EXT_PORT_LISTENER_H *listener_h);

/*===========================================================================*/
/**  @brief Unregister a callback function.
  *
  *  @param[in] listener_h - The handle to the registered callback function.
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_UnregisterExternalPortChangedListener(RNC_CFG_EXT_PORT_LISTENER_H listener_h);

/*===========================================================================*/
/**  @brief Sets the On Demand server URL.
  *
  *  @param[in] url - The server URL to set (scheme://(hostname|ip)[:port]),
  *                   the string remains the property of the caller, must be deleted when needless.
  *  @retval    #RNC_CFG_STATUS_OK If successful
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_SetOnDemandServerURLChar(const char * url);
RNC_CFG_STAT RNC_CFG_SetOnDemandServerURL(SYSTEMSTRING_Handle url);

/*===========================================================================*/
/**  @brief Register a event callback function.
  *
  *  @param[in] cb - callback function for receive notifications.
  *  @param[in] prv_data - client private information. will be send back with the notification i.e. @seRNC_CFG_LISTENER_CB().
  *  @param[out] listener_h - return the handle for callback function.
  *                           This handle should be used when calling to @seRNC_CFG_UnregisterExternalPortChangedListener()
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_CFG_STATUS_LIST_FULL if list of registers is full.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_RegisterEventListener(RNC_CFG_LISTENER_CB cb,
											uint32_t prv_data,
											RNC_CFG_LISTENER_H *listener_h);

/*===========================================================================*/
/**  @brief Unregister a EVENT callback function.
  *
  *  @param[in] listener_h - The handle to the registered callback function.
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_UnregisterEventListener(RNC_CFG_LISTENER_H listener_h);

/*===========================================================================*/
/**  @brief Enabling/disabling the online RNC functionality.
  *
  *  @param[in] number_of_channels - The length of the array.
  *  @param[in] delivery_channels - The array of the online channels.
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_SetDeliveryChannel(int number_of_channels, RNC_CFG_DELIVERY_CHANNEL *delivery_channels);

/*===========================================================================*/
/**  @brief Set communication time out
  *
  *  @param[in] to - The time out, in seconds.
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_SetODSCommunicationTimeOut(uint32_t to);
/** @brief XMPP configuration struct definition
 *
 * */
typedef struct RNC_CFG_XMPP_CONFIGURATION_TAG
{
	char*				broadcaster;					/*!< @brief Broadcaster name */
	char*				connectionManagerAddress;		/*!< @brief CONNECTION_MANAGER server address as specify at CHLIN-ICD-3082 */
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    char*               pubsubNodes;                    /* List of pubsub nodes which need to be created */
    uint32_t            maxNoOfNodesSupported;          /* Max number of pubsub nodes supported for this target */
#endif
	uint32_t			connectionManagerRetries;	    /*!< @brief Connection manager retries
														            - The number of retries before retriveing a new password from ODS */
	uint32_t			connectionManagerTimeout;       /*!< @brief The wait time between retries connection to the connection manager. */
} RNC_CFG_XMPP_CONFIGURATION;

/*===========================================================================*/
/**  @brief Set XMPP configuration
  *
  *  @param[in] xmpp_configuration - A pointer to RNC_CFG_XMPP_CONFIGURATION struct
  *  								 that hold the xmpp configuration.
  *  								 The memory of this struct and all members
  *  								 should be handled by the caller and can
  *  								 be free immediatly after the function
  *  								 returned.
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_SetXMPPConfiguration( RNC_CFG_XMPP_CONFIGURATION *xmpp_configuration );


/*===========================================================================*/
/**  @brief Signal information
  *
  *  @param[in] cfgSignal - The signal information.
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_Signal(RNC_CFG_SIGNAL cfgSignal);


/*===========================================================================*/
/**  @brief Information about add/remove device from the list of connected devices.
  *  Used only in GW (configurable).
  *
  *  @param[in] add - add (true) or remove (false).
  *  @param[in] CPEID - CPE ID of device.
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of RNC disabled or this func. disable.
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_SetIPclientForForwarding(bool add, uint32_t CPEID);

/*===========================================================================*/
/**  @brief RNC_CFG_GetAndSetXMPPConfiguration [Added by Evoloution]
  *         Gets XMPP configuration for evolution projects from cfg file
  *         and sets it.
  *
  *  @param[in] void
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_GetAndSetXMPPConfiguration(void);

/*===========================================================================*/
/**  @brief RNC_CFG_GetXMPPConfiguration
  *         Gets XMPP configuration for evolution projects from cfg file
  *
  *  @param[in] void
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_GetXMPPConfiguration(RNC_CFG_XMPP_CONFIGURATION *l_xmpp_configuration);

typedef struct RNC_CFG_MQTT_CONFIGURATION_TAG
{
    char*           broker_url;            /*!< @brief aws broker URL */
    char*           cert_path;             /*!< @brief cert  */
    size_t          broker_url_len;
    size_t          cert_path_len;
    size_t          broker_port;           /*!< @brief mqtt_port*/
    size_t          mqtt_timer;            /*!< @brief retry timer value */
    bool            enable_at_bootup;      /*!< @brief whether to enable mqtt at bootup or not */
} RNC_CFG_MQTT_CONFIGURATION;

/*===========================================================================*/
/**  @brief RNC_CFG_GetMQTTConfiguration
  *         Get MQTT configuration for evolution projects from cfg file
  *         Its caller resposibiity to free the string params
  *  @param[in] MQTT Config structure
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/

RNC_CFG_STAT RNC_CFG_GetMQTTConfiguration(RNC_CFG_MQTT_CONFIGURATION *l_mqtt_configuration );

/* BEGIN_IRIS_DATA_TMS_PAM */
/* PURPOSE: Get TMS filtering mode from RNC */
/*===========================================================================*/
/**  @brief RNC_CFG_GetTMSFilteringInfo
  *         Gets TMS filtering info
  *
  *  @param[in] p_tms_info - TMS filtering info
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_GetTMSFilteringInfo(RNC_CFG_TMS_INFO *p_tms_info);
/* END_IRIS_DATA_TMS_PAM */
  
#ifdef __cplusplus
};
#endif

#endif /*RNC_CFG_H_*/

