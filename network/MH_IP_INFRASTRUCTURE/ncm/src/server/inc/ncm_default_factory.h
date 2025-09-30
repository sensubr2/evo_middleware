#ifndef _NCM_DEFAULT_FACTORY_
#define _NCM_DEFAULT_FACTORY_
/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

#define NCM_DEFAULT_FACTORY_FILE_NAME       "ncm_default_factory.cfg"

#define NCM_CONF_SECTION_NAME               "CONFIGURATION"
#define NCM_SERVER_NB_INTERFACE             "NB_INTERFACE"
#define NCM_SERVER_KEEP_ALL_BOOT_ROUTE      "KEEP_ALL_BOOT_ROUTE"
#define NCM_SERVER_KEEP_BOOT_IPV4_DEFAULT_ROUTE  "KEEP_BOOT_IPV4_DEFAULT_ROUTE"
#define NCM_SERVER_KEEP_BOOT_IPV6_DEFAULT_ROUTE  "KEEP_BOOT_IPV6_DEFAULT_ROUTE"
#define NCM_SERVER_KEEP_BOOT_DNS            "KEEP_BOOT_DNS"
#define NCM_SERVER_NB_ADD_ROUTE             "NB_ADD_ROUTE"
#define NCM_SERVER_NB_DEL_ROUTE             "NB_DEL_ROUTE"
#define NCM_SERVER_NB_SET_DNS               "NB_SET_DNS"

#define NCM_INTERFACE_SECTION_NAME          "INTERFACE"
#define NCM_SERVER_INTERFACE_NAME           "NAME"
#define NCM_SERVER_KEEP_IPV4_BOOT_ADDRESS   "KEEP_IPV4_ADDRESS"
#define NCM_SERVER_KEEP_IPV6_BOOT_ADDRESS   "KEEP_IPV6_ADDRESS"
#define NCM_SERVER_NB_ADD_ADDRESS           "NB_ADD_ADDRESS"
#define NCM_SERVER_NB_DEL_ADDRESS           "NB_DEL_ADDRESS"
#define NCM_SERVER_STATELESS_ENABLE         "IS_STATELESS_ENABLE"
#define NCM_SERVER_STATELESS_OPTIONS        "STATELESS_OPTIONS"
#define NCM_SERVER_DHCP_OPTIONS             "DHCP_OPTIONS"
#define NCM_SERVER_IF_FLAGS                 "FLAGS"
#define NCM_SERVER_IF_MTU                   "MTU"
#define NCM_SERVER_IF_IS_ENABLED            "IS_ENABLED"

#define NCM_ADD_ROUTE_SECTION_NAME          "ADD_ROUTE"
#define NCM_DEL_ROUTE_SECTION_NAME          "DEL_ROUTE"
#define NCM_SERVER_ROUTE_FLAGS              "FLAGS"
#define NCM_SERVER_ROUTE_DEST               "DESTINATION"
#define NCM_SERVER_ROUTE_NETMASK            "NETMASK"
#define NCM_SERVER_ROUTE_GATEWAY            "GATEWAY"
#define NCM_SERVER_ROUTE_INTERFACE          "INTERFACE"


#define NCM_ADD_ADDRESS_SECTION             "ADD_ADDRESS_"
#define NCM_DEL_ADDRESS_SECTION             "DEL_ADDRESS_"

#define NCM_TIME_CONF_SECTION_NAME          "TIME_CONFIGURATION"
#define NCM_SERVER_TIME_IS_SERVER_ENABLED   "IS_SERVER_ENABLED"
#define NCM_SERVER_TIME_PERIOD              "PERIOD"
#define NCM_SERVER_TIME_REQUEST_TIMEOUT     "REQUEST_TIMEOUT"
#define NCM_SERVER_TIME_RETRY_DELAY         "RETRY_DELAY"

#ifdef MOCA_SUPPORTED
#define NCM_SERVER_NB_MOCA_INTERFACES       "NB_MOCA_INTERFACES"
#define NCM_SERVER_MOCA_SECTION_NAME        "MOCA"
#define NCM_SERVER_MOCA_INTERFACE_NAME      "NAME"
#define NCM_SERVER_MOCA_IS_OSP_DEVICE       "IS_OSP_DEVICE"
#define NCM_SERVER_MOCA_OPERATING_BAND      "OPERATING_BAND"
#define NCM_SERVER_MOCA_ENABLE_SINGLE_CHANNEL_MODE  "ENABLE_SINGLE_CHANNEL_MODE"
#define NCM_SERVER_MOCA_BEACON_CHANNEL      "BEACON_CHANNEL"
#define NCM_SERVER_MOCA_CHANNEL_FREQUENCY   "CHANNEL_FREQUENCY"
#define NCM_SERVER_MOCA_TABOO_START         "TABOO_START"
#define NCM_SERVER_MOCA_TABOO_MASK          "TABOO_MASK"
#define NCM_SERVER_MOCA_IS_BRIDGING_ENABLED   "IS_BRIDGING_ENABLED"
#define NCM_SERVER_MOCA_IS_PREFERRED_NC     "IS_PREFERRED_NC"
#define NCM_SERVER_MOCA_PASSWORD            "PASSWORD"
#endif /* MOCA_SUPPORTED */

#endif /* _NCM_DEFAULT_FACTORY_ */
