#ifndef _NCM_PORTMAPPING_H_
#define _NCM_PORTMAPPING_H_
/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010-2011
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


#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @addtogroup  NCM_PORTMAPPING
 * @{
 */


/**************************/
/*        Include         */
/**************************/
#include <ncm.h>
#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */



/***************************************************************************
 *          Defines
 ***************************************************************************/

/*! @brief  Size of a Port Mapping description string including the terminating NULL character. */
#define NCM_PORTMAPPING_DESCR_SIZE                  (256U)

/*! @brief  Port mapping handle illegal value. */
#define NCM_PORTMAPPING_INVALID_HANDLE              ((NCM_PortMapping_Handle_t) (0U))

/*! @brief  Infinite value for Port mapping lease duration. */
#define NCM_PORTMAPPING_LEASE_DURATION_INFINITE     (0U)

/*! @brief  Max value for Port mapping lease duration. */
#define NCM_PORTMAPPING_LEASE_DURATION_MAX          (604800U)


/***************************************************************************
 *          Enums
 ***************************************************************************/



/***************************************************************************
 *          Structures
 ***************************************************************************/


/*!
 * @brief This structure holds port mapping information.
 */
typedef struct
{
    NCM_IF_Name_t           ifName;             /*<! @brief  WAN interface holding the port mapping.
                                                    If set to a zero-length string, the default WAN interface is used.
                                                */
    struct sockaddr_storage externalAddress;    /*<! @brief  WAN address holding the port mapping.
                                                    If set to @ref inaddr_any or @ref in6addr_any, the  default WAN address will be used.
                                                */

    NCM_Time_t              leaseDuration;      /*<! @brief  The time to live, in seconds, of a port-mapping lease.
                                                    A value of @ref NCM_PORTMAPPING_LEASE_DURATION_INFINITE means the
                                                    port mapping is static.
                                                    Otherwise, it should be set between 1 and @ref NCM_PORTMAPPING_LEASE_DURATION_MAX.
                                                */

    struct sockaddr_storage remoteHost;         /*<! @brief  The IP address of the source of inbound packets.
                                                    When remoteHost is set to @ref inaddr_any or @ref in6addr_any, all traffic sent to the
                                                    externalPort on the WAN interface is forwarded to
                                                    the internalClient on the internalPort.
                                                    When remoteHost is specified as one external IP address, the NAT
                                                    will only forward inbound packets from this remoteHost to the
                                                    internalClient, all other packets will be dropped.
                                                    A port mapping rule with a specific remote address has priority over
                                                    the equivalent rule with any remote address.
                                                */

    NCM_Port_t              externalPort;       /*<! @brief  The external port that the network gateway shall listen on for
                                                    connection requests to a corresponding internalPort. Inbound
                                                    packets to this external port on the WAN interface shall be
                                                    forwarded to internalClient on the internalPort.
                                                    If the port is not available, another one is chosen by NCM.
                                                */

    NCM_Port_t              internalPort;       /*<! @brief  The port on internalClient that the gateway forwards
                                                    connection requests to. This value shall not be 0U.
                                                */

    NCM_Protocol_t          protocol;           /*<! @brief  The port mapping protocol. */

    struct sockaddr_storage internalClient;     /*<! @brief  The IP address of the internal client (on the LAN).
                                                     If equal to @ref inaddr_any or @ref in6addr_any, the  default LAN address will be used.
                                                 */

    char                    description[NCM_PORTMAPPING_DESCR_SIZE];
                                                /*<! @brief  User-readable description of this port mapping.
                                                     The description cannot be a zero string. It must be filled, and must be unique to
                                                     each created port mapping. The recommended format is:

                                                         "<STB-ID>::<Client_component_name>::< id>"

                                                     Where:
                                                     - <STB-ID> is the STB identifier.
                                                     - <Client_component_name> is the name of the component requesting a PM.
                                                     - < id> is an id unique within the client component, useful when several PM must be created
                                                     by one component.

                                                     Example: "0123456::Panorama::1"
                                                 */
} NCM_PortMapping_t;



/***************************************************************************
 *          Functions
 ***************************************************************************/



/*!
 * @brief Retrieve the port mapping entry with the given description.
 *
 * @param[in]  sessionHandle Session handle.
 * @param[in]  description   Description of the requested port mapping.
 * @param[out] portMapping   Port mapping with the corresponding description.
 * @param[out] portMapping   Handle for the port mapping.
 *
 * @retval #NCM_STATUS_OK                   The port mapping has been found.
 * @retval #NCM_STATUS_FAILURE              An error occurred during the search of the port mapping.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_EXIST             The port mapping does not exist.
 */
SYSTEM_STATUS NCM_PORTMAPPING_GetEntryByDescr(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const char            * description,
                        NCM_PortMapping_t     * portMapping,
                        NCM_PortMapping_Handle_t * portMappingHandle);


/*!
 * @brief Retrieve the port mapping entry with the given handle.
 *
 * @param[in]  sessionHandle        Session handle.
 * @param[in]  portMappingHandle    Handle of the requested port mapping.
 * @param[out] portMapping          Port mapping with the corresponding handle.
 *
 * @retval #NCM_STATUS_OK                   The port mapping has been found.
 * @retval #NCM_STATUS_FAILURE              An error occurred during the search of the port mapping.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_EXIST             The port mapping does not exist.
 */
SYSTEM_STATUS NCM_PORTMAPPING_GetEntryByHandle(
                        NCM_SESSION_Handle_t     sessionHandle,
                        NCM_PortMapping_Handle_t portMappingHandle,
                        NCM_PortMapping_t      * portMapping);


/*!
 * @brief Add a port mapping entry in the conf.
 *
 * @param[in]  sessionHandle        Session handle.
 * @param[in]  portMapping          Port mapping to add.
 * @param[out] portMappingHandle    Handle created for the new port mapping.
 *
 * @retval #NCM_STATUS_OK                   The port mapping has been found.
 * @retval #NCM_STATUS_FAILURE              An error occurred during the search of the port mapping.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG            The configuration is not opened.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 */
SYSTEM_STATUS NCM_PORTMAPPING_AddEntry(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_PortMapping_t * portMapping,
                        NCM_PortMapping_Handle_t * portMappingHandle);


/*!
 * @brief Delete a port mapping entry from the conf.
 *
 * @param[in]  sessionHandle        Session handle.
 * @param[in]  portMappingHandle    Handle of the port mapping.
 *
 * @retval #NCM_STATUS_OK                   The port mapping has been found.
 * @retval #NCM_STATUS_FAILURE              An error occurred during the search of the port mapping.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG            The configuration is not opened.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 */
SYSTEM_STATUS NCM_PORTMAPPING_DeleteEntryByHandle(
                        NCM_SESSION_Handle_t     sessionHandle,
                        NCM_PortMapping_Handle_t portMappingHandle);

/*! @} */ /* NCM_PORTMAPPING */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_PORTMAPPING_H_ */
