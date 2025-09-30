/*
 * Copyright (c) NDS Limited 2010-2012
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
 */

#ifndef _WANIP_H_
#define _WANIP_H_


#include <errno.h>  /* for Exxx error codes */
#include <ipvx.h>   /* for ipvx_addr_t */


#ifdef __cplusplus
extern "C" {
#endif

/**
 * @addtogroup WANIP
 * @{
 */


/** @brief Information about an established PM rule */
typedef struct {
    in_port_t public_port;      /**< @brief External port determined by WANIP */
    ipvx_addr_t public_addr;    /**< @brief External IP address determined by WANIP */
} WANIP_InboundSession_t;

/** @brief Callback prototype to be informed about changes on a WANIP session */
typedef int (WANIP_EventCb_t)(WANIP_InboundSession_t *session, void *ctx);

/** @brief Event listener information */
typedef struct {
    WANIP_EventCb_t *cb;  /**< @brief Event callback function, must not be NULL */
    void *ctx;            /**< @brief Free pointer to local context, may be NULL */
} WANIP_Listener_t;

/** @brief Transport layer protocols supported by the WANIP */
typedef enum {
    WANIP_PROTOCOL_TCP,     /**< @brief TCP protocol */
    WANIP_PROTOCOL_UDP,     /**< @brief UDP protocol */
    WANIP_PROTOCOL_SCTP,    /**< @brief SCTP protocol */
} WANIP_Protocol_t;

/** @brief Type of the inbound traffic session creation. */
typedef enum {
    WANIP_INBOUND_SESSION_TYPE_IPV4,  /**< @brief The session will be created only in IPv4 (port mapping). */
    WANIP_INBOUND_SESSION_TYPE_IPV6,  /**< @brief The session will be created only in IPv6 (IPv6 firewall). */
    WANIP_INBOUND_SESSION_TYPE_AUTO   /**< @brief The session will be created in IPv4 or IPv6 according to an internal algorithm. */
} WANIP_InboundSessionType_t;


/** @brief WANIP module initialization function, to be called upon system startup
 *
 * @retval 0    Successfully initialized the WANIP module
 * @retval <0   Error occurred during initialization
 */
int WANIP_Init(void);


/**
 * @brief Create an inbound traffic session which will be added in the gateway as soon as WANIP is
 * able to. The @p listener will be notified as soon as the gateway has notified us about the
 * inbound traffic session creation.
 *
 * If the WAN acces is in IPv4 and the @p family @ref AF_INET6 is not set, the implementation will
 * add a pinhole in the IPv6 firewall in the gateway. So, the public address and port of the
 * traffic session are the local IPv6 global address and the given port in the parameter @p port.
 *
 * If the WAN acces is in IPv6 and the @p family @ref AF_INET is not set, the implementation will
 * add a port mapping in the gateway. So, the public address of the traffic session is the wan IPv4
 * address of the gateway. The public port will be a negotiated (first free in the allowed range)
 * with the gateway. So, the public port could be different from the given @p port parameter.
 *
 * @param[in]  port         Internal port opened in the STB used by the inbound traffic session.
 * @param[in]  protocol     Protocol of the inbound traffic (@see NCM_Protocol_t).
 * @param[in]  type         IP family of the inbound traffic session creation :
 *                           - @c WANIP_INBOUND_SESSION_TYPE_IPV4 to create an IPv4 port mapping
 *                           - @c WANIP_INBOUND_SESSION_TYPE_IPV6 to create an IPv6 firewall pinhole
 *                           - @c WANIP_INBOUND_SESSION_TYPE_AUTO to attempt to create both
 * @param[in]  description  NULL-terminated string which contains the desription of the inbound
 *                          traffic session. It must not be NULL or zero-length. It must be unique
 *                          to each created inbound traffic session. The recommended format is:
 *                              "<STB-ID>::<Client_component_name>::<id>"
 *                          Where:
 *                            - <STB-ID> is the STB identifier.
 *                            - <Client_component_name> is the name of the component requesting a PM.
 *                            - <id> is an id unique within the client component, useful when
 *                              several PM must be created by one component.
 *                          Example: "0123456::Panorama::1"
 * @param[in]  listener     Structure that holds information about the listener to notify about
 *                          changes in this WANIP session
 *
 * @retval 0        The inbound traffic session has been created.
 * @retval -EINVAL  One or more parameters are invalid.
 * @retval -EEXIST  This inbound traffic rule already exists
 * @retval <0       Other error occurred during the creation of the inbound traffic session.
 *
 * @sa WANIP_CloseInboundSession(), WANIP_GetInboundSessionDetails()
 */
int WANIP_OpenInboundSession(in_port_t port, WANIP_Protocol_t protocol,
                               WANIP_InboundSessionType_t type, const char *description,
                               WANIP_Listener_t *listener);


/**
 * @brief Delete an inbound traffic session represented by the handle.
 *
 * @param[in]  port         Internal port opened in the STB used by the inbound traffic session.
 * @param[in]  protocol     Protocol of the inbound traffic (@see NCM_Protocol_t).
 *
 * @retval 0        Successfully deleted this inbound traffic session
 * @retval -EINVAL  Invalid arguments (@p protocol or @p family is not supported)
 * @retval -ENOENT  Couldn't find this inbound traffic session
 * @retval <0       Other error occurred during the deletion of the inbound traffic session.
 *
 * @pre  The inbound traffic session should have been created previously.
 *
 * @sa WANIP_OpenInboundSession(), WANIP_GetInboundSessionDetails()
 */
int WANIP_CloseInboundSession(in_port_t port, WANIP_Protocol_t protocol);


/**
 * @brief Retrieve the details of the inbound traffic session with the given port and protocol.
 *
 * If the WAN acces is in IPv6 and the inbound traffic session creation type was not @ref AF_INET,
 * the implementation added a pinhole in the IPv6 firewall in the gateway. So, the public address
 * and port of the traffic session are the local global IPv6 address and the given port in the
 * parameter @p port.
 *
 * If the WAN acces is in IPv4 and the inbound traffic session creation type was not @ref AF_INET6,
 * the implementation added a port mapping in the gateway. So, the public address of the traffic
 * session is the WAN IPv4 address of the gateway. The public port will be the negotiated (first
 * free in the allowed range) with the gateway. So, the public port could be different from the
 * given @p port parameter.
 *
 * @param[in]  port         Internal port opened in the STB used by the inbound traffic session.
 * @param[in]  protocol     Protocol of the inbound traffic (@see NCM_Protocol_t).
 * @param[out] session      Details about the inbound traffic session (see @ref WANIP_InboundSession_t)
 *
 * @retval 0        The public address and public port of the inbound traffic session has been returned.
 * @retval -EINVAL  One or more parameters are invalid (unsupported @p protocol or NULL @p session).
 * @retval -ENOENT  The inbound traffic session does not exist.
 * @retval <0       An error occurred while retrieving the inbound traffic session parameters.
 *
 * @pre  The inbound traffic session should have been created previously.
 *
 * @sa WANIP_OpenInboundSession(), WANIP_CloseInboundSession()
 */
int WANIP_GetInboundSessionDetails(in_port_t port, WANIP_Protocol_t protocol,
                                      WANIP_InboundSession_t *session);


/** @brief WANIP module termination function, to be called upon system stop */
int WANIP_Term(void);


/** @} */ /* WANIP */

#ifdef __cplusplus
}
#endif

#endif /* _WANIP_H_ */
