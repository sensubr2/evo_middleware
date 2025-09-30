#ifndef NCM_ROUTE_H
#define NCM_ROUTE_H

#ifdef __cplusplus
extern "C" {
#endif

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

#include <systemutil_handle.h>             /* SYSTEMUTIL_HDL_Handle_t */
#include <systemtime.h>             /* SYSTEMTIME_TIMEDATE */
#include <ncm_types.h>                     /* NCM_IF_Name_t, ...        */

/*!
 * @addtogroup  NCM_ROUTES
 * @{
 */

/*!
 * @brief Create a route handler to add it to the route table later.
 *
 * @param[in] 	sessionHandle     	Session Handle.
 * @param[out] 	routeHandle			Pointer to the route's handler created.
 *
 * @retval #NCM_STATUS_OK                    The @p rtRouteHandle routeHandle has been created with success.
 * @retval #NCM_STATUS_FAILURE               The creatin of the @p rtRouteHandle route has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 */
SYSTEM_STATUS NCM_ROUTES_CreateRouteHandle(
		NCM_SESSION_Handle_t      sessionHandle,
		NCM_RouteHandle_t		* routeHandle);

/*!
 * @brief Get all the route handlers existing in the route table. Also a filter is
 * available to retrieve only some routes in regards of a criterion.
 *
 * @param[in] 	sessionHandle     		Session Handle.
 * @param[out] 	routeHandles			Pointer to the route's handler retrieved.
 * @param[in]	numHandles           	Number of space available in the handle table allocate by the client.
 * @param[out]	numHandlesReturned      Number of route existing.
 * @param[in]	filter           		Filter used to retrieve only some routes in regards of a criterion.
 *
 *
 * @retval #NCM_STATUS_OK                    The @p routeHandles routeHandles has been retrieved with success.
 * @retval #NCM_STATUS_FAILURE               Retrieving the @p routeHandles route has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_ROUTES_CreateRouteHandle(), NCM_ROUTES_AddRouteByHandle(), NCM_ROUTES_DelRouteByHandle(), NCM_ROUTES_SetSourceAddressByHandle()
 */
SYSTEM_STATUS NCM_ROUTES_GetRouteHandles(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_RouteHandle_t     * routeHandles,
        uint32_t                numHandles,
        uint32_t              * numHandlesReturned,
        uint32_t                filter);



SYSTEM_STATUS NCM_ROUTES_GetDefaultRouteHandles(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_RouteHandle_t     * defaultRouteHandle,
        NCM_RouteHandle_t     * defaultRouteV6Handle);



/*!
 * @brief Set the source address for the route corresponding to the handle.
 *
 * @param[in] sessionHandle     Session Handle.
 * @param[in] routeHandle       Handler of the route to modify.
 * @param[in] routeSourceHandle Handle of the address which will be taken as the source one if the route is matched.
 *
 * @retval #NCM_STATUS_OK                    The @p rtRouteHandle route has been modified with success.
 * @retval #NCM_STATUS_FAILURE               The modification of the @p rtRouteHandle route has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_ALREADY_DEFINED       The DHCP client or PPPD already manages the default route (default gateway).
 * @retval #NCM_STATUS_CONFIG_BUSY           The configuration in which the route is adding is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 *
 *
 * @see NCM_ROUTES_CreateRouteHandle(), NCM_ROUTES_GetRouteHandles(), NCM_ROUTES_AddRouteByHandle(),
 * NCM_ROUTES_DelRouteByHandle()
 */
SYSTEM_STATUS NCM_ROUTES_SetSourceAddress(
        NCM_SESSION_Handle_t            sessionHandle,
        NCM_RouteHandle_t               routeHandle,
        const struct sockaddr_storage * routeSource);

/*!
 * @brief Add a route to the routing table by its handle.
 *
 * @param[in] sessionHandle     Session Handle.
 * @param[in] routeHandle       Handler of the route to set.
 * @param[in] route             Pointer to the structure containing the route used for creation.
 *
 * @retval #NCM_STATUS_OK                    The @p rtRouteHandle route has been adding with success.
 * @retval #NCM_STATUS_FAILURE               The adding of the @p rtRouteHandle route has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_EXIST                 The @p rtRouteHandle route already exists.
 * @retval #NCM_STATUS_ALREADY_DEFINED       The DHCP client or PPPD already manages the default route (default gateway).
 * @retval #NCM_STATUS_CONFIG_BUSY           The configuration in which the route is adding is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_ROUTES_CreateRouteHandle(), NCM_ROUTES_GetRouteHandles(), NCM_ROUTES_DelRouteByHandle()
 */
SYSTEM_STATUS NCM_ROUTES_SetRoute(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_RouteHandle_t       routeHandle,
        const NCM_Route_t     * route);


/*!
 * @brief Get a route value by its handle.
 *
 * @param[in] sessionHandle     Session Handle.
 * @param[in] routeHandle       Handler of the route to set.
 * @param[out] route            Pointer to the structure where the route will be returned.
 *
 * @retval #NCM_STATUS_OK                    The @p rtRouteHandle route has been adding with success.
 * @retval #NCM_STATUS_FAILURE               Retrieving the @p route value has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_ROUTES_CreateRouteHandle(), NCM_ROUTES_GetRouteHandles(), NCM_ROUTES_DelRouteByHandle()
 */
SYSTEM_STATUS NCM_ROUTES_GetRoute(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_RouteHandle_t       routeHandle,
        NCM_Route_t           * route);


/*!
 * @brief Delete a route to the routing table by its handle.
 *
 * @param[in] sessionHandle     Session Handle.
 * @param[in] rtRoute           Handler of the route to delete.
 *
 * @retval #NCM_STATUS_OK                    The @p rtRouteHandle route has been deleting with success.
 * @retval #NCM_STATUS_FAILURE               The deleting of the @p rtRouteHandle route has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_EXIST              The @p rtRouteHandle route doens't exist.
 * @retval #NCM_STATUS_CONFIG_BUSY           The configuration in which the route is deleting is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_ROUTES_AddRouteByHandle(), NCM_ROUTES_GetRouteHandles()
 */
SYSTEM_STATUS NCM_ROUTES_DelRouteByHandle(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_RouteHandle_t       routeHandle);


/*! @} */ /* NCM_ROUTES */

#ifdef __cplusplus
}
#endif

#endif /* NCM_ROUTE_H */
