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

#ifndef UMS_GENERIC_ACTIONS_H_
#define UMS_GENERIC_ACTIONS_H_

#include <stdint.h>

#include "ums_common.h"
#include "ums_cds.h"
#include "ums_cds_callbacks.h"
#include "ums_dxml.h"
#include "cds_dispatcher.h"
#include "ums_bit_array.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_GEN_ACTIONS Generic CDS Actions
 * @ingroup UMS_INTERNAL
 *
 * This module contains the generic implementations of CDS actions that are
 * registered for each registered container.
 */

 /** @addtogroup UMS_GEN_ACTIONS
 * @{
 */

/** This is the structure of the priv data in the functions below.
 *  UMS_CDS_RegisterContainer() creates this data structure when registering
 *  the container with the Dispatcher.
 *
 *  container_type contains a property group id which holds the properties
 *  for the container itself (and the container callbacks in the private data).
 *
 */
struct ums_container
{
    uint32_t container_type;
    void *client_priv;
};

/** This is the structure of the private data registered against a property group
 *  by UMS_CDS_RegisterContainerType() and UMS_CDS_RegisterItemType(). If
 *  \p is_item_cb is true then this property group refers to an item else it
 *  refers to a container.
 */
struct ums_type_cbs
{
    bool is_item_cb;
    union
    {
        struct UMS_CDS_ItemCbs item_cbs;
        struct UMS_CDS_ContainerCbs cont_cbs;
    }u;
};

/** This is the structure of the private property data registered against a
 *  property group property by UMS_CDS_RegisterItemProp().
 */
struct ums_property
{
    void *client_prop_id;
    struct UMS_CDS_PropertyCbs property_cbs;
};

/** Structure holding details about a registered or external container returned by
 *  UMS_GenericGetContainerDetails(). */
struct ums_container_cfg
{
    const UMS_String cont_id_str;
    const struct UMS_CDS_ContainerCbs *cont_cbs;
    void *client_cont_priv;
    uint32_t bound_item_type;
};

/** Function for formatting results to be returned to a Browse request
 *  with a BrowseFlag of type "DirectChildren". This function is registered for
 *  all registered containers and so is generic.
 *
 *  @param[in] container_id - id of the container as returned during registration
 *                            or #UMS_CDS_INVALID_CONTAINER_ID for an external
 *                            container.
 *  @param[in] container_id_str - container id string. Null for registered containers,
 *                                non-null for external containers.
 *  @param[in] req - common cds request parameters.
 *  @param[out] xdoc - response document.
 *  @param[out] actual_count - the number of returned results.
 *  @param[out] total_matches - the total number of available results (0 if
 *                              unknown).
 *
 *  @return UPnP error code
 */
int32_t UMS_GenericBrowseDC(uint32_t container_id,
                            const UMS_String container_id_str,
                            const struct cdss_req *req,
                            struct dxml_doc *xdoc,
                            uint32_t *actual_count,
                            uint32_t *total_matches);

/** Function for formatting results to be returned to a Browse request
 *  with a BrowseFlag of type "DirectMetadata". This function is registered for
 *  all registered containers and so is generic.
 *
 *  @param[in] container_id - id of the container as returned during registration
 *                            or #UMS_CDS_INVALID_CONTAINER_ID for an external
 *                            container.
 *  @param[in] container_id_str - container id string. Null for registered containers,
 *                                non-null for external containers.
 *  @param[in] item_type - item type handle.
 *  @param[in] item_id - substring of CDS object id, following the separator.
 *  @param[in] filter - bitmask of metadata items requested.
 *  @param[out] xdoc - response document.
 *
 *  @return UPnP error code
 */
int32_t UMS_GenericBrowseMD(uint32_t container_id,
                            const UMS_String container_id_str,
                            uint32_t item_type,
                            const UMS_String item_id,
                            struct bit_array *filter,
                            struct dxml_doc *xdoc);

/** Function for formatting results to be returned to a Search request.
 *  This function is registered for all registered containers that support
 *  searching and so is generic.
 *
 *  @param[in] container_id - id of the container as returned during registration
 *                            or #UMS_CDS_INVALID_CONTAINER_ID for an external
 *                            container.
 *  @param[in] container_id_str - container id string. Null for registered containers,
 *                                non-null for external containers.
 *  @param[in] req - common cds request parameters.
 *  @param[in] search_criteria - search criteria string.
 *  @param[out] xdoc - response document.
 *  @param[out] actual_count - the number of returned results.
 *  @param[out] total_matches - the total number of available results (0 if
 *                              unknown).
 *
 *  @return UPnP error code
 */
int32_t UMS_GenericSearch(uint32_t container_id,
                          const UMS_String container_id_str,
                          const struct cdss_req *req,
                          const UMS_String search_criteria,
                          struct dxml_doc *xdoc,
                          uint32_t *actual_count,
                          uint32_t *total_matches);

/** Function for formatting results to be returned to a BrowseMD on
 *  container request. This function is registered for all registered containers
 *  and so is generic.
 *
 *  @param[in] container_id - id of the container as returned during registration
 *                            or #UMS_CDS_INVALID_CONTAINER_ID for an external
 *                            container.
 *  @param[in] container_id_str - container id string. Null for registered containers,
 *                                non-null for external containers.
 *  @param[in] filter - bitmask of metadata items requested.
 *  @param[out] xdoc - response document.
 *
 *  @return UPnP error code
 */
int32_t UMS_GenericBrowseContMD(uint32_t container_id,
                                const UMS_String container_id_str,
                                struct bit_array *filter,
                                struct dxml_doc *xdoc);

/** Function for updating an item's metadata.
 *  @param[in] container_id - container associated with item.
 *  @param[in] container_id_str - container id string. Null for registered containers,
 *                                non-null for external containers.
 *  @param[in] item_type - item type handle.
 *  @param[in] item_id - substring of CDS object id, following the separator.
 *  @param[in] upd_list_len - length of value list CSVs.
 *  @param[in] upd_list - List of previous and new values.
 *  @param[in] secure_key_buffer - buffer containing binary secure key.
 *  @param[in] secure_key_buffer_len - size of buffer containing binary secure key.
 *
 *  @return UPnP error code
 */
int32_t UMS_GenericUpdateObj(uint32_t container_id,
                             const UMS_String container_id_str,
                             uint32_t item_type,
                             const UMS_String item_id,
                             uint32_t upd_list_len,
                             const struct cdss_obj_update upd_list[],
                             const uint8_t *secure_key_buffer,
                             uint32_t secure_key_buffer_len);

/** Function for deleting an item.
 *  @param[in] container_id - container associated with item.
 *  @param[in] container_id_str - container id string. Null for registered containers,
 *                                non-null for external containers.
 *  @param[in] type_handle - item type.
 *  @param[in] item_id - substring of CDS object id, following the separator.
 *  @param[in] secure_key_buffer - buffer containing binary secure key.
 *  @param[in] secure_key_buffer_len - size of buffer containing binary secure key.
 *  @param[in] req_hdl - handle for use with response function
 *                       #UMS_CDSS_DISP_SendAsyncActionResp.
 *
 *  @return UPnP error code
 */
int32_t UMS_GenericDestroyObj(uint32_t container_id,
                              const UMS_String container_id_str,
                              uint32_t type_handle,
                              const UMS_String item_id,
                              const uint8_t *secure_key_buffer,
                              uint32_t secure_key_buffer_len,
                              void *req_hdl);

/** Adds the object's properties to the current element in \p xdoc.
 *
 *  If \p object is #UMS_CDS_NULL_OBJECT_HANDLE then the properties for the
 *  container specified by \p client_cont_priv will be added.
 *
 *  @param[in] xdoc - response XML document.
 *  @param[in] object - object to add properties for.
 *  @param[in] pg_id - property group id for container.
 *  @param[in] client_cont_priv - client's container private data.
 *  @param[in] filter - PG properties to add.
 *  @return UPnP error code
 */
int32_t UMS_GenericAddObjProps(struct dxml_doc *xdoc,
                               UMS_CDS_OBJECT_HANDLE object,
                               uint32_t pg_id,
                               void *client_cont_priv,
                               const struct bit_array *filter);

/** Gets a registered container's details, callbacks and client's container private data.
 *
 *  @param[in] container_id - container to get details of.
 *  @param[out] cont_details - details of container.
 *  @param[out] cont_cbs - container callbacks.
 *  @param[out] client_cont_priv - client's private data for container.
 *  @retval UMS_STATUS_OK - successfully got container details.
 *  @retval UMS_STATUS_FAILED - failed to get container details.
 */
SYSTEM_STATUS UMS_GenericGetRegContInfo(uint32_t container_id,
                                        const struct cdss_container **cont_details,
                                        const struct UMS_CDS_ContainerCbs **cont_cbs,
                                        void **client_cont_priv);

/** Gets details about a registered or external container.
 *  If it's an external container then the free_ext_container_info callback must
 *  be called passing in \p ext_cont_info when the caller has finished using
 *  \p ext_cont_info.
 *
 *  @param[in] container_id - container id or UMS_CDS_INVALID_CONTAINER_ID for
 *                            an external container.
 *  @param[in] ext_container_id_str - external container id string or NULL for
 *                                registered container.
 *  @param[out] cont_details - container details.
 *  @param[out] ext_cont_info - external container details.
 *  @return UPnP error code
 */
int32_t UMS_GenericGetContainerDetails(uint32_t container_id,
                            const UMS_String ext_container_id_str,
                            struct ums_container_cfg *cont_details,
                            struct UMS_CDS_ExtContainerInfo *ext_cont_info);

/** Creates a CDS Object ID for the specified \p object.
 *  The format of the CDS object ID is dependent on \p bound_prefix. If it is true
 *  then the format is
 *      prefix : locator id
 *  else
 *      parent container id @ prefix : locator id
 *
 *  @note \p cds_obj_id must be freed after use by calling UMS_SV_free().
 *
 *  @param[in] object - object to generate CDS Object ID for.
 *  @param[in] bound_prefix - true if \p cds_id_item_prefix is bound to \p parent_cont_id.
 *  @param[in] parent_cont_id - parent container id.
 *  @param[in] cds_id_item_prefix - item's CDS id prefix.
 *  @param[in] get_item_locator_cb - callback to get locator id.
 *  @param[in] client_cont_priv - client's container private data.
 *  @param[out] cds_obj_id - generated CDS Object Id.
 *  @return UPnP error code
 */
int32_t UMS_GenericCreateCDSObjId(UMS_CDS_OBJECT_HANDLE object,
                                  bool bound_prefix,
                                  const UMS_String parent_cont_id,
                                  const UMS_String cds_id_item_prefix,
                                  UMS_CDS_GetItemLocator get_item_locator_cb,
                                  void *client_cont_priv,
                                  UMS_String *cds_obj_id);

/** Gets the container update id for the specified external container.
 *
 *  @param[in] container_id_str - external container id string.
 *  @param[out] update_id - external container update id.
 *  @return UPnP error code
 */
int32_t UMS_GenericGetExtContUpdateId(const UMS_String container_id_str,
                                      uint32_t *update_id);


/** @brief Gets a CSV list string of container id, update id for all external
 *         containers that have changed since this function was last called.
 *         The returned string must be freed after use by calling UMS_SV_free().
 *
 *  @param[out] update_str -  CSV list string of container id, update id or NULL
 *                            if no update / error.
 *  @param[out] str_len - length of update string.
 */
void UMS_GenericGetExtContsUpdIdStr(char **update_str, size_t *str_len);

/** @brief Gets the object information such as CDS object handle ,
 *         its corresponding container private data and container callbacks registered
 *
 *  @param[in] container_id - id of the container as returned during registration
 *                            or #UMS_CDS_INVALID_CONTAINER_ID for an external
 *                            container.
 *  @param[in] container_id_string - container id string. Null for registered containers,
 *                                non-null for external containers.
 *  @param[in] item_type - item type handle.
 *  @param[in] item_id - substring of CDS object id, following the separator.
 *  @param[out] cont_priv - Cont priv that was registered against the container
 *  @param[out] cont_cbs - Cont callbacks that was registered against the container
 *  @param[out] object - CDS object handle for the item with object id obj_id
 *  @return - upnp_error
 */
int32_t UMSGenericTFMGetObjectInfo(uint32_t container_id,
                                   const UMS_String container_id_string,
                                   uint32_t item_type,
                                   const UMS_String item_id,
                                   void **cont_priv,
                                   struct UMS_CDS_ContainerCbs **cont_cbs,
                                   UMS_CDS_OBJECT_HANDLE *object);

/** @brief Frees the object information such as object handle which was
 *         retrieved earlier using UMSGenericTFMGetObjectInfo
 *
 *  @param[in] object - CDS object handle for the item to be freed
 *  @param[in] cont_cbs - Cont callbacks that was registered against the container
 *  @param[in] cont_priv - Cont priv that was registered against the container
 *  @return - upnp_error
 */

int32_t UMSGenericTFMFreeObjectInfo(UMS_CDS_OBJECT_HANDLE object,
                                    const struct UMS_CDS_ContainerCbs *cont_cbs,
                                    void *cont_priv);



/** @} */

/** @endcond */

#endif /* UMS_GENERIC_ACTIONS_H_ */

