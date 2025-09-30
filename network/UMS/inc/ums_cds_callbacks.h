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
 *
 */

#ifndef UMS_CDS_CALLBACKS_H_
#define UMS_CDS_CALLBACKS_H_


#include <stdbool.h>
#include <stdint.h>

#include "system_common.h"
#include "systemutil_xml.h"
#include "systemlocator.h"

#include "ums_common.h"
#include "ums_scp.h"


/** @defgroup UMS_CDS_CALLBACK CDS Callback Interface
 *  @ingroup UMS_CDS
 *
 * This is the CDS callback interface. These prototypes represent callback
 * functions that are registered via the CDS interface and UMS uses to
 *
 * - map received sort order to a UMS client specific sort order object.
 * - map received search criteria to a corresponding UMS client database filter object.
 * - request a list of objects to export based on the sort and filter objects.
 * - get an item from a list.
 * - read, write and delete a regsitered property.
 *
 * These protototypes therefore represent all the functionality that a UMS client
 * must implement in order to customise the UMS CDS framework.
 *
 * Many of the descriptions below make reference to external containers.
 * External containers are containers that have not been registered with UMS.
 * Therefore UMS must make additional callbacks in order to get more information
 * about the external container.
 *
 * @note In general CMC callback functions should not be blocking, however,
 * the UMS CDS callbacks are an exception. UMS CDS supports concurrent actions,
 * however, these are queued and processed sequentially. Therefore when generating
 * an action response, UMS can not proceed any further until it has obtained the
 * data requested via the callback function. Therefore it is acceptable for the
 * callback function to block while the UMS client is obtaining the data.
 */

#ifdef __cplusplus
extern "C" {
#endif


/** @addtogroup UMS_CDS_CALLBACK
 * @{
 */

/** @brief Macro for constructing return status.
 *
 * \p status in the range 0 to 99 is used for CDS statuses.
 * \p status in the range 100 upwards is used for CDS callback statuses.
 */
#define UMS_CDS_CB_STATUS(status, severity)                     \
    SYSTEM_MAKE_COMPONENT_STATUS(UMS_COMP_ID, UMS_MAKE_IF_ID(UMS_CDS_IF_ID), \
                                 (severity), ((uint32_t)100u + (uint32_t)status))

/** @brief Generic success */
#define UMS_CDS_CB_STATUS_OK UMS_CDS_CB_STATUS(0u, SEVERITY_NONE)

/** @brief Generic failure, unknown reason. */
#define UMS_CDS_CB_STATUS_FAILED UMS_CDS_CB_STATUS(1u, SEVERITY_SEVERE)

/** @brief Invalid input parameter passed into API (null pointer, array index
 * out of range, size too large)
 */
#define UMS_CDS_CB_STATUS_INVALID_PARAM UMS_CDS_CB_STATUS(2u, SEVERITY_SEVERE)

/** @brief Returned by #UMS_CDS_GetList when there are no matching objects.
 */
#define UMS_CDS_CB_STATUS_NO_OBJECTS UMS_CDS_CB_STATUS(3u, SEVERITY_SEVERE)

/** @brief Returned by #UMS_CDS_WritePropVal when supplied value is invalid. */
#define UMS_CDS_CB_STATUS_INVALID_VALUE UMS_CDS_CB_STATUS(4u, SEVERITY_SEVERE)

/** @brief Returned by #UMS_CDS_SortCriteriaToSortOrder if sort criteria are invalid. */
#define UMS_CDS_CB_STATUS_INVALID_SORT UMS_CDS_CB_STATUS(5u, SEVERITY_SEVERE)

/** @brief Returned by #UMS_CDS_SortCriteriaToSortOrder if search criteria are invalid. */
#define UMS_CDS_CB_STATUS_INVALID_SEARCH UMS_CDS_CB_STATUS(6u, SEVERITY_SEVERE)

/** @brief Returned by #UMS_CDS_ReadPropVal if attribute is to be skipped and not
 *  added to the response.
 */
#define UMS_CDS_CB_STATUS_SKIP UMS_CDS_CB_STATUS(7u, SEVERITY_SEVERE)

/** @brief Returned by #UMS_CDS_GetLocatedObject, if the object referenced by
 *  the locator does not exist.
 */
#define UMS_CDS_CB_NO_SUCH_OBJECT UMS_CDS_CB_STATUS(8u, SEVERITY_SEVERE)

/** @brief Returned by #UMS_CDS_DeletePropVal and #UMS_CDS_WritePropVal if
 *  the property is read only.
 */
#define UMS_CDS_CB_STATUS_READ_ONLY UMS_CDS_CB_STATUS(9u, SEVERITY_SEVERE)

/** @brief Maximum supported number of sort criteria. */
#define UMS_CDS_MAX_SORT_CRITERION 4u

/** @brief Null handle for #UMS_CDS_LIST_HANDLE */
#define UMS_CDS_NULL_LIST_HANDLE 0xFFFFFFFFu

/** @brief Null handle for #UMS_CDS_OBJECT_HANDLE */
#define UMS_CDS_NULL_OBJECT_HANDLE 0xFFFFFFFFu

/** @brief Null handle for #UMS_CDS_FILTER_HANDLE */
#define UMS_CDS_NULL_FILTER_HANDLE 0xFFFFFFFFu

/** @brief Null handle for #UMS_CDS_SORT_ORDER */
#define UMS_CDS_NULL_SORT_ORDER 0xFFFFFFFFu

/** @brief Private data for external container.
 *
 *  Client supplied private data for the parent container is passed into
 *  many of the callbacks. However, in the following scenarios, UMS will not
 *  have the private data. Therefore UMS_CDS_EXT_CONTAINER_PRIV will be used in
 *  the following circumstances, when:
 *
 *  - UMS_CDS_GetExtContainerObj is called then UMS_CDS_FreeObject to free the
 *    object. UMS_CDS_EXT_CONTAINER_PRIV will be passed into UMS_CDS_FreeObject.
 *
 *  - A BrowseMD is performed on an external container. UMS_CDS_EXT_CONTAINER_PRIV
 *    will be passed into the property callbacks as UMS doesn't know what the parent
 *    container is and hence doesn't have any private data for it.
 */
#define UMS_CDS_EXT_CONTAINER_PRIV 0xFFFFFFFEu

/** @brief Used with #UMS_CDS_ExtContainerInfo to prevent UMS adding the childCount
 *  attribute to an external container. */
#define UMS_CDS_CHILD_COUNT_NOT_AVAIL 0xFFFFFFFFu

/** @brief Handle representing a list of objects. */
typedef uint32_t UMS_CDS_LIST_HANDLE;

/** @brief Handle representing an object in a list. */
typedef uint32_t UMS_CDS_OBJECT_HANDLE;

/** @brief Handle representing a filter object (based on search criteria). */
typedef uint32_t UMS_CDS_FILTER_HANDLE;

/** @brief Results sort order obtained by mapping #UMS_CDS_SortCriteria to the
 *  UMS client's specific sort order type. */
typedef uint32_t UMS_CDS_SORT_ORDER;

/** @brief Defines whether an object refers to a container or an item when
 *  requesting a list of objects. Used in #UMS_CDS_GetListParams. */
enum UMS_CDS_ObjectType
{
    UMS_CDS_OT_UNDEF,
    UMS_CDS_OT_CONTAINER,
    UMS_CDS_OT_ITEM,
    UMS_CDS_OT_LAST_VALUE
};

/** @brief Defines a sort criterion i.e. a single property to sort on. */
struct UMS_CDS_SortCriterion
{
    bool ascending;        /*!< @brief If true then sort property in ascending order */
    uint32_t ums_prop_id;  /*!< @brief Property to sort on. */
};

/** @brief Defines a set of properties to sort on. Result should be sorted by
 *  index 0, then 1, 2 and 3 of \p criterion array */
struct UMS_CDS_SortCriteria
{
    uint32_t num_criterion; /*!< @brief Number of sort criterion */
    struct UMS_CDS_SortCriterion criterion[UMS_CDS_MAX_SORT_CRITERION]; /*!< @brief Sort criterion. */
};

/** @brief Contains a client property id and its corresponding value, used to
 *  pass array of properties to UMS client during CreateObject action. */
struct UMS_CDS_ObjProp
{
    void *client_prop_id;
    UMS_String prop_value;
};

/** @brief Contains information about an external container.
 *
 *  \p container_id_str - container id string.
 *  \p parent_container_id_str - parent container id string.
 *  \p priv - UMS client's private data for the external container.
 *  \p container_type - container type handle returned by UMS_CDS_RegisterContainerType().
 *  \p child_count - child container count. UMS will ignore this if the childCount
 *                   property has not been enabled via the UMS config. file or
 *                   this is set to #UMS_CDS_CHILD_COUNT_NOT_AVAIL.
 *  \p restricted -  true if container is restricted.
 *  \p searchable - true if container is searchable. UMS will ignore this if the
 *                  searchable property has not been enabled via the UMS config. file.
 */
struct UMS_CDS_ExtContainerInfo
{
    UMS_String container_id_str;
    UMS_String parent_container_id_str;
    void  *priv;
    uint32_t container_type;
    uint32_t child_count;
    bool restricted;
    bool searchable;
};

/** @brief Contains container update information for an external container.
 *
 *  \p container_id_str - container id string.
 *  \p container_update_id - value of current container update id for this container.
 */
struct UMS_CDS_ExtContainerUpdate
{
    const UMS_String container_id_str;
    uint32_t container_update_id;
};

/** @brief Set of parameters used when requesting a list of items or external containers
 *  containers via #UMS_CDS_GetList.
 *
 *  \p list_object_type - specifies whether UMS is requesting a list of external
 *                        containers or items within a container (registered or external).
 *  \p filter - the objects returned will be based on this filter.
 *  \p sort_order - how the list should be sorted.
 *  \p start_index - index of first required object within the complete list.
 *  \p req_num_objs - number of objects required.
 *  \p cont_priv - private data supplied in call to UMS_CDS_RegisterContainer()
 *                 or from #UMS_CDS_GetExtContainerInfo for external containers.
 */
struct UMS_CDS_GetListParams
{
    enum UMS_CDS_ObjectType list_object_type;
    UMS_CDS_FILTER_HANDLE filter;
    UMS_CDS_SORT_ORDER sort_order;
    uint32_t start_index;
    uint32_t req_num_objs;
    void *cont_priv;
};

/** @brief Callback to get number of instances of a multi-valued property.
 *  @param [in] client_prop_id - client property id that identifies multi-valued property.
 *  @param [in] object - that has multi-valued property.
 *  @param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  @param [out] num_prop_inst - number of instances of multi-valued property.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *
 * This can be a blocking function.
 *
 * This function can be called for both items and containers.
 *
 * If the property is single valued then \p num_prop_inst should be set to 1.
 *
 * If an independent property has been registered with UMS as being multi-valued
 * then UMS will invoke this callback to obtain the total number of instances of
 * the property in the response.
 *
 * If this property is not to be added to the response then \p num_prop_inst
 * should be set to 0.
 *
 * If it is a registered container property then \p object will be set to
 * #UMS_CDS_NULL_OBJECT_HANDLE and the client can determine the container from \p priv.
 *
 * If it is an external container then \p object will be set to an external
 * container object and \p priv to the value obtained from #UMS_CDS_GetExtContainerInfo
 * except for the cases described above against #UMS_CDS_EXT_CONTAINER_PRIV.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetNumPropInst)(void *client_prop_id,
                                                UMS_CDS_OBJECT_HANDLE object,
                                                void *priv,
                                                uint32_t *num_prop_inst);

/** @brief Callback to read a property value.
 *  @param [in] client_prop_id - client property id that identifies property to read.
 *  @param [in] instance - specifies instance of multi-valued independent property.
 *  @param [in] object - to read property from.
 *  @param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  @param [in] prop_value_buffer - buffer to write property value string into.
 *  @param [in] buffer_length - length of buffer to write property value string into.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *  @retval #UMS_CDS_CB_STATUS_SKIP
 *
 *
 * This can be a blocking function.
 *
 * This function can be called for both items and containers.
 *
 * If this function is being called to read the value of an independent or
 * dependent (attribute) property and for this particular instance it is not to
 * be added then #UMS_CDS_CB_STATUS_SKIP should be returned. However, required
 * properties can not be skipped and so the CDS action will fail if an attempt
 * is made to skip a required property.
 *
 * @note If \p client_prop_id is a dependent property (attribute) then \p instance
 *       refers to the instance of its parent property.
 * @note The size of the property value buffer is specified by the project
 *       define UMS_PRJ_MAX_PROP_VAL_BUFSIZE.
 *
 * If it is a container property then \p object will be set to #UMS_CDS_NULL_OBJECT_HANDLE
 * and the client can determine the container from \p priv.
 *
 * If it is an external container then \p object will be set to an external
 * container object and \p priv to the value obtained from #UMS_CDS_GetExtContainerInfo
 * except for the cases described above against #UMS_CDS_EXT_CONTAINER_PRIV.
 */
typedef SYSTEM_STATUS (*UMS_CDS_ReadPropVal)(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

/** @brief Callback to write a property value.
 *  @param [in] client_prop_id - client property id that identifies property to write.
 *  @param [in] instance - specifies instance of independent multi-valued property.
 *  @param [in] object - to update.
 *  @param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  @param [in] prop_value_str - property value string to write.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *  @retval #UMS_CDS_CB_STATUS_INVALID_VALUE
 *  @retval #UMS_CDS_CB_STATUS_READ_ONLY
 *
 * This can be a blocking function.
 *
 * This function can be called for both items and containers.
 *
 * If the property value \p prop_value_str is invalid then #UMS_CDS_CB_STATUS_INVALID_VALUE
 * should be returned.
 *
 * If the property already exists but cannot be updated i.e. it is read only then
 * #UMS_CDS_CB_STATUS_READ_ONLY should be returned.
 *
 * If the property does not exist but it is not permitted to add the property then
 * #UMS_CDS_CB_STATUS_FAILED should be returned.
 *
 * @note If \p client_prop_id is a dependent property (attribute) then \p instance
 *       refers to the instance of its parent property.
 *
 * If it is a container property then \p object will be set to #UMS_CDS_NULL_OBJECT_HANDLE
 * and the client can determine the container from \p priv.
 *
 * If it is an external container then \p object will be set to an external
 * container object and \p priv to the value obtained from #UMS_CDS_GetExtContainerInfo
 * except for the cases described above against #UMS_CDS_EXT_CONTAINER_PRIV.
 */
typedef SYSTEM_STATUS (*UMS_CDS_WritePropVal)(void *client_prop_id,
                                              uint32_t instance,
                                              UMS_CDS_OBJECT_HANDLE object,
                                              void *priv,
                                              const UMS_String prop_value_str);

/** @brief Callback to delete a property.
 *  @param [in] client_prop_id - client property id that identifies property to delete.
 *  @param [in] instance - specifies instance of independent multi-valued property.
 *  @param [in] object - to delete property from.
 *  @param [in] priv - private data supplied in #UMS_CDS_RegisterContainer.
 *  @param [in] prop_value_str - property value string.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *  @retval #UMS_CDS_CB_STATUS_READ_ONLY
 *
 *
 * This can be a blocking function.
 *
 * This function can be called for both items and containers.
 *
 * If the property exists but cannot be deleted i.e. it is read only then
 * #UMS_CDS_CB_STATUS_READ_ONLY should be returned.
 *
 * If the property has been registered with UMS as a required property then
 * UMS will return a 'Required tag' UPnP error.
 *
 * @note If \p client_prop_id is a dependent property (attribute) then \p instance
 *       refers to the instance of its parent property.
 *
 * If it is a container property then \p object will be set to #UMS_CDS_NULL_OBJECT_HANDLE
 * and the client can determine the container from \p priv.
 *
 * If it is an external container then \p object will be set to an external
 * container object and \p priv to the value obtained from #UMS_CDS_GetExtContainerInfo
 * except for the cases described above against #UMS_CDS_EXT_CONTAINER_PRIV.
 */
typedef SYSTEM_STATUS (*UMS_CDS_DeletePropVal)(void *client_prop_id,
                                               uint32_t instance,
                                               UMS_CDS_OBJECT_HANDLE object,
                                               void *priv);

/** @brief Informs UMS client of start of search or browse request.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *
 * This can be a blocking function.
 *
 * UMS will call this function at the very start of processing a Search or Browse
 * request after #UMS_CDS_IsDbAvailable has been called. This allows the client
 * to perform any initialisation etc. before the request is processed. This
 * can be set to NULL if it is not required.
 */
typedef void (*UMS_CDS_ActionStart)(void *priv);

/** @brief Informs UMS client of the completion of a search or browse request.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *
 * This can be a blocking function.
 *
 * UMS will call this function at the very end of processing a Search or Browse
 * request. This allows the client to perform any cleanup etc. after the request
 * has been processed. This can be set to NULL if it is not required.
 */
typedef void (*UMS_CDS_ActionEnd)(void *priv);

/** @brief Informs UMS client of start of an UpdateObject action.
 *  @param[in] object - object to be updated.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @param[in] secure_key_buffer - buffer containing binary secure key. Can be NULL.
 *  @param[in] secure_key_buffer_len - size of buffer containing binary secure key.
 *  @retval UPnP error code
 *
 * This can be a blocking function.
 *
 * UMS will call UMS_CDS_ContainerCbs#update_obj_start_cb at the very start of
 * processing an UpdateObject request. This allows the client to perform any
 * initialisation etc. before the request is processed. UMS will then call
 * #UMS_CDS_ReadPropVal, #UMS_CDS_WritePropVal and #UMS_CDS_DeletePropVal to
 * perform the updates. After it has finished the updates it will call
 * UMS_CDS_ContainerCbs#update_obj_commit_cb. This is so that the client can then
 * commit all the property changes together ensuring that the update is atomic.
 *
 * If the UpdateObject action is supplied with a \<SecureKey\> argument
 * (containing a hex encoded string) then \p secure_key_buffer will point to a
 * buffer containing the equivalent binary version of the secure key. The
 * buffer will not be valid when the callback terminates.
 *
 * If the UpdateObject action is not supplied with a \<SecureKey\> argument (or
 * there is an error with it) then \p secure_key_buffer will be set to NULL and
 * \p secure_key_buffer_len will be set to 0.
 *
 * This callback can be set to NULL if the parent container was configured as
 * restricted in #UMS_CDS_Container.
 */
typedef uint32_t (*UMS_CDS_UpdateObjStart)(UMS_CDS_OBJECT_HANDLE object,
                                           void *priv,
                                           const uint8_t *secure_key_buffer,
                                           uint32_t secure_key_buffer_len);

/** @brief Informs UMS client of end of an UpdateObject action.
 *  @param[in] object - object to be updated.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @param[in] commit - true to commit changes, false to rollback changes.
 *  @retval UPnP error code
 *
 * This can be a blocking function.
 *
 * UMS will call UMS_CDS_ContainerCbs#update_obj_start_cb at the very start of
 * processing an UpdateObject request. This allows the client to perform any
 * initialisation etc. before the request is processed. UMS will then call
 * #UMS_CDS_ReadPropVal, #UMS_CDS_WritePropVal and #UMS_CDS_DeletePropVal to
 * perform the updates. After it has finished the updates it will call
 * UMS_CDS_ContainerCbs#update_obj_commit_cb. This is so that the client can then
 * commit all the properties changes together ensuring that the update is atomic.
 * If \p commit is true then the changes should be committed, else if it is false
 * the changes should be rolled back returning the object to its state before the
 * UpdateObject action started.
 *
 * Can be set to NULL if the parent container was configured as restricted in
 * #UMS_CDS_Container.
 */
typedef uint32_t (*UMS_CDS_UpdateObjCommit)(UMS_CDS_OBJECT_HANDLE object,
                                            void *priv,
                                            bool commit);

/** @brief Checks if database is available for queries.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @param[out] db_is_available - true if database is available else false.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *
 * This can be a blocking function.
 *
 * UMS will call this function to check that the database is available before
 * making any request for lists of objects etc. This can be set to NULL if it is
 * not required.
 */
typedef SYSTEM_STATUS (*UMS_CDS_IsDbAvailable)(void *priv,
                                               bool *db_is_available);

/** @brief Maps sort criteria specified in action request to equivalent UMS client sort order.
 *  @param[in] sort_criteria - from browse/search request.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @param[in] object_filter - object filter that realises search parse tree.
 *  @param[out] sort_order - equivalent UMS client sort order object.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *  @retval #UMS_CDS_CB_STATUS_INVALID_SORT
 *
 *
 * This can be a blocking function.
 *
 * Should check that the sort criteria are valid and return an equivalent sort
 * order object. If the sort criteria are not supported or are invalid then
 * #UMS_CDS_CB_STATUS_INVALID_SORT should be returned.
 *
 * For a CDS browse \p object_filter will be set to the value returned by
 * #UMS_CDS_GetDefaultObjectFilter.
 */
typedef SYSTEM_STATUS (*UMS_CDS_SortCriteriaToSortOrder)(const struct UMS_CDS_SortCriteria *sort_criteria,
                                                         void *priv,
                                                         UMS_CDS_FILTER_HANDLE object_filter,
                                                         UMS_CDS_SORT_ORDER *sort_order);

/** @brief Frees sort order object created by #UMS_CDS_SortCriteriaToSortOrder.
 *  @param[in] sort_order - UMS client sort order object.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *
 * This can be a blocking function.
 *
 * This can be set to NULL if #UMS_CDS_SORT_ORDER is not dynamically allocated.
 */
typedef SYSTEM_STATUS (*UMS_CDS_FreeSortOrder)(UMS_CDS_SORT_ORDER sort_order,
                                               void *priv);

/** @brief Gets the default object filter.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @param[out] object_filter - default object filter.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *
 * This can be a blocking function.
 *
 * This retrieves the default object filter that UMS is to use when processing
 * a browse request or a search request where the search criteria are "*".
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetDefaultObjectFilter)(void *priv,
                                                        UMS_CDS_FILTER_HANDLE *object_filter);

/** @brief Convert search criteria to a filter object.
 *  @param[in] search_criteria - search criteria string.
 *  @param[in] priv - UMS client private data associated with container.
 *  @param[out] object_filter - object filter that realises search criteria.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *  @retval #UMS_CDS_CB_STATUS_INVALID_SEARCH
 *
 *
 * This function converts the supplied search criteria into an equivalent
 * \p object_filter which UMS can use in the call to #UMS_CDS_GetList in order
 * to retrieve a list of objects to be exported that meet the search criteria.
 * If the UMS client wishes to parse the search criteria by using a parse tree
 * then it can pass \p search_criteria into UMS_SCP_Parse() to produce a parse
 * tree and then use the other UMS SCP functions to navigate the tree.
 * If the search criteria are invalid then #UMS_CDS_CB_STATUS_INVALID_SEARCH
 * should be returned.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetObjectFilter)(const UMS_String search_criteria,
                                                 void *priv,
                                                 UMS_CDS_FILTER_HANDLE *object_filter);

/** @brief Allows UMS client to update Browse/Search filter for custom
 *         processing of the filter.
 *  @param[in] is_item_type - true if \p object_type refers to an item type.
 *                          - false if \p object_type refers to a container type.
 *  @param[in] object_type - item or container type id.
 *  @param[in,out] filter_props - array of filter properties indexed by
 *                                UMS property id.
 *  @param[in] num_filter_props - number of properties in filter array.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *
 *  This can be a blocking function.
 *
 *  When processing a CDS browse or search filter, UMS constructs the filter it
 *  will use based on what properties are valid for the container or item type
 *  and any required independent and dependent properties. However, a project
 *  may define other arbitrary relationships between properties. e.g. if
 *  independent properties X and Y are present in the filter then Z must be
 *  added to the filter.
 *
 *  Therefore in order to allow a project to define custom processing of the
 *  filter, this callback will be invoked after UMS has performed its default
 *  processing of the filter i.e. adding any required properties that were specified
 *  when the properties were registered against the container or item type. This
 *  will allow the project to examine the filter set by UMS according to the
 *  default processing rules and to perform any custom processing. If the project
 *  does not require any custom processing then the callback should be set to NULL.
 *
 *  /p filter_props is an array of properties which is indexed by the UMS property
 *  id. e.g. if filter_props[4] == true then this means that the property with
 *  a UMS property id of 4 is present in the filter. Therefore properties can
 *  be added to the filter by setting the corresponding entry to true. Properties
 *  set by UMS in the filter should not be removed.
 *  /p num_filter_props should be equal to the maximum UMS property id.
 *
 *  This can be set to NULL if no custom processing of the filter is required.
 */
typedef SYSTEM_STATUS (*UMS_CDS_UpdateCDSFilter)(bool is_item_type,
                                                 uint32_t object_type,
                                                 bool *filter_props,
                                                 uint32_t num_filter_props);

/** @brief Free an object filter.
 *  @param[in] object_filter - to destroy.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *
 * This can be a blocking function.
 *
 *  This can be set to NULL if #UMS_CDS_FILTER_HANDLE is not dynamically allocated.
 *  Frees an object filter created by #UMS_CDS_GetObjectFilter or
 *  #UMS_CDS_GetDefaultObjectFilter.
 */
typedef SYSTEM_STATUS (*UMS_CDS_FreeObjectFilter)(UMS_CDS_FILTER_HANDLE object_filter,
                                                  void *priv);

/** @brief Requests a list of external containers or items within a registered
 *         or external container to be exported via CDS based on the supplied filter.
 *  @param[in] get_list_params - request parameters.
 *  @param[out] total_num_objs - total number of objects that match the filter.
 *  @param[out] actual_num_objs - actual number of objects returned.
 *  @param[out] list - list of objects to be exported.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *  @retval #UMS_CDS_CB_STATUS_NO_OBJECTS
 *
 * This can be a blocking function.
 *
 *  This is called by UMS to get a list of objects to be exported via CDS, held
 *  within the container specified by  \p get_list_params->cont_priv. UMS will
 *  either request a list of external containers or items via
 *  \p get_list_params->object_type.
 *
 *  A list based on \p get_list_params->filter and \p get_list_params->sort_order
 *  should be generated. If no sort order has been specified then
 *  \p get_list_params->sort_order will be set to#UMS_CDS_NULL_SORT_ORDER.
 *
 *  The list returned via \p list should contain a subset of the objects in the
 *  total list and is specified by \p get_list_params->start_index and
 *  \p get_list_params->req_num_objs. The actual number of elements in the list
 *  should be returned via \p actual_num_items. e.g. 10 items could be requested
 *  but only 5 are available.
 *
 *  @note As per the CDS spec if \p total_num_objs (which maps to CDS TotalMatches)
 *  cannot be calculated in a timely manner but matching objects can be returned then
 *  \p total_num_objs must be set to zero.
 *
 *  If \p get_list_params->req_num_objs is 0 then \p total_num_objs must still
 *  be calculated and \p list must be set to #UMS_CDS_NULL_LIST_HANDLE.
 *
 *  If \p total_num_objs cannot be calculated in a timely manner and no matching
 *  objects can be returned then #UMS_CDS_CB_STATUS_NO_OBJECTS should be returned.
 *
 *  If \p get_list_params->start_index is past the end of the list then
 *  \p total_num_objs must still be calculated, \p actual_num_objs must be set
 *  to 0 and \p list must be set to #UMS_CDS_NULL_LIST_HANDLE.
 *
 *  If an instance of a container type only holds child containers that have been
 *  registered with UMS then this can be set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetList)(const struct UMS_CDS_GetListParams *get_list_params,
                                         uint32_t *total_num_objs,
                                         uint32_t *actual_num_objs,
                                         UMS_CDS_LIST_HANDLE *list);

/** @brief Gets the corresponding object for an external container.
 *  @param[in] container_id_str - container id string for external container.
 *  @param[out] container_object - equiavalent container object.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_NO_SUCH_OBJECT
 *
 *
 * This can be a blocking function.
 *
 *  When UMS receives a Browse/Search etc. request it will first of all check
 *  that the referenced container is valid and will get details of the container
 *  from its registered container database. However, if the container is an
 *  external one then it will not have been registered with UMS and so UMS must
 *  invoke this callback in order to determine if it is a valid external container
 *  and to get the equivalent container object. Therefore UMS will always invoke
 *  this callback for any containers not found in its container database.
 *
 *  If the container is not valid then #UMS_CDS_CB_NO_SUCH_OBJECT should be
 *  returned.
 *
 *  If external containers are not being supported then this callback in
 *  #UMS_CDS_ContainerCbs can be set to NULL.
 *
 *  When UMS has finished using the object it will call #UMS_CDS_FreeObject.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetExtContainerObj)(const UMS_String container_id_str,
                                                    UMS_CDS_OBJECT_HANDLE *container_object);

/** @brief Gets the container update id for an external container.
 *  @param[in] container_id_str - container id string for external container.
 *  @param[out] update_id - container update id.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_NO_SUCH_OBJECT
 *
 *
 *  This can be a blocking function.
 *
 *  Before and after generating a Browse or Search response, UMS will examine the
 *  container update id to see if it has changed. If so it will regenerate the
 *  response. If the container being browsed is external then UMS will invoke
 *  this callback to get the container update id.
 *
 *  If the container is not valid for the container type associated with the
 *  callback then #UMS_CDS_CB_NO_SUCH_OBJECT should be returned.
 *
 *  If external containers are not being supported then this callback in
 *  #UMS_CDS_ContainerCbs can be set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetExtContUpdateId)(const UMS_String container_id_str,
                                                    uint32_t *update_id);

/** @brief Gets information about an external container.
 *  @param[in] container_object - external container object.
 *  @param[out] ext_cont_info - information about external container.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_NO_SUCH_OBJECT
 *
 *
 *  This can be a blocking function.
 *
 *  This is called by UMS to get information about an external container.
 *
 *  If the container is not valid then #UMS_CDS_CB_NO_SUCH_OBJECT should be
 *  returned.
 *
 *  If external containers are not being supported then this callback in
 *  #UMS_CDS_ContainerCbs can be set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetExtContainerInfo)(UMS_CDS_OBJECT_HANDLE container_object,
                                                     struct UMS_CDS_ExtContainerInfo *ext_cont_info);

/** @brief Gets an array of updated external containers.
 *  @param[out] ext_cont_updates - array of external container updates.
 *  @param[out] number_of_updates - number of elements (updates) in \p ext_cont_updates.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *
 *
 *  This can be a blocking function.
 *
 *  When there is a change to an external container the UMS client calls
 *  UMS_CDS_ContainerUpdate(). When the moderation period ends, UMS requests
 *  the list of updated external containers for this particular container type
 *  by invoking this callback.
 *  UMS will then call #UMS_CDS_FreeUpdatedExtConts when it has finished
 *  with the array to allow the UMS client to free any dynamically allocated
 *  memory.
 *
 *  If external containers are not being supported then this callback in
 *  #UMS_CDS_ContainerCbs can be set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetUpdatedExtConts)(
                       const struct UMS_CDS_ExtContainerUpdate **ext_cont_updates,
                       uint32_t *number_of_updates);

/** @brief Frees an array of updated external containers previously obtained via
 *  #UMS_CDS_GetUpdatedExtConts
 *  @param[in] cont_updates - array of container updates.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *
 *
 *  This can be a blocking function.
 *
 *  If external containers are not being supported or the array returned in
 *  UMS_CDS_GetUpdatedExtConts() is not using dynamically allocated memory
 *  then this callback in #UMS_CDS_ContainerCbs can be set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_FreeUpdatedExtConts)(
                       const struct UMS_CDS_ExtContainerUpdate *cont_updates);


/** @brief Frees external container info previously obtained via #UMS_CDS_GetExtContainerInfo.
 *  @param[in] ext_cont_info - external container info.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *  This can be a blocking function.
 *
 *
 *  If the UMS client dynamically allocates memory for the container id strings,
 *  priv etc. in \p ext_cont_info, then the client can free this memory when UMS
 *  invokes this callback.
 *
 *  This can be set to NULL in #UMS_CDS_ContainerCbs if dynamic memory is not used
 *  or external containers are not being supported.
 */
typedef SYSTEM_STATUS (*UMS_CDS_FreeExtContainerInfo)(const struct UMS_CDS_ExtContainerInfo *ext_cont_info);

/** @brief Frees a list of objects.
 *  @param[in] list_handle - list to be destroyed.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *
 *  This can be a blocking function.
 *
 *  This can be set to NULL if #UMS_CDS_LIST_HANDLE is not dynamically allocated
 *  or #UMS_CDS_GetList has been set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_FreeList)(UMS_CDS_LIST_HANDLE list_handle,
                                          void *priv);

/** @brief Gets the number of objects in the supplied list.
 *  @param[in] list_handle - list of objects to query.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @param[out] num_obj - number of objects in the list.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *  This can be a blocking function.
 *
 *  Can be set to NULL if #UMS_CDS_GetList has been set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetNumListObj)(UMS_CDS_LIST_HANDLE list_handle,
                                               void *priv,
                                               uint32_t *num_obj);

/** @brief Get the object at a given position in the list.
 *  @param[in] list_handle - identifies list.
 *  @param[in] object_index - index of required object.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @param[out] object - handle of object retrieved.
 *  @param[out] object_type - item type of returned object. Value obtained from the
 *                          call to UMS_CDS_RegisterItemType().
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *
 * This can be a blocking function.
 *
 *  Can be set to NULL if #UMS_CDS_GetList has been set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetListObject)(UMS_CDS_LIST_HANDLE list_handle,
                                               uint32_t object_index,
                                               void *priv,
                                               UMS_CDS_OBJECT_HANDLE *object,
                                               uint32_t *object_type);

/** @brief Frees an object previously obtained via #UMS_CDS_GetListObject.
 *  @param[in] object - object to free.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *  This can be a blocking function.
 *
 *  This can be set to NULL if #UMS_CDS_OBJECT_HANDLE is not dynamically allocated.
 *  Releases the resources used by the object and invalidates its handle.
 *
 *  Can be set to NULL if #UMS_CDS_GetList has been set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_FreeObject)(UMS_CDS_OBJECT_HANDLE object,
                                            void *priv);

/** @brief Callback to get the number of available properties for an object.
 *  @param [in] object - object to query.
 *  @param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  @param [out] num_props - number of properties.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *
 *  This can be a blocking function.
 *
 *  @note This callback is currently only used as part of the container update
 *  notification interface i.e. UMS_CDS_UpdateObjNotify() and is used to get the
 *  number of updated properties for a particular object.
 *
 *  Can be set to NULL if #UMS_CDS_GetList has been set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetNumObjProps)(UMS_CDS_OBJECT_HANDLE object,
                                                void *priv,
                                                uint32_t *num_props);

/** @brief Callback used to enumerate the available properties for an object.
 *  @param [in] object - object to query.
 *  @param [in] prop_index - index of required property.
 *  @param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  @param [out] ums_prop_id - UMS property id of requested property.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *
 *  This can be a blocking function.
 *
 *  @note This callback is currently only used as part of the container update
 *  notification interface i.e. UMS_CDS_UpdateObjNotify() and is used to get the
 *  UMS property id of an updated property. \p prop_index is in the range 0 to
 *  \p num_props returned by #UMS_CDS_GetNumObjProps.
 *
 *  Can be set to NULL if #UMS_CDS_GetList has been set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetObjProp)(UMS_CDS_OBJECT_HANDLE object,
                                            uint32_t prop_index,
                                            void *priv,
                                            uint32_t *ums_prop_id);

/** @brief Retrieve an object identified by a locator.
 *  @param[in] item_type - item type of requested object. Value returned from the
 *                         call to UMS_CDS_RegisterItemType().
 *  @param[in] locator - locator string
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @param[out] object - handle for object identified by locator.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *  @retval #UMS_CDS_CB_NO_SUCH_OBJECT
 *
 *
 *  This can be a blocking function.
 *
 *  This function is used to map a locator to the corresponding object.
 *  E.g. the locator could be an event id which would map to the corresponding
 *  event object in the SI database.
 *  If the object referenced by the locator does not exist then
 *  #UMS_CDS_CB_NO_SUCH_OBJECT should be returned.
 *
 *  @note UMS will destroy \p locator_handle.
 *
 *  Can be set to NULL if #UMS_CDS_GetList has been set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetLocatedObject)(uint32_t item_type,
                                                  const UMS_String locator,
                                                  void *priv,
                                                  UMS_CDS_OBJECT_HANDLE *object);

/** @brief Gets an item's refID.
 *  @param[in] object - object to get refID for
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @param[in]  buffer_length - length of buffer to write refCdsId into.
 *  @param[out] refCdsId - buffer to write referenced CDS object id into.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *
 *  This can be a blocking function.
 *
 *  This can be set to NULL if refIds are not used.
 *  When UMS is constructing a response and adding an item it calls this function
 *  to see if it has to add \@refID to an item i.e. a reference to another CDS
 *  object. If no \@refID is to be added then an empty string should be returned.
 *
 *  Can be set to NULL if #UMS_CDS_GetList has been set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetItemRefId)(UMS_CDS_OBJECT_HANDLE object,
                                              void *priv,
                                              uint32_t buffer_length,
                                              uint8_t *refCdsId_buffer);

/** @brief Gets an item's restricted flag.
 *  @param[in] object - object to get restricted flag for.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @param[out] restricted - true if the item can not be modified by a control point.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *  This can be a blocking function.
 *
 *  When UMS is constructing a response and adding an item it calls this function
 *  to get the value of \@restricted. \p restricted should be set to true if the
 *  item is not modifiable by a control point i.e. read only.
 *
 *  Can be set to NULL if #UMS_CDS_GetList has been set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetItemRestricted)(UMS_CDS_OBJECT_HANDLE object,
                                                   void *priv,
                                                   bool *restricted);

/** @brief Gets an item's locator in order to construct the item's CDS Id.
 *  @param[in] object - object to get locator of.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @param[in] buffer_length - length of buffer to write locator into.
 *  @param[out] locator_buffer - buffer to write locator into.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *
 *  This can be a blocking function.
 *
 *  When UMS is constructing a response and adding an item it calls this function
 *  to get the object's locator in order to construct the CDS id. The CDS id has
 *  the format prefix:locator. The prefix is the prefix specified in the call to
 *  UMS_CDS_RegisterContainer() and the locator is obtained via this function.
 *
 *  Can be set to NULL if #UMS_CDS_GetList has been set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_GetItemLocator)(UMS_CDS_OBJECT_HANDLE object,
                                                void *priv,
                                                uint32_t buffer_length,
                                                uint8_t *locator_buffer);

/** @brief Callback for deleting an item following a CDS DestroyObject action.
 *  @param[in] object - object to destroy.
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @param[in] secure_key_buffer - buffer containing binary secure key. Can be NULL.
 *  @param[in] secure_key_buffer_len - size of buffer containing binary secure key.
 *  @param[in] request_handle - UMS action request handle.
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *
 * This is a non blocking function.
 *
 * Can be set to NULL if DestroyObj action is not supported.
 * This is part of an asynchronous interface. After deleting the object
 * UMS_CDS_SendDestroyObjResp() should be called with \p request_handle.
 *
 * If the DestroyObject action is supplied with a \<SecureKey\> argument
 * (containing a hex encoded string) then \p secure_key_buffer will point to a
 * buffer containing the equivalent binary version of the secure key. The
 * buffer will not be valid when the callback terminates.
 *
 * If the DestroyObject action is not supplied with a \<SecureKey\> argument (or
 * there is an error with it) then \p secure_key_buffer will be set to NULL and
 * \p secure_key_buffer_len will be set to 0.
 *
 * This callback can be set to NULL if #UMS_CDS_GetList has been set to NULL.
 */
typedef SYSTEM_STATUS (*UMS_CDS_DestroyObj)(UMS_CDS_OBJECT_HANDLE object,
                                            void *priv,
                                            const uint8_t *secure_key_buffer,
                                            uint32_t secure_key_buffer_len,
                                            void *request_handle);

/** @brief Custom handler for CDS Id
 *  @param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  @param[in] item_type - item type of returned object. Value returned from the
 *                         call to UMS_CDS_RegisterItemType().
 *  @param[in] obj_id - object id (i.e. CDS Id with prefix removed).
 *  @param[in] payload - provided in call to UMS_CDS_DispatchToCdsIdHandler().
 *  @retval #UMS_CDS_CB_STATUS_OK
 *  @retval #UMS_CDS_CB_STATUS_FAILED
 *  @retval #UMS_CDS_CB_STATUS_INVALID_PARAM
 *
 *  This can be set to NULL if not required.
 *
 *  @note This will be called in the context of the UMS client i.e. during the
 *  UMS_CDS_DispatchToCdsIdHandler() call.
 */
typedef SYSTEM_STATUS (*UMS_CDS_HandleCdsId)(void *priv,
                                             uint32_t item_type,
                                             const UMS_String obj_id,
                                             void *payload);


/** @brief Callback for deleting a resource identified by the given resource URI
 *  @param[in] resource_uri - The URI of the resource to be deleted
 *  @param[in] request_handle - UMS action request handle.
 *  @return SSM_UPNP_SOAP_E_ACTION_SUCCESS - action to be handled.
 *  @return SSM_UPNP_SOAP_E_ACTION_FAILED- action can not be handled.
 *
 *  This can be set to NULL if not supported.
 */
typedef uint32_t (*UMS_CDS_DeleteResource)(const UMS_String resource_uri,
                                           void *request_handle);

/** @brief CDS callbacks associated with a container type.
 *
 *  See description of individual callback to see under what circumstances these
 *  can be set to NULL.
 **/
struct UMS_CDS_ContainerCbs
{
    UMS_CDS_ActionStart               browse_start_cb;
    UMS_CDS_ActionEnd                 browse_end_cb;
    UMS_CDS_ActionStart               search_start_cb;
    UMS_CDS_ActionEnd                 search_end_cb;
    UMS_CDS_UpdateObjStart            update_obj_start_cb;
    UMS_CDS_UpdateObjCommit           update_obj_commit_cb;
    UMS_CDS_IsDbAvailable             is_db_avail_cb;
    UMS_CDS_SortCriteriaToSortOrder   sort_criteria_to_sort_order_cb;
    UMS_CDS_FreeSortOrder             free_sort_order_cb;
    UMS_CDS_UpdateCDSFilter           update_cds_filter_cb;
    UMS_CDS_GetList                   get_list_cb;
    UMS_CDS_FreeList                  free_list_cb;
    UMS_CDS_GetNumListObj             get_num_list_obj_cb;
    UMS_CDS_GetListObject             get_list_object_cb;
    UMS_CDS_FreeObject                free_object_cb;
    UMS_CDS_GetNumObjProps            get_num_obj_props_cb;
    UMS_CDS_GetObjProp                get_obj_prop_cb;
    UMS_CDS_GetLocatedObject          get_located_object_cb;
    UMS_CDS_GetItemRefId              get_item_ref_id;
    UMS_CDS_GetItemRestricted         get_item_restricted_cb;
    UMS_CDS_GetItemLocator            get_item_locator_cb;
    UMS_CDS_GetExtContainerObj        get_ext_container_obj;
    UMS_CDS_GetExtContainerInfo       get_ext_container_info;
    UMS_CDS_FreeExtContainerInfo      free_ext_container_info;
    UMS_CDS_GetExtContUpdateId        get_ext_cont_update_id_cb;
    UMS_CDS_GetUpdatedExtConts        get_updated_ext_conts_cb;
    UMS_CDS_FreeUpdatedExtConts       free_updated_ext_conts_cb;
    UMS_CDS_DestroyObj                destroy_obj_cb;
    UMS_CDS_GetDefaultObjectFilter    get_default_obj_filter_cb;
    UMS_CDS_GetObjectFilter           get_obj_filter_cb;
    UMS_CDS_FreeObjectFilter          free_obj_filter_cb;
};

/** @brief CDS callbacks associated with an item type.
 *
 *  See description of individual callback to see under what circumstances these
 *  can be set to NULL.
 **/
struct UMS_CDS_ItemCbs
{
    UMS_CDS_HandleCdsId handle_cds_id_cb;
};

/** @brief Callbacks for optional CDS actions
 *
 *  See description of individual callback to see under what circumstances these
 *  can be set to NULL.
 **/
struct UMS_CDS_ActionCbs
{
   UMS_CDS_DeleteResource delete_resource_cb;
};

/** @brief Callback for obtaining buffer that contains the value of a State Variable.
 *  @param[in] priv - private data registered with UMS_CDS_RegisterStVar().
 *  @param[out] buffer - buffer containing formatted state variable.
 *  @post \p buffer must not be updated after returning from this callback.
 *
 *
 * This can be a blocking function.
 *
 * UMS will call UMS_CDS_FreeStVar() after it has finished using \p buffer.
 */
typedef void (*UMS_CDS_GetStVar)(void* priv, char **buffer);

/** @brief Callback for freeing buffer that contains a state variable.
 *  @param[in] priv - private data registered with UMS_CDS_RegisterStVar().
 *  @param[in] buffer - buffer containing formatted state variable.
 *
 *
 * This can be a blocking function.
 *
 * Frees State Variable buffer obtained via UMS_CDS_GetStVar().
 */
typedef void (*UMS_CDS_FreeStVar)(void* priv, char *buffer);

/** @brief Callback for updating a State Variable value.
 *
 *  @param[in] priv - private data registered with UMS_CDS_RegisterStVar().
 *  @param[in] system_update_id - System Update ID at time of change.
 *  @param[in] container_id - container ID associated with change (may be
 *             #UMS_CDS_INVALID_CONTAINER_ID if not applicable).
 *  @param[in] cont_update_id - Container Update ID that corresponds to change
 *             (0 if container_id == #UMS_CDS_INVALID_CONTAINER_ID).
 *  @param[in] st_var_priv - private data corresponding to update supplied via
 *             UMS_CDS_NotifyStVarUpdate().
 *
 *
 * This can be a blocking function.
 *
 *  State Variable updates are signalled to UMS by calling UMS_CDS_NotifySystemUpdate()
 *  and passing in data assocaited with that update as \p st_var_priv.
 *  UMS will then update the SystemUpdateID etc. and will then call this
 *  function with the updated SystemUpdateId and ContainerUpdateId. This allows
 *  the UMS client to atomically associate the update ids with the State Variable
 *  change. UMS will then invoke #UMS_CDS_GetStVar callback to get the updated value
 *  of the State Variable to pass to SSM.
 */
typedef void (*UMS_CDS_StVarUpdate) (void *priv,
                                     uint32_t system_update_id,
                                     uint32_t container_id,
                                     uint32_t cont_update_id,
                                     void *st_var_priv);

/** @brief Callback for vendor (proprietary) CDS action.
  * @param [in] action_request - request XML document.
  * @param [in] action_result - result XML document.
  * @param [in] priv - private data passed into UMS_CDS_RegisterVendorAction().
  * @param [in] request_handle - UMS action request handle.
  * @return SSM_UPNP_SOAP_E_ACTION_SUCCESS - action to be handled.
  * @return SSM_UPNP_SOAP_E_ACTION_FAILED- action can not be handled.
  *
  *
  * This is a non-blocking function.
  *
  * The client should parse the \p action_request and after carrying out the
  * action, add the result to \p action_result and then call
  * UMS_CDS_SendVendorActionResp() with \p request_handle and
  * \p action_result.
  * This function should return SSM_UPNP_SOAP_E_ACTION_SUCCESS unless there is
  * a problem with carrying out the action in which case SSM_UPNP_SOAP_E_ACTION_FAILED
  * should be returned and UMS_CDS_SendVendorActionResp() should not be called.
  */
typedef uint32_t (*UMS_CDS_VendorAction)(SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_result,
                                         void *priv,
                                         void *request_handle);

/** @} */

#ifdef __cplusplus
};
#endif

#endif /* UMS_CDS_CALLBACKS_H_ */

