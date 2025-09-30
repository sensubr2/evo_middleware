/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef CDS_CONTAINERS_H
#define CDS_CONTAINERS_H

#include <stdint.h>
#include <stdbool.h>

#include "system_common.h"

#include "cds_dispatcher.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_CONTAINERS CDS server container module
 * @ingroup UMS_CDSS_DISPATCHER
 */

/** @addtogroup UMS_CDS_CONTAINERS
 * @{
 */


/** Function to init container module.
 *
 * @param[in] free_priv_fn - callback function to free private data for container.
 *                           Called when module is terminated and all containers
 *                           are destroyed or when container is destroyed via
 *                           UMS_CDSS_CONT_removeContainer().
 * @param[in] get_ext_cont_update_id_fn - callback to get update id for an external
 *                                        container.
 * @param[in] get_ext_conts_upd_id_str_fn - callback to get a CSV list string of
 *                                          container id, update id for external
 *                                          containers.
 * @retval UMS_STATUS_OK - Module initialised.
 * @retval UMS_STATUS_INVALID_PARAMETER - \p free_priv_fn was NULL.
 * @retval UMS_STATUS_FAILED - Module initialisation failed.
 */
SYSTEM_STATUS UMS_CDSS_CONT_Init(cdss_FreePriv free_priv_fn,
                                 cdss_GetExtContUpdateId get_ext_cont_update_id_fn,
                                 cdss_GetExtContsUpdateIdStr get_ext_conts_upd_id_str_fn);

/** Shuts down container module.
 *
 * @retval UMS_STATUS_OK - Module uninitialised.
 * @retval UMS_STATUS_FAILED - Module uninitialisation failed.
 */
SYSTEM_STATUS UMS_CDSS_CONT_Term(void);

/** Function for registering a container instance.
 *
 * This function supports static and dynamic container ID registration, see
 * #UMS_CDSS_DISP_RegContainer documentation for more details.
 *
 * @param[in] cont - structure of item information that is to be registered.
 * @param[in] req_cont_num - requested numerical container ID (without prefix).
 *            May be set to UMS_CDS_INVALID_CONTAINER_ID for dynamic ID allocation.
 * @param[out] alloc_cont_num - allocated numerical container ID (without prefix).
 *
 * @retval UMS_STATUS_OK - new container instance successfully created.
 * @retval UMS_STATUS_FAILED - failed to create container instance.
 */
SYSTEM_STATUS UMS_CDSS_CONT_addContainer(const struct cdss_container *cont,
                                         uint32_t req_cont_num,
                                         uint32_t *alloc_cont_num);

/** Function for removing a container instance.
 *
 * @param[in] container_number - number of container to remove
 *
 * @retval UMS_STATUS_OK - Handlers unregistered.
 * @retval UMS_STATUS_FAILED - Handlers not recognised.
 */
SYSTEM_STATUS UMS_CDSS_CONT_removeContainer(uint32_t container_number);

/** Function for incrementing the Container Update ID.
 *
 * @param[in] container_number - number of container
 * @param[out] container_UID - Optional pointer to receive updated container
 *             update ID (may be NULL).
 *
 * @retval UMS_STATUS_OK - Container found.
 * @retval UMS_STATUS_INVALID_PARAMETER - Container not recognised.
 */
SYSTEM_STATUS UMS_CDSS_CONT_incrementUID(uint32_t container_number,
                                         uint32_t *container_UID);

/** Function for obtaining the Container Update ID.
 *
 * @param[in] container_number - number of container. Set to #UMS_CDS_INVALID_CONTAINER_ID
 *                               if this is an external container.
 * @param[in] ext_cont_id_str - external container id string.
 * @param[out] container_UID - Pointer to receive updated container update ID.
 *
 * @return UPnP error
 */
int32_t UMS_CDSS_CONT_getUID(uint32_t container_number,
                             const UMS_String ext_cont_id_str,
                             uint32_t *container_UID);

/** Function for getting the Container Update IDs state variable.
 *
 * @param[out] container_UIDs - Pointer to buffer containing CSV CDS container ID list.
 *                              Caller must free this buffer with UMS_SV_free().
 *                              If there are no updates this will set set to NULL.
 *
 * @retval UMS_STATUS_OK - Successfully generated UID string.
 * @retval UMS_STATUS_FAILED - Failed to generate UID string.
 */
SYSTEM_STATUS UMS_CDSS_CONT_getUIDString(char **container_UIDs);

/** Gets the data associated with the container supplied in the call to
 *  UMS_CDSS_CONT_addContainer()
 *
 * @param[in] container_number - number of container.
 * @param[out] details - pointer to container details.
 *
 * @retval UMS_STATUS_OK - Got container details.
 * @retval UMS_STATUS_FAILED - Failed to get container details.
 */
SYSTEM_STATUS UMS_CDSS_CONT_getDetails(uint32_t container_number,
                                       const struct cdss_container **details);

/** Obtains the number and list of children of the supplied container ID.
 *
 * @param[in] container_number - Number of container to check.
 * @param[out] child_list - Array of children container ids. Caller must free
 *                          this using UMS_SV_free(). Will be set to NULL if
 *                          there are no children.
 * @param[out] child_list_len - Length of child_list array.
 *
 * @note If only the number of children is required then \p child_list can be
 * set to NULL.
 *
 * @retval UMS_STATUS_OK - Container found.
 * @retval UMS_STATUS_FAILED - Container not recognised or error.
 */
SYSTEM_STATUS UMS_CDSS_CONT_findChildren(uint32_t container_number,
                                         uint32_t **child_list,
                                         uint32_t *child_list_len);

/** Updates the Evented Container Update ID.
 *
 * @param[in] container_number - number of container
 * @param[in] container_uid - updated container update ID.
 *
 */
void UMS_CDSS_CONT_UpdateEventedCUID(uint32_t container_number,
                                     uint32_t container_uid);

/** Checks if \p cont_id_str corresponds to a registered container and if so
 *  returns the corresponding container id.
 *
 * @param[in] cont_id_str - Container ID string.
 *
 * @return Corresponding container id or #UMS_CDS_INVALID_CONTAINER_ID if the
 *         container is not registered.
 */
uint32_t UMS_CDSS_CONT_GetRegisteredId(const UMS_String cont_id_str);

/** @} */

/** @endcond */

#endif /* CDS_CONTAINERS_H */
