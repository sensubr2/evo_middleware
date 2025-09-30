/*
 * Copyright (c) NDS Limited 2011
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

#ifndef CDS_ITEMS_H_
#define CDS_ITEMS_H_

#include <stdint.h>

#include "system_common.h"

#include "cds_dispatcher.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_ITEMS CDS server item module
 * @ingroup UMS_CDSS_DISPATCHER
 */

/** @addtogroup UMS_CDS_ITEMS
 * @{
 */

/** Function to init item module.
 */
void UMS_CDSS_ITEM_Init(void);

/** Function to term module.
 */
void UMS_CDSS_ITEM_Term(void);

/** Function to add item type.
 *
 * @param[in] item - item definition
 * @param[out] type_handle - item type handle
 *
 * @retval UMS_STATUS_OK - Item type added.
 * @retval UMS_STATUS_FAILED - Item type addition failed.
 */
SYSTEM_STATUS UMS_CDSS_ITEM_addItemType(const struct cdss_item *item,
                                        uint32_t *type_handle);

/** Gets item type.
 *
 * @param[in] prefix - item type prefix
 * @param[out] type_handle - item type handle
 *
 * @retval UMS_STATUS_OK - Item found.
 * @retval UMS_STATUS_FAILED - Item not found.
 */
SYSTEM_STATUS UMS_CDSS_ITEM_findItemType(const UMS_String prefix,
                                          uint32_t *type_handle);

/** Gets property group associated with item.
 *
 * @param[in] type_handle - item type handle
 * @param[out] pg_id - id of property group associated with item.
 *
 * @retval UMS_STATUS_OK - Successfully got property group.
 * @retval UMS_STATUS_FAILED - Invalid type handle.
 */
SYSTEM_STATUS UMS_CDSS_ITEM_getPG(uint32_t type_handle,
                                  uint32_t *pg_id);

/** Gets the container id associated with the item.
 *
 *  If this item type can be used by multiple containers then \p cont_id
 *  will be set to UMS_CDS_INVALID_CONTAINER_ID. The CDS Object ID will then
 *  have the format container id : item prefix : locator id.
 *
 *  If this item type can only be used by a single container then \p cont_id
 *  will be set to the container id. The CDS Object ID will then have the format
 *  item prefix : locator id.
 *
 * @param[in] type_handle - item type handle
 * @param[out] cont_id - container id
 *
 * @retval UMS_STATUS_OK - Successfully got container id.
 * @retval UMS_STATUS_FAILED - Invalid type handle.
 */
SYSTEM_STATUS UMS_CDSS_ITEM_getContainerId(uint32_t type_handle,
                                           uint32_t *cont_id);

/** Gets details of a registered item.
 *
 * @param[in] type_handle - item type handle
 * @param[out] item - information about item.
 *
 * @retval UMS_STATUS_OK - Successfully got details.
 * @retval UMS_STATUS_FAILED - Invalid type handle.
 */
SYSTEM_STATUS UMS_CDSS_ITEM_getDetails(uint32_t type_handle,
                                       const struct cdss_item **item);

/** Binds an item type to a specific container.
 *
 * @param[in] type_handle - item type handle.
 * @param[in] container_id - id of container to bind item type to.
 *
 * @retval UMS_STATUS_OK - Successfully bound container.
 * @retval UMS_STATUS_FAILED - Invalid type handle.
 */

SYSTEM_STATUS UMS_CDSS_ITEM_bindToContainer(uint32_t type_handle,
                                            uint32_t container_id);

/** Returns the number of configured item types.
 *
 *  @return Number of configured item types.
 */
uint32_t UMS_CDSS_ITEM_getNumItemTypes(void);

/** @} */

/** @endcond */

#endif /* CDS_ITEMS_H_ */
