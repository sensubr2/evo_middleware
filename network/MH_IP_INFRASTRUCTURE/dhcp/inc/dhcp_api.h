/*
   Copyright (c) NDS Limited 2005-2012

   P R O P R I E T A R Y  & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/* 
PROJECT      : $project $
COMPONENT    : $component $ 
INTERFACE    : $filename.h
IDENTIFIER   : $Id   $
CREATION     : $date $
AUTHOR         $author $ 
REVISION     : $revision $ 
MODIFICATION : $Author: smartien $    $Date: 2012/08/10 17:02:34 $    $Modtime:  $  
DESCRIPTION  : Description of what the file is for.

TODO - All above fields should be automatically extracted from clear case
 */


/** 
 * @mainpage DHCP - Dynamic Host Configuration Client
 * 
 * @author Jean-Bernard Berque
 * @version 2.1.0
 * @date 03/28/2011
 *
 * Updated on 08/10/2012 by Sylvain MARTIENNE.
 */


/**
 * @defgroup DHCP_API DHCP_API : DHCP client API
 * 
 *  The DHCP component is a DHCP client. It allows to request an address for a
 *  network interface and to get specific configuration parameters from a DHCP server.
 *
 */



#ifndef DHCP_API_H_
#define DHCP_API_H_

#ifdef __cplusplus
extern "C" {
#endif

/** @addtogroup DHCP_API
 *  @{
 */


    /* Includes show dependency 
     */
#include <stdbool.h>
#include <system_common.h>
#include <net/if.h> /* for IF_NAMESIZE */
#include <netinet/in.h>
//#include <xstd.h>
#include <dhcp.h>


#define DHCP_API_ID             (1) /*!< @brief ID for DHCP API. */


    /* DHCP client return values */

#define DHCP_STATUS_OK                      (SYSTEM_MAKE_COMPONENT_STATUS(DHCP_COMP_ID, DHCP_API_ID, SEVERITY_NONE,   0))  /*!< @brief  Success status for DHCP */
#define DHCP_STATUS_ERR_SERVER_TIMEOUT      (SYSTEM_MAKE_COMPONENT_STATUS(DHCP_COMP_ID, DHCP_API_ID, SEVERITY_SEVERE, 1))   /*!< @brief  The DHCP server has not answered before the expiration of a timer */
#define DHCP_STATUS_ERR_INVALID_PARAMETER   (SYSTEM_MAKE_COMPONENT_STATUS(DHCP_COMP_ID, DHCP_API_ID, SEVERITY_SEVERE, 2))   /*!< @brief  Some parameters of the function are invalid */
#define DHCP_STATUS_ERR_NO_MEMORY           (SYSTEM_MAKE_COMPONENT_STATUS(DHCP_COMP_ID, DHCP_API_ID, SEVERITY_SEVERE, 3))   /*!< @brief  Not enough memory to perform the requested operation */
#define DHCP_STATUS_ERR_INTERNAL            (SYSTEM_MAKE_COMPONENT_STATUS(DHCP_COMP_ID, DHCP_API_ID, SEVERITY_SEVERE, 4))   /*!< @brief  Internal error (should not happen) */
#define DHCP_STATUS_ERR_OVERFLOW            (SYSTEM_MAKE_COMPONENT_STATUS(DHCP_COMP_ID, DHCP_API_ID, SEVERITY_SEVERE, 5))   /*!< @brief  Not enough space in the given allocated array. */
#define DHCP_STATUS_ERR_RENEWAL_REFUSED     (SYSTEM_MAKE_COMPONENT_STATUS(DHCP_COMP_ID, DHCP_API_ID, SEVERITY_WARNING, 1))  /*!< @brief  The DHCP server has refused to renew a network address (i.e. a DHCPNAK has been received)*/
#define DHCP_STATUS_ERR_UNKNOWN_OPTION      (SYSTEM_MAKE_COMPONENT_STATUS(DHCP_COMP_ID, DHCP_API_ID, SEVERITY_WARNING, 2))  /*!< @brief  The value of the requested option is unknown (it was not given by the DHCP server) */
#define DHCP_STATUS_ERR_NOT_INITIALIZED     (SYSTEM_MAKE_COMPONENT_STATUS(DHCP_COMP_ID, DHCP_API_ID, SEVERITY_FATAL, 1))   /*!< @brief  The DHCP client is not yet initialized */

    /* Lengths */
#define DHCP_IFHWADDRLEN        (6U)    /*!< @brief Ethernet address length (or size in byte). */

#define DHCP_DOMAIN_NAME_MAX    (255U)  /*!< @brief Max length of domain name. */


    /* DHCP state mode defines */
#define DHCP_MODE_STATEFUL 0  /*!< @brief Statefull DHCP Mode. */

#define DHCP_MODE_STATELESS 1  /*!< @brief Stateless DHCP Mode. */

    /***************************************************************************************************/

    /***************************************************************************************************/



    /**  @brief List of useful DHCP options
     */
    typedef enum
    {
        DHCPOPT_UNDEF = 0,                                  /*!< @brief Enum undefined value */

        DHCPOPT_SUBNET_MASK = 1,                    /*!< @brief The client's subnet mask as per RFC950
                                                      (This option is mandatory in DVB-IPI V1) */
        DHCPOPT_ROUTER = 3,                         /*!< @brief List of IP addresses for routers on the client's subnet
                                                      (This option is mandatory in DVB-IPI V1) */
        DHCPOPT_TIME_SERVER = 4,                    /*!< @brief List of RFC 868 [6] time servers available to the client
                                                      (This option is mandatory in DVB-IPI V1) */
        DHCPOPT_DOMAIN_NAME_SERVER = 6,             /*!< @brief List of Domain Name System (STD 13, RFC 1035 [8])
                                                      name servers available to the client (This option is mandatory in DVB-IPI V1) */
        DHCPOPT_HOST_NAME = 12,                     /*!< @brief The host name that client should use. */
        DHCPOPT_DOMAIN_NAME = 15,                   /*!< @brief The domain name that client should use when resolving
                                                      hostnames via the Domain Name System (This option is mandatory in DVB-IPI V1) */
        DHCPOPT_DEFAULT_IP_TTL = 23,                /*!< @brief Default time-to-live that the client should use on outgoing datagrams
                                                      (This option is mandatory in DVB-IPI V1)*/
        DHCPOPT_INTERFACE_MTU = 26,                 /*!< @brief  Maximum tranport unit of the interface */
        DHCPOPT_BROADCAST_ADDRESS = 28,             /*!< @brief  Broadcast address */
        DHCPOPT_VENDOR_ENCAPSULATED_OPTIONS = 43,   /*!< @brief Vendor specific option for encapsulating other options related
                                                      and define to a vendor (server/client) */
        DHCPOPT_DHCP_REQUESTED_ADDRESS = 50,        /*!< @brief  IP address requested by the client (also used to notify the
                                                      client's user that the IP adress has changed) */
        DHCPOPT_VENDOR_CLASSID = 60,                /*!< @brief Identify the vendor type and configuration of a DHCP client */
        DHCPOPT_DHCP_CLIENT_IDENTIFIER = 61,        /*!< @brief Identify a DHCP client. It could be based on the hardware address. */
        DHCPOPT_LASTVALUE   = 70                    /*!< @brief Enum last value */

    } DHCP_OptionCodes_e;


    /**  @brief List of useful DHCP options v6
     */
    typedef enum
    {
        DHCPOPT6_UNDEF = 0,                             /*!< @brief Enum undefined value */

        DHCPOPT6_CLIENTID = 1,                  /*!< @brief (RFC3315) The Client Identifier option is used to carry a DUID
                                                  identifying a client between a client and a server. */
        DHCPOPT6_SERVERID = 2,                  /*!< @brief (RFC3315) The Server Identifier option is used to carry a DUID
                                                  identifying a server between a client and a server. */
        DHCPOPT6_IAADDR = 5,                    /*!< @brief (RFC3315) The IA Address option is used to specify IPv6 addresses
                                                  associated with an IA_NA or an IA_TA. */
        DHCPOPT6_PREFERENCE = 7,                /*!< @brief (RFC3315) The Preference option is sent by a server to a client
                                                  to affect the selection of a server by the client. */
        DHCPOPT6_STATUS_CODE = 13,              /*!< @brief (RFC3315) This option returns a status indication related to
                                                  the DHCP message or option in which it appears. */
        DHCPOPT6_RAPID_COMMIT = 14,             /*!< @brief (RFC3315) The Rapid Commit option is used to signal the use
                                                  of the two message exchange for address assignment. */
        DHCPOPT6_NAME_SERVERS = 23,             /*!< @brief (RFC3646) The DNS Recursive Name Server option provides a list
                                                  of one or more IPv6 addresses of DNS recursive name servers to which
                                                  a client's DNS resolver MAY send DNS queries.  The DNS servers are listed
                                                  in the order of preference for use by the client resolver. */
        DHCPOPT6_DOMAIN_SEARCH = 24,            /*!< @brief (RFC3646) The Domain Search List option specifies
                                                  the domain search list the client is to use when resolving hostnames with DNS. */
        DHCPOPT6_SNTP_SERVERS = 31,             /*!< @brief (RFC4075) The option defined in this document can only be used to
                                                  configure information about SNTP servers that can be reached using IPv6. */
        DHCPOPT6_INFORMATION_REFRESH_TIME = 32, /*!< @brief (RFC4242) The information refresh time option specifies an upper bound
                                                  for how long a client should wait before refreshing information retrieved from DHCPv6. */

        DHCPOPT6_LASTVALUE   = 35          /*!< @brief Enum last value */
    } DHCP6_OptionCodes_e;



    /**  @brief Identify the type of asynchronous notification event.
     */
    typedef enum
    {
        DHCP_EVENT_UNDEF = 0,   /*!< @brief DHCP event type undefined */
        DHCP_EVENT_BOUND,       /*!< @brief The DHCP client has received DHCPACK from the DHCP server
                                      and has successfully configured the IP address of the network interface.
                                      This event is not sent after successful lease renewing. */
        DHCP_EVENT_ERROR,       /*!< @brief A DHCP error condition has occured on the associated network interface.*/
        DHCP_EVENT_LASTVALUE,   /*!< @brief DHCP event type lastvalue.*/
    } DHCP_EventType_e;


    /**  @brief Set of option values retrieved from the DHCPv4 server.
     */
    typedef struct
    {
        struct in_addr      IPAddress;                  /*!< @brief IP address */
        struct in_addr      netmask;                    /*!< @brief IP address */
        struct in_addr      broadcast;                  /*!< @brief IP address */
        char                domainName[DHCP_DOMAIN_NAME_MAX];   /*!< @brief domain name */
        char                hostName[HOST_NAME_MAX];    /*!< @brief host name */
        struct in_addr    * routers;                    /*!< @brief array of routers */
        uint32_t            nbRouters;                  /*!< @brief number of routers */
        struct in_addr    * dnsServers;                 /*!< @brief array of DNS server address */
        uint32_t            nbDns;                      /*!< @brief number of DNS server addresses */
        struct in_addr    * NTPServers;                 /*!< @brief array of NTP server address */
        uint32_t            nbNtp;                      /*!< @brief number of NTP server addresses */
        uint8_t           * changedParam;               /*!< @brief The parameters(IP address, DNS addresses, etc) that have changed. DHCP option codes are used */
        uint8_t             changedParamNb;             /*!< @brief The number of parameters that have changed */
    } DHCP_Leasev4_t;


    /**  @brief Set of option values retrieved from the DHCPv6 server.
     */
    typedef struct
    {
        struct in6_addr     IPAddress;                  /*!< @brief IP address */
        char                domainName[DHCP_DOMAIN_NAME_MAX];   /*!< @brief domain name */
        char                hostName[HOST_NAME_MAX];    /*!< @brief host name */
        struct in6_addr   * routers;                    /*!< @brief array of routers */
        uint32_t            nbRouters;                  /*!< @brief number of routers */
        struct in6_addr   * dnsServers;                 /*!< @brief array of DNS server address */
        uint32_t            nbDns;                      /*!< @brief number of DNS server addresses */
        struct in6_addr   * NTPServers;                 /*!< @brief array of NTP server address */
        uint32_t            nbNtp;                      /*!< @brief number of NTP server addresses */
        uint8_t           * changedParam;               /*!< @brief The parameters(IP address, DNS addresses, etc) that have changed. DHCP option codes are used */
        uint8_t             changedParamNb;             /*!< @brief The number of parameters that have changed */
    } DHCP_Leasev6_t;


    /**  @brief Asynchronous notification event from the DHCP client.
     */
    typedef struct
    {
        char               interfaceName[IF_NAMESIZE];  /*!< @brief The name of the interface for which the event occured */
        sa_family_t        family;                      /*!< @brief The family AF_INET for DHCPv4, AF_INET6 for DHCPv6. */
        DHCP_EventType_e   eventType;                   /*!< @brief The type of asynchronous event. */
        union {
                SYSTEM_STATUS      errorStatus;         /*!< @brief If the eventType is equal to DHCP_EVENT_ERROR, the error status when a DHCP error condition has occured */
                DHCP_Leasev4_t     leasev4;             /*!< @brief If the eventType is equal to DHCP_EVENT_BOUND and the family is equal to AF_INET, the lease of the DHCPv4. */
                DHCP_Leasev6_t     leasev6;             /*!< @brief If the eventType is equal to DHCP_EVENT_BOUND and the family is equal to AF_INET6, the lease of the DHCPv6. */
        } data;
    } DHCP_Event_t;


    /**
     *  @brief Callback function used by the DHCP client to notify an asynchronous event.
     *
     *  @param[in] anEvent     Asynchronous notification message to the DHCP API client. This pointer is valid for the duration of the callback.
     *  @param[in] userContext Context of the client which was given to DHCP_StartNegociation() or DHCP_Release().
     *
     *  @see       DHCP_StartNegociation()
     *
     *  Callback function used by the DHCP client to notify an asynchronous event such as
     *  a successful completion of the DHCP binding or a DHCP error condition.
     *  NO API CALL SHOULD BE MADE WITHIN THIS CALLBACK IN ORDER NOT TO FALL IN A
     *  DEADLOCK. A SEMAPHORE SHOULD BE USED TO SYNCHRONIZE CALLS.
     *
     *
     *  Only a subset of all DHCP_OptionCodes_e or DHCP6_OptionCodes_e may be notified.
     *  Please see below :
     *
     *  For v4 options:
     *  DHCPOPT_SUBNET_MASK
     *  DHCPOPT_ROUTER
     *  DHCPOPT_TIME_SERVER
     *  DHCPOPT_DOMAIN_NAME_SERVER
     *  DHCPOPT_HOST_NAME
     *  DHCPOPT_DOMAIN_NAME
     *  DHCPOPT_BROADCAST_ADDRESS
     *  DHCPOPT_DHCP_REQUESTED_ADDRESS
     *
     *  For v6 options:
     *  DHCPOPT6_IAADDR
     *  DHCPOPT6_NAME_SERVERS
     *  DHCPOPT6_DOMAIN_SEARCH
     *  DHCPOPT6_SNTP_SERVERS
     */
    typedef void (* DHCP_NotifyCb) (DHCP_Event_t * anEvent,
                                    void * userContext);


    /**  @brief A DHCP option whose value is proposed by the client to the server.
     *   Mixing DHCPv4 and DHCPv6 options is not allowed.
     */
    typedef struct
    {
        uint8_t    optionCode;         /*!< @brief The code of the requested DHCP option. */
        uint8_t    optionValueLength;  /*!< @brief The length of the value of the option value in bytes. */
        uint8_t  * optionValue;        /*!< @brief A pointer to a buffer which contains the value of the option.*/

    } DHCP_ClientOptions_t;

    /**  @brief Interface configuration structure.
     */
    typedef struct
    {
        /* General */
        char    interfaceName[IF_NAMESIZE];    /*!< @brief name of the interface, e.g. "eth0" */

        /* HW */
        uint8_t hardwareAddress[DHCP_IFHWADDRLEN];    /*!< @brief For ethernet family, only 6 bytes should be used. */

    } DHCP_InterfaceConfig_t;
    /**/

    /***************************************************************************************************/


    /**  @brief Initialize the interface.
     *  @retval #DHCP_STATUS_OK             Success.
     *  @retval #DHCP_STATUS_ERR_INTERNAL   Internal structures or external interfaces could not be initialized.
     *  @retval #DHCP_STATUS_ERR_NO_MEMORY  Out of memory.
     */
    SYSTEM_STATUS DHCP_Init(void);


    /**  @brief Terminate the interface.
     *  @retval #DHCP_STATUS_OK            Success.
     *  @retval #DHCP_STATUS_ERR_INTERNAL  Error while freeing internal structures or terminating external interfaces.
     */
    SYSTEM_STATUS DHCP_Term(void);

   /**  @brief Set a filter for mandatory option normally sent in the dhcp_offer message of the dhcp server and requested by our client. If the option doesn't exist
     *   or contain not the defined value in the dhcp_offer message, this message will be discard and so the lease.
     *
     *   @param[in] interfaceName   Name of the network interface for which a DHCP request will be issued. It cannot be NULL,
     *                              otherwise a #DHCP_STATUS_ERR_INVALID_PARAMETER will be returned.
     *
     *   @param[in] optionCode      Type of the requested option use to filter and accept or discard the offer (advertisement) message.
     *
     *   @param[in] filterValue     Byte array or string for describing the option value to use for filtering dhcp_offer message.
     *
     *   @param[in] length          Length of the byte array passed to define the value of the filter
     *
     *   @param[in] family          AF_INET for DHCPv4, AF_INET6 for DHCPv6.
     *
     *
     *   @retval #DHCP_STATUS_OK                        The filter has been successfully configured
     *   @retval #DHCP_STATUS_ERR_INVALID_PARAMETER     Interface has not been initialized with DHCP_Init(), options are incorrect.
     *   @retval #DHCP_STATUS_ERR_INTERNAL              Internal error.
     *   @retval #DHCP_STATUS_ERR_NOT_INITIALIZED       DHCP_Init() was not called.
     *
     *   @note The DHCP_StartNegociation() shall be called after. The filter will be taken accound during the next negotiation.
     *   @note For IPv4 only for now.
     *
     */

    SYSTEM_STATUS DHCP_SetOptionFilter( const char      interfaceName[IF_NAMESIZE],
                                        uint8_t         optionCode,
                                        const uint8_t * filterValue,
                                        uint8_t         length,
                                        sa_family_t     family);


    /**  @brief Unset the filter for mandatory option normally sent in the dhcp_offer (dhcp_advertisement) message of the dhcp server and requested by our client.
     *
     *   @param[in] interfaceName   Name of the network interface for which a DHCP request will be issued. It cannot be NULL,
     *                              otherwise a #DHCP_STATUS_ERR_INVALID_PARAMETER will be returned.
     *
     *   @param[in]   family        AF_INET for DHCPv4, AF_INET6 for DHCPv6.
     *
     *   @retval #DHCP_STATUS_OK                        The filter has been successfully configured.
     *   @retval #DHCP_STATUS_ERR_INVALID_PARAMETER     Interface has not been initialized with DHCP_Init(), or interface is not specified while the
     *                                                  STB has more than one, or interface name is not correct, or options are incorrect.
     *   @retval #DHCP_STATUS_ERR_INTERNAL              Internal error
     *   @retval #DHCP_STATUS_ERR_NOT_INITIALIZED       DHCP_Init() was not called.
     *
     *   @see    DHCP_Set_Option_Filter()
     *   @note For IPv4 only for now.
     *
     */

    SYSTEM_STATUS DHCP_UnSetOptionFilter(   const char    interfaceName[IF_NAMESIZE],
                                            sa_family_t   family);


    /**  @brief Start a DHCP configuration handshake.
     *
     *  @param[in] ifConfig              The interface configuration structure to be passed by API client.
     *                                    DHCP WILL NOT apply any configuration and will just use these parameters.
     *
     *  @param[in] nbRequestedParameters  Number of DHCP options requested.
     *
     *  @param[in] parameterRequestList   The values of the DHCP options requested to the DHCP server. If invalid option code values (e.g. DHCP Message
     *                                    type) are given, #DHCP_STATUS_ERR_INVALID_PARAMETER will be returned. (These values will be used to build a
     *                                    "parameter request list" option in the DHCP messages send by the client).
     *
     *  @param[in] nbRequiredParameters   Number of DHCP options required.
     *
     *  @param[in] parameterRequiredList  The values of the DHCP options required to the DHCP offer server. If invalid option code values are given,
     *                                    #DHCP_STATUS_ERR_INVALID_PARAMETER will be returned. If the dhcp offer message of the server doesn't contain thos options,
     *                                    the message and so the dhcp lease will be discarded.
     *
     *  @param[in] dhcpNotifyCb           Notification callback used by the DHCP client to report asynchronous events.
     *
     *  @param[in] userContext            Context given as parameter to the callback function.
     *
     *  @param[in] nbClientOptions        Number of DHCP options represented by a structure DHCP_ClientOptions_t in the array @p clientOptions 
     *                                      In most common cases, this value will be set to 0.
     *  @param[in] clientOptions          Array of structure DHCP_ClientOptions_t which contains a list of DHCP options proposed by the client.
     *                                      It might be used to set options like Requested IP address, IP address lease time, vendor class identifier; etc.
     *                                      If invalid option code values (e.g. DHCP Message type) are given, #DHCP_STATUS_ERR_INVALID_PARAMETER will be returned.
     *                                      In most common cases, this value will be set to NULL.
     *
     *  @param[in] stateMode              If set to DHCP_MODE_STATELESS, run in stateless mode: request only network info, no IP address. supported only for DHCPv6.
     *                                      In most common cases, this value will be set to DHCP_MODE_STATEFUL.
     *
     *  @param[in] family                 AF_INET for DHCPv4, AF_INET6 for DHCPv6.
     *
     *  @retval #DHCP_STATUS_OK           The request has been successfully sent, the user should wait for dhcpNotifyCb
     *                                    to return to check if the interface has indeed been configured.
     *  @retval #DHCP_STATUS_ERR_INVALID_PARAMETER  Interface has not been initialized with DHCP_Init(), or callback is NULL, or interface is not
     *                                              specified while the STB has more than one, or interface name is not correct, or options are incorrect.
     *  @retval #DHCP_STATUS_ERR_INTERNAL           An internal error occured.
     *  @retval #DHCP_STATUS_ERR_NOT_INITIALIZED    DHCP_Init() was not called.
     *
     *  @see       DHCP_Release(), DHCP_Get_Options()
     *
     *  @caution DHCP does not support the fact that an IPv6 negotiation is started on 2 interfaces with 2 different stateless modes. For instance, it is forbidden to start a DHCPv6 negotation on eth0 in stateless mode (@p stateless = true) whereas a DHCPv6 negotiation is already started on eth1 in statefull mode (@p stateless = false).
     *
     *  This function starts a DHCP configuration handshake on a given network interface. It is asynchronous.
     *  The DHCP client uses the dhcpNotifyCb callback to report the success of the DHCP handshake
     *  (i.e. the reception of a DHCPACK message from the server) and to report the error conditions
     *  that may occur. The DHCP client stays active for the given network interface until
     *  DHCP_Release() is called. In particular, the DHCP client will automatically issue renewing
     *  requests to extend the lease of the network address. In case of error, the DHCP client will
     *  automatically try again after a retry timeout.
     *
     */
    SYSTEM_STATUS DHCP_StartNegociation(const DHCP_InterfaceConfig_t    * ifConfig,
                                        uint32_t                          nbRequestedParameters,
                                        const uint8_t                   * parameterRequestList,
                                        uint32_t                          nbRequiredParameters,
                                        const uint8_t                   * parameterRequiredList,
                                        DHCP_NotifyCb                     dhcpNotifyCb,
                                        void                            * userContext,
                                        uint32_t                          nbClientOptions,
                                        const DHCP_ClientOptions_t      * clientOptions,
                                        int                               stateMode,
                                        sa_family_t                       family);


    /**  @brief Remove a previously obtained network configuration.
     *
     *  @param[in] ifConfig       The interface configuration structure to be passed by API client.
     *                             DHCP WILL NOT apply any configuration and will just use these parameters.
     *
     *  @param[in] family          AF_INET for DHCPv4, AF_INET6 for DHCPv6.
     *
     *  @retval    #DHCP_STATUS_OK                     Successful.
     *  @retval    #DHCP_STATUS_ERR_INTERNAL           An internal error occured.
     *  @retval    #DHCP_STATUS_ERR_INVALID_PARAMETER  The interface is not found, or the interface is not specified while there is more than one.
     *  @retval #DHCP_STATUS_ERR_NOT_INITIALIZED       DHCP_Init() was not called.
     *
     *  @see       DHCP_StartNegociation()
     *
     *  This method is used to remove a network configuration that has been previously obtained by calling DHCP_StartNegociation().
     *  It notifies the DHCP server that the client doesn't need any more the assigned network address. (This is typically used before shutting down the interface).
     *  If a configuration is established on the interface, the DHCP client will send a DHCPRELEASE message to the server for that purpose. If a configuration was
     *  in progress for that interface, it is cancelled.
     *
     *  @note This function is BLOCKING, till the release packet has not been sent to the server.
     */
    SYSTEM_STATUS DHCP_Release( const DHCP_InterfaceConfig_t * ifConfig,
                                sa_family_t                    family);


   /**  @brief Retrieve the value of a DHCP option that has been sent by the DHCP server.
    *
    *  @param[in]  interfaceName    Name of the network interface associated with the request.
    *                               It cannot be NULL,
    *                               otherwise a #DHCP_STATUS_ERR_INVALID_PARAMETER will be returned.
    *
    *  @param[in]  optionCode       The code of the requested DHCP option.
    *
    *  @param[in]  optionValueIndex Index of the option requested. It is needed for multiple options with the
    *                               same code. It must be set to 0 to retrieve the first instance of the option.
    *
    *  @param[in]  optionValue      Pointer to a memory area where the function will copy the value of
    *                               the DHCP option @p optionCode requested by the caller.
    *                               The entire option is copied including the length. The first byte
    *                               contains the length. Actual option value starts from the
    *                               second byte.
    *                               The array must be allocated and filled properly with valid pointers by API client.
    *
    *  @param[in]  optionValueMaxSize The size of the @p optionValue area in byte.
    *
    *  @param[in]  family           AF_INET for DHCPv4, AF_INET6 for DHCPv6.
    *
    *  @retval  #DHCP_STATUS_OK                     Successful.
    *  @retval  #DHCP_STATUS_ERR_INVALID_PARAMETER  The optionCode requested doesn't make sense (i.e. internal DHCP options such as
    *                                               DHCP message type for instance), or the interface is not found, or the interface is
    *                                               not specified while there is more than one, or the interface has not been initialized.
    *  @retval  #DHCP_STATUS_ERR_UNKNOWN_OPTION     For index = 0, the value of the option has not been sent by the DHCP server.
    *                                               For index > 0, there is no option with the specified index.
    *  @retval  #DHCP_STATUS_ERR_INTERNAL           The option cannot be formatted in human readable string.
    *  @retval  #DHCP_STATUS_ERR_NOT_INITIALIZED    DHCP_Init() was not called.
    *  @retval  #DHCP_STATUS_ERR_OVERFLOW           The @p optionValueMaxSize is too small to contain the length and the value.
    *
    *  @pre  DHCP client must be in the DHCP bound state, i.e. DHCP_StartNegociation() has been called and callback has returned "bound" event.
    *
    *  Only a subset of all DHCP_OptionCodes_e or DHCP6_OptionCodes_e can be retrieved using DHCP_Get_Options().
    *  Please see below :
    *
    *  For v4 options:
    *  DHCPOPT_SUBNET_MASK
    *  DHCPOPT_ROUTER
    *  DHCPOPT_TIME_SERVER
    *  DHCPOPT_DOMAIN_NAME_SERVER
    *  DHCPOPT_HOST_NAME
    *  DHCPOPT_DOMAIN_NAME
    *  DHCPOPT_BROADCAST_ADDRESS
    *  DHCPOPT_DHCP_REQUESTED_ADDRESS
    *
    *  For v6 options:
    *  DHCPOPT6_IAADDR
    *  DHCPOPT6_NAME_SERVERS
    *  DHCPOPT6_DOMAIN_SEARCH
    *  DHCPOPT6_SNTP_SERVERS
    */
    SYSTEM_STATUS DHCP_GetOptionValue(  const char  interfaceName[IF_NAMESIZE],
                                        uint8_t     optionCode,
                                        uint8_t     optionValueIndex,
                                        uint8_t   * optionValue,
                                        uint8_t     optionValueMaxSize,
                                        sa_family_t family);


   /**  @brief Retrieve the values of a DHCP option that has been sent by the DHCP server.
    *
    *  @param[in]  interfaceName        Name of the network interface associated with the request.
    *                                   It cannot be NULL,
    *                                   otherwise a #DHCP_STATUS_ERR_INVALID_PARAMETER will be returned.
    *
    *  @param[in]  optionCode            The code of the requested DHCP option.
    *
    *  @param[in]  optionContentArray   Pointer to an array allocated by API client where the function will copy the values of
    *                                   the DHCP option @p optionCode requested by the caller.
    *                                   The entire option is copied including the length. The first byte
    *                                   contains the length. Actual option value starts from the
    *                                   second byte. It will be repeared for the next option value.
    *                                   So, the optionContentArray is a sequence of Length Value.
    *
    *  @param[in]  nbAvailableBytes     Number of bytes allocated in the array @p optionContentArray.
    *
    *  @param[out] nbRequestedBytes     Pointer to the number of bytes requested by the implementation (DHCP component) to return all DHCP option values.
    *                                   It can be bigger than @p nbAvailableBytes. In that case, the function will return #DHCP_STATUS_ERR_OVERFLOW.
    *                                   Else, it will be equal to the number of filled bytes in the array @p optionContentArray.
    *
    *  @param[in]  family               AF_INET for DHCPv4, AF_INET6 for DHCPv6.
    *
    *
    *  @retval  #DHCP_STATUS_OK                     Successful.
    *  @retval  #DHCP_STATUS_ERR_INVALID_PARAMETER  The optionCode requested doesn't make sense (i.e. internal DHCP options such as
    *                                                  DHCP message type for instance), or the DHCP request handle is not valid.
    *  @retval  #DHCP_STATUS_ERR_UNKNOWN_OPTION     The value of the option has not been sent by the DHCP server.
    *  @retval  #DHCP_STATUS_ERR_INTERNAL           The option cannot be formatted in human readable string.
    *  @retval  #DHCP_STATUS_ERR_OVERFLOW           The @p nbRequestedBytes (number of bytes which the implementation (DHCP component) needs to return all option values) is bigger
    *                                               than the @p nbAvailableBytes (number of allocated bytes in the array @p optionContentArray).
    *                                               The implementation has filled as far as it can some length and whole value in the array. Not partial value is written.
    *                                               Some values has not been filled due to the missing space available.
    *  @retval  #DHCP_STATUS_ERR_NOT_INITIALIZED    The function DHCP_Init() was not called.
    *
    *  @pre  DHCP client must be in the DHCP bound state, i.e. DHCP_StartNegociation() has been called and callback has returned "bound" event.
    *
    *  Only a subset of all DHCP_OptionCodes_e or DHCP6_OptionCodes_e can be retrieved using DHCP_GetOptionAllValues().
    *  Please see below :
    *
    *  For v4 options:
    *  DHCPOPT_SUBNET_MASK
    *  DHCPOPT_ROUTER
    *  DHCPOPT_TIME_SERVER
    *  DHCPOPT_DOMAIN_NAME_SERVER
    *  DHCPOPT_HOST_NAME
    *  DHCPOPT_DOMAIN_NAME
    *  DHCPOPT_BROADCAST_ADDRESS
    *  DHCPOPT_DHCP_REQUESTED_ADDRESS
    *
    *  For v6 options:
    *  DHCPOPT6_IAADDR
    *  DHCPOPT6_NAME_SERVERS
    *  DHCPOPT6_DOMAIN_SEARCH
    *  DHCPOPT6_SNTP_SERVERS
    */
   SYSTEM_STATUS DHCP_GetAllOptionValues(   const char              interfaceName[IF_NAMESIZE],
                                            uint8_t                 optionCode,
                                            uint8_t               * optionContentArray,
                                            uint32_t                nbAvailableBytes,
                                            uint32_t              * nbRequestedBytes,
                                            sa_family_t             family);



   /*  Returns a string matching the status passed in parameter if within DHCP status scope.
    *  @param[in] status   Status code from which status string is extracted.
    *
    *  @return String corresponding to the status code passed in parameter.
    */

    char * DHCP_StatusToText(SYSTEM_STATUS status);

    /** @}
     * End of group belonging (DHCP_API)
     */

#ifdef __cplusplus
    }
#endif

#endif /* DHCP_API_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */
