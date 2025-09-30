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

#ifndef CDS_DISPATCHER_H
#define CDS_DISPATCHER_H

#include <stdint.h>
#include <stdbool.h>

#include "system_common.h"
#include "systemutil_xml.h"

#include "ums_bit_array.h"
#include "ustring.h"

#include "ums_dxml.h"
#include "ums_cds.h"
#include "ums_cds_callbacks.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_CDSS_DISPATCHER CDS server dispatcher module
 * @ingroup UMS_CDS_SERVER
 *
 * This module handles "front-line" CDS actions and where appropriate will farm
 * CDS Browse and CDS Search requests to registered submodules.
 */

 /** @addtogroup UMS_CDSS_DISPATCHER
 * @{
 */

/* Forward declaration */
struct cds_object;

#define OBJ_ID_SEPARATOR            (':')

/* When CDS Object ID has format [container] [prefix] [locator id] this is used
 * to separate the container from the prefix. */
#define CONT_OBJ_ID_SEPARATOR       ('@')

/** Structure for passing sort criteria.
 */
struct cdss_sort_criterion
{
    bool ascending;
    uint32_t ums_prop_id;
};

/** Structure for a single current or new tag/value update.
 */
struct cds_obj_tag_value
{
    uint32_t ums_prop_id;
    UMS_String val;
};

/** Structure for a single metadata object update.
 */
struct cdss_obj_update
{
    struct cds_obj_tag_value curr_tv;
    struct cds_obj_tag_value new_tv;
};

/** Structure for passing cdss_BrowseDC / cdss_Search common parameters.
 *
 */
struct cdss_req
{
    uint32_t count;              /**< requested number of entries */
    uint32_t offset;             /**< offset into container contents to begin */
    struct bit_array *filter;    /**< bit array of filter criterion */
                                 /** array of search criterion */
    struct cdss_sort_criterion sort_criteria[UMS_CDS_MAX_SORT_CRITERION];
    uint32_t num_sort_criteria;  /**< number of search criterion */
    uint8_t cds_version;         /**< action request cds version */
};

/** Callback function for formatting results to be returned to a Browse request
 * with a BrowseFlag of type "DirectChildren".
 * @note The function implementation must be synchronous.
 *
 * @param[in] container_id - id of the container as returned during registration
 *                           or #UMS_CDS_INVALID_CONTAINER_ID for an external
 *                           container.
 * @param[in] container_id_str - container id string. Null for registered containers,
 *                               non-null for external containers.
 * @param[in] req - common cds request parameters
 * @param[out] xdoc - response document
 * @param[out] actual_count - the number of returned results.
 * @param[out] total_matches - the total number of available results (0 if
 *              unknown).
 *
 * @return UPnP error code
 */

typedef int32_t (*cdss_BrowseDC)(uint32_t container_id,
                                 const UMS_String container_id_str,
                                 const struct cdss_req *req,
                                 struct dxml_doc *xdoc,
                                 uint32_t *actual_count,
                                 uint32_t *total_matches);

/** Callback function for formatting results to be returned to a Browse request
 * with a BrowseFlag of type "DirectMetadata".
 * @note The function implementation must be synchronous, result xml must be
 * formatted under \p parent_node.
 *
 * @param[in] container_id - id of the container as returned during registration
 *                           or #UMS_CDS_INVALID_CONTAINER_ID for an external
 *                           container.
 * @param[in] container_id_str - container id string. Null for registered containers,
 *                               non-null for external containers.
 * @param[in] type_handle - item type.
 * @param[in] item_id - substring of CDS object id, following the separator.
 * @param[in] filter - bitmask of metadata items requested.
 * @param[out] xdoc - response document
 *
 * @return UPnP error code
 */
typedef int32_t (*cdss_BrowseMD)(uint32_t container_id,
                                 const UMS_String container_id_str,
                                 uint32_t type_handle,
                                 const UMS_String item_id,
                                 struct bit_array *filter,
                                 struct dxml_doc *xdoc);

/** Callback function for formatting results to be returned to a cdss_Search
 * request.
 * @note The function implementation must be synchronous, result xml must be
 * formatted under \p parent_node.
 *
 * @param[in] container_id - id of the container as returned during registration
 *                           or #UMS_CDS_INVALID_CONTAINER_ID for an external
 *                           container.
 * @param[in] container_id_str - container id string. Null for registered containers,
 *                               non-null for external containers.
 * @param[in] req - common cds request parameters
 * @param[out] xdoc - response document
 * @param[out] actual_count - the number of returned results.
 * @param[out] total_matches - the total number of available results (0 if
 *             unknown).
 *
 * @return UPnP error code
 */
typedef int32_t (*cdss_Search)(uint32_t container_id,
                               const UMS_String container_id_str,
                               const struct cdss_req *req,
                               const UMS_String search_criteria,
                               struct dxml_doc *xdoc,
                               uint32_t *actual_count,
                               uint32_t *total_matches);

/** Callback function for formatting results to be returned to a cdss_BrowseMD on
 * container request.
 * @note The function implementation must be synchronous, result xml must be
 * formatted under \p parent_node.
 *
 * @param[in] container_id - id of the container as returned during registration
 *                           or #UMS_CDS_INVALID_CONTAINER_ID for an external
 *                           container.
 * @param[in] container_id_str - container id string. Null for registered containers,
 *                               non-null for external containers.
 * @param[in] filter - bitmask of metadata items requested.
 * @param[out] n - node under which the additional metadata should be
 *             added.
 *
 * @return UPnP error code
 */
typedef int32_t (*cdss_BrowseContainerMD)(uint32_t container_id,
                                          const UMS_String container_id_str,
                                          struct bit_array *filter,
                                          struct dxml_doc *xdoc);

/** Callback function for freeing the private data associated with a container.
 * @note The function implementation must be synchronous.
 *
 * @param[in] priv - container's private data to be freed.
 */
typedef void (*cdss_FreePriv)(void *priv);

/** @brief Gets the container update id for an external container.
 *  @param[in] container_id_str - container id string for external container.
 *  @param[out] update_id - container update id.
 *  @return UPnP error code
 */
typedef int32_t (*cdss_GetExtContUpdateId)(const UMS_String container_id_str,
                                           uint32_t *update_id);

/** @brief Gets a CSV list string of container id, update id for all external
 *         containers that have changed since the last time this callback was made.
 *         The string should be in UMS_SV_alloc'd memory which should be freed
 *         by the caller after use.
 *  @param[out] update_str -  CSV list string of container id, update id or NULL
 *                            if no update / error.
 *  @param[out] str_len - length of update string.
 */
typedef void (*cdss_GetExtContsUpdateIdStr)(char **update_str, size_t *str_len);

/** Callback for updating an item's metadata.
 * @note The function implementation must be synchronous.
 *
 * @param[in] container_id - id of the container as returned during registration.
 * @param[in] container_id_str - container id string. Null for registered containers,
 *                               non-null for external containers.
 * @param[in] item_type - item type handle.
 * @param[in] item_id - substring of CDS object id, following the separator.
 * @param[in] upd_list_len - length of value list CSVs.
 * @param[in] upd_list - List of previous and new values.
 * @param[in] secure_key_buffer - buffer containing binary secure key. Can be NULL.
 * @param[in] secure_key_buffer_len - size of buffer containing binary secure key.
 *
 * @return UPnP error code
 */
typedef int32_t (*cdss_UpdateObj)(
                   uint32_t container_id,
                   const UMS_String container_id_str,
                   uint32_t item_type,
                   const UMS_String item_id,
                   uint32_t upd_list_len,
                   const struct cdss_obj_update upd_list[],
                   const uint8_t *secure_key_buffer,
                   uint32_t secure_key_buffer_len);

/** Callback for deleting an item.
 * @note This function should be implemented asynchronously, such that deletion
 * of items does not adversely affect CDS server operation. Responses must be
 * sent using #UMS_CDSS_DISP_SendAsyncActionResp.
 *
 * @param[in] container_id - id of the container as returned during registration.
 * @param[in] container_id_str - container id string. Null for registered containers,
 *                               non-null for external containers.
 * @param[in] type_handle - item type.
 * @param[in] item_id - substring of CDS object id, following the separator.
 * @param[in] secure_key_buffer - buffer containing binary secure key. Can be NULL.
 * @param[in] secure_key_buffer_len - size of buffer containing binary secure key.
 * @param[in] req_hdl - handle for use with response function
 *                      #UMS_CDSS_DISP_SendAsyncActionResp.
 *
 * @return UPnP error code
 */
typedef int32_t (*cdss_DestroyObj)(
                   uint32_t container_id,
                   const UMS_String container_id_str,
                   uint32_t type_handle,
                   const UMS_String item_id,
                   const uint8_t *secure_key_buffer,
                   uint32_t secure_key_buffer_len,
                   void *req_hdl);

/** @brief Callback for vendor (proprietary) CDS action.
  *
  * @param [in] action_request - request XML document.
  * @param [in] action_result - result XML document.
  * @param [in] priv - private data passed into UMS_CDS_RegisterPropAction().
  * @param [in] request_handle - UMS action request handle.
  * @return UPnP error code
  */
typedef uint32_t (*cdss_VendorAction)(SYSTEMUTIL_XML_Node_t action_request,
                                      SYSTEMUTIL_XML_Node_t action_result,
                                      void *priv,
                                      void *request_handle);

/** Callback for obtaining buffer that contains a state variable.
 *
 * @param[in] priv - private data registered with callback
 * @param[out] buffer - buffer containing formatted state variable.
 */
typedef void (*cdss_GetStVar)(void* priv, char **buffer);

/** Callback for freeing buffer that contains a state variable.
 *
 * @param[in] priv - private data registered with callback
 * @param[in] buffer - buffer containing formatted state variable.
 */
typedef void (*cdss_FreeStVar)(void* priv, char *buffer);

/** Callback for atomically updating a State Variable value, based
 * on update data (up_priv).
 *
 * @param[in] priv - private data registered with callback
 * @param[in] systemUpdateID - System Update ID at time of change.
 * @param[in] container_id - container ID associated with change (may be
 *              UMS_CDS_INVALID_CONTAINER_ID if not applicable).
 * @param[in] cont_update_id - Container Update ID that corresponds to change
 *               (0 if container_id == UMS_CDS_INVALID_CONTAINER_ID).
 * @param[in] st_var_priv - private data corresponding to update.
 */
typedef void (*cdss_StVarUpdate) (void *priv,
                                  uint32_t system_update_id,
                                  uint32_t container_id,
                                  uint32_t cont_update_id,
                                  void *st_var_priv);

/** Structure for registering container callback functions.
 *  \p free_priv is called when the containers are destroyed at termination in
 *  order to free the private data associated with the container.
 */
struct cdss_cont_cbs
{
    cdss_BrowseDC browse_dc;
    cdss_Search search;
    cdss_BrowseContainerMD browse_md;
    cdss_FreePriv free_priv;
    cdss_GetExtContUpdateId get_ext_cont_update_id;
    cdss_GetExtContsUpdateIdStr get_ext_conts_upd_id_str_fn;
};

/** Structure for registering containers.
 */
struct cdss_container
{
    UMS_String cont_id_str;     /**< arbitrary container id string */
    uint32_t parent_id;         /**< parent container number. */
    void *priv;                 /**< Private data associated with container */
    uint32_t bound_item_type;   /**< Indicates whether this container only
                                     contains items of a single type. */
    bool restricted;            /**< Indicates whether child items may be
                                     modified. */
    bool searchable;            /**< Indicates whether child items may be
                                     searched. */
};

/** Structure for registering item callback functions.
 */
struct cdss_item_cbs
{
    cdss_BrowseMD bmd_cb;       /**< BrowseMetadata callback function. */
    cdss_UpdateObj upd_cb;      /**< [X_NDS_]UpdateObject callback function. */
    cdss_DestroyObj des_cb;     /**< [X_NDS_]DestroyObject callback function. */
};


/** Structure for registering item types.
 *
 *  If this item type can be used by multiple containers then \p bound_cont_id
 *  will be set to UMS_CDS_INVALID_CONTAINER_ID. The CDS Object ID will then
 *  have the format container id : item prefix : locator id.
 *
 *  If this item type can only be used by a single container then \p bound_cont_id
 *  will be set to the container id. The CDS Object ID will then have the format
 *  item prefix : locator id.
 */
struct cdss_item
{
    uint8_t prefix[UMS_CDS_MAX_PREFIX_BUFSIZE];  /**< short 3-4 character prefix, e.g. REC */
    void *priv;               /**< Private data returned with cdss_item_cbs. */
    uint32_t pg_id;           /**< Id of property group associated with item. */
    uint32_t bound_cont_id;   /**< Bound container id. */
};

/** Function for registering a container instance.
 *
 * This function supports static and dynamic container ID allocation, through
 * the \p req_cont_num parameter. If an ID is requested that is not available,
 * then one will be dynamically assigned. It is up to the caller to track the ID
 * assigned.
 *
 * @param[in] c - structure of container information that is to be registered.
 * @param[in] req_cont_num - requested numerical container ID (without prefix).
 *            May be set to UMS_CDS_INVALID_CONTAINER_ID for dynamic ID allocation.
 * @param[out] alloc_cont_num - allocated numerical container ID (without prefix).
 *
 * @retval UMS_STATUS_OK - Handlers registered.
 * @retval UMS_STATUS_FAILED - Handlers not registered.
 */
SYSTEM_STATUS UMS_CDSS_DISP_RegContainer(const struct cdss_container *c,
                                         uint32_t req_cont_num,
                                         uint32_t *alloc_cont_num);

/** Function for unregistering a container instance.
 *
 * @param[in] container_id - id of container to remove.
 *
 * @retval UMS_STATUS_OK - container instance successfully removed.
 * @retval UMS_STATUS_FAILED - failed to remove container instance.
 */
SYSTEM_STATUS UMS_CDSS_DISP_UnregContainer(uint32_t container_id);

/** Function for registering an item type.
 *
 * @param[in] i - structure of item information that is to be registered.
 * @param[out] item_type - item type handle.
 *
 * @retval UMS_STATUS_OK - Item registered.
 * @retval UMS_STATUS_FAILED - Failed to register item.
 */
SYSTEM_STATUS UMS_CDSS_DISP_RegisterItemType(const struct cdss_item *i,
                                             uint32_t *item_type);

/** Gets details of a registered item type.
 *
 * @param[in] type_handle - item type handle.
 * @param[out] details - information about item.
 *
 * @retval UMS_STATUS_OK - Successfully got details.
 * @retval UMS_STATUS_FAILED - Invalid type handle.
 */
SYSTEM_STATUS UMS_CDSS_DISP_GetItemTypeDetails(uint32_t type_handle,
                                               const struct cdss_item **details);

/** Returns the number of configured item types.
 *
 *  @return Number of configured item types.
 */
uint32_t UMS_CDSS_DISP_GetNumItemTypes(void);

/* For the specified CDS Object Id returns the parent container id, the locator
 * id part of the CDS ObjectId and the corresponding type.
 * @note \p cds_id must reference an item and not a container.
 *
 * @param[in] cds_id - CDS Object ID.
 * @param[out] container_id - corresponding container id.
 * @param[out] item_id - locator part of CDS Object Id.
 * @param[out] item_type - equivalent item type.
 *
 * @retval UMS_STATUS_OK - Successfully got type and id.
 * @retval UMS_STATUS_FAILED - Failed to get type and id.
 */
SYSTEM_STATUS UMS_CDSS_DISP_GetCDSIdDetails(const UMS_String cds_id,
                                            uint32_t *container_id,
                                            const UMS_String *item_id,
                                            uint32_t *item_type);

/** Binds an item type to a specific container.
 *
 * @param[in] type_handle - item type handle
 * @param[in] container_id - id of container to bind item type to.
 *
 * @retval UMS_STATUS_OK - Successfully bound container.
 * @retval UMS_STATUS_FAILED - Invalid type handle.
 */

SYSTEM_STATUS UMS_CDSS_DISP_BindItemToCont(uint32_t type_handle,
                                           uint32_t container_id);

/** Function for registering sort capabilities.
 *
 * @param[in] bit_array - bit array of supported types in terms of UMS property id.
 */
void UMS_CDSS_DISP_RegisterSortCapabilities(const struct bit_array *bit_array);

/** Function for registering search capabilities.
 *
 * @param[in] bit_array - bit array of supported types in terms of UMS property id.
 */
void UMS_CDSS_DISP_RegisterSearchCapabilities(const struct bit_array *bit_array);

/** Informs dispatcher of an update to a state variable.
 *
 * This can be called from any context.
 *
 * SystemUpdateID is always incremented. If container_number is supplied its
 * update ID will be incremented.
 *
 * An event will be posted to the server thread to action the state variable
 * change. Update function registered with #UMS_CDSS_DISP_registerStVar will be
 * called from that context to generate the new value. Timers will be managed in
 * that context to ensure state variables are evented at the appropriate rate.
 *
 * @param[in] system_update_id_only - if true then only the SystemUpdateID will
 *            be incremented.
 * @param[in] container_number - container number returned by
 *              #UMS_CDSS_DISP_RegContainer (may be #UMS_CDS_INVALID_CONTAINER_ID
 *              if not applicable).
 * @param[in] ext_cont_update_id - if the update is associated with an external
 *            container and X_NDS_UpdateDataAvailable, then this contains the
 *            update id.
 * @param[in] st_var_name - Optional state variable name associated with change
 *              (may be NULL, if non-NULL it should match a variable previously
 *              registered with #UMS_CDSS_DISP_registerStVar).
 * @param[in] st_var_priv - Optional private data handle relating to state
 *              variable change (may be NULL).
 */
void UMS_CDSS_DISP_NotifySystemUpdate(bool system_update_id_only,
                                      uint32_t container_number,
                                      uint32_t ext_cont_update_id,
                                      const char *st_var_name,
                                      void *st_var_priv);

/** Gets the data associated with the container supplied in the call to
 *  UMS_CDSS_DISP_RegisterContainer()
 *
 * @param[in] container_number - number of container.
 * @param[out] details - pointer to container details.
 *
 * @retval UMS_STATUS_OK - Got container details.
 * @retval UMS_STATUS_FAILED - Failed to get container details.
 */
SYSTEM_STATUS UMS_CDSS_DISP_GetContDetails(uint32_t container_number,
                                           const struct cdss_container **details);

/** Function for obtaining the Container Update ID.
 *
 * @param[in] container_number - number of container. Set to #UMS_CDS_INVALID_CONTAINER_ID
 *                               if this is an external container.
 * @param[in] ext_cont_id_str - external container id string.
 * @param[out] container_UID - Pointer to receive updated container update ID.
 *
 * @return UPnP error
 */
int32_t UMS_CDSS_DISP_GetContUID(uint32_t container_number,
                                 const UMS_String ext_cont_id_str,
                                 uint32_t *container_UID);

/** Obtains the number and list of children for the supplied container ID.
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
SYSTEM_STATUS UMS_CDSS_DISP_FindContChildren(uint32_t container_number,
                                             uint32_t **child_list,
                                             uint32_t *child_list_len);

/** Function to obtain System Update ID
 *
 *  @return system update id.
 */
uint32_t UMS_CDSS_DISP_GetSystemUpdateID(void);

/** Register a state variable callback function.
 *
 * @param[in] name - State variable name
 * @param[in] priv - private data used in callback
 * @param[in] get_cb - Callback function to get variable
 * @param[in] free_cb - Callback function to free variable (may be NULL).
 * @param[in] update_cb - Callback function to update state variable in UMS
 *                        context.
 *
 * @retval UMS_STATUS_OK - State variable registered.
 * @retval UMS_STATUS_FAILED - State variable not registered.
 */
SYSTEM_STATUS UMS_CDSS_DISP_registerStVar(const char *name,
                                          void *priv,
                                          cdss_GetStVar get_cb,
                                          cdss_FreeStVar free_cb,
                                          cdss_StVarUpdate update_cb);

/** @brief Registers an asynchronous proprietary action.
 *
 *  The proprietary action name must begin with "X_".
 *  When the proprietary action is received, Dispatcher will invoke \p action_cb
 *  callback passing in \p priv.
 *
 *  @param[in] action_name - proprietary action name.
 *  @param[in] priv - private data to be supplied in \p action_cb callback.
 *  @param[in] action_cb - callback to handle proprietary action.
 *  @retval #UMS_STATUS_OK
 *  @retval #UMS_STATUS_FAILED
 */
SYSTEM_STATUS UMS_CDSS_DISP_RegVendorAction(const char *action_name,
                                            void *priv,
                                            cdss_VendorAction action_cb);

/** Function for responding to action requests that use asynchronous callbacks.
 * Response XML should be formatted under the parent node passed in in the
 * original callback, where appropriate. \sa cdss_destroyObj
 *
 * @param[in] req_hdl - CDS object info
 * @param[in] upnp_err - upnp error code
 */
void UMS_CDSS_DISP_SendAsyncActionResp(void *req_hdl,
                                       int32_t upnp_err);

/** Function for registering the callbacks associated with the optional CDS action
 *
 * @param[in] action_cbs - callbacks for the CDS action
 */
void UMS_CDSS_DISP_RegOptCDSActions(const struct UMS_CDS_ActionCbs *action_cbs);

/** @} */

/** @endcond */


#endif /* CDS_DISPATCHER_H */
