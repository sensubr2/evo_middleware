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

#ifndef UMS_PROP_CONV_H_
#define UMS_PROP_CONV_H_


#include "system_common.h"
#include "ums_common.h"
#include "ums_common_priv.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_PROP_CONV Property Conversion
 * @ingroup UMS_COMMON
 *
 * UMS needs to be able to convert between the following representations of a
 * CDS / SRS property.
 *
 * - UPnP property name string
 * - Client property id
 * - UMS property id
 *
 * This module therefore supplies a set of helper functions that facilitates this
 * conversion.
 *
 * In the context of CDS the same property may be used in multiple, but not all
 * containers. Similarly SRS will have its own group of properties. Therefore
 * each property will belong to a Property Group (PG). For CDS there will be a PG
 * per container. So when adding properties, each property is registered first and
 * is assigned a UMS property id. PGs are then created and the relevant properties
 * added to them referenced by their UMS property id.
 *
 * When adding dependent properties, the parent (independent property) must be
 * added first, immediately followed by the children. This means that they will
 * have consecutive property ids which makes processing of the associated property
 * filter etc. easier.
 */

/** @addtogroup UMS_PROP_CONV
 * @{
 */

/* Forward declarations */
struct bit_array;

/** Property already registered */
#define UMS_STATUS_PROP_EXISTS                  \
    UMS_STATUS(UMS_STATUS_PROP_CONV | 1u, SEVERITY_SEVERE)

/** Returned when UMS property id is undefined */
#define UMS_PROP_UNDEFINED_ID   0xFFFFFFFFUL

/* Value for invalid property group id */
#define UMS_PROP_INVALID_PG_ID   0xFFFFFFFFUL

/** dc:title must be the first registered property so has an UMS prop id of 0 */
#define UMS_PROP_DC_TITLE_PROP_ID 0u

/** upnp:class must be the second registered property so has an UMS prop id of 1  */
#define UMS_PROP_UPNP_CLASS_PROP_ID 1u

/** Callback function for freeing the private data associated with a PG or property.
 * @note The function implementation must be synchronous.
 *
 * @param[in] priv - PG's private data to be freed.
 */
typedef void (*ums_prop_FreePriv)(void *priv);

/** @brief Initialises property conversion module.
 *  @retval #UMS_STATUS_OK - Initialisation succeeded.
 *  @retval #UMS_STATUS_FAILED - Initialisation failed.
 */
SYSTEM_STATUS UMS_PROP_Init(void);

/** @brief Terminates property conversion module.
 *  @retval #UMS_STATUS_OK - Termination succeeded.
 *  @retval #UMS_STATUS_FAILED - Termination failed.
 */
SYSTEM_STATUS UMS_PROP_Term(void);

/** @brief Register a UPnP property.
 *
 *  For independent properties \p upnp_prop_qattr is NULL.
 *  For dependent properties \p upnp_prop_qname and \p upnp_prop_qattr must be
 *  supplied.
 *  Dependent properties must be registered sequentially and immediately after
 *  their parent independent property.
 *  If the property has already been registered then #UMS_STATUS_PROP_EXISTS
 *  will be returned.
 *  The caller must check that \p upnp_prop_qname is not NULL.
 *
 *  @note This function stores references and not copies of \p upnp_prop_qname
 *        and \p upnp_prop_qattr.
 *
 *  @param[in] upnp_prop_qname - qualified UPnP property name e.g. dc:title.
 *  @param[in] upnp_prop_qattr - qualified attribute name.
 *  @param[in] cds_prop - true if this is a CDS property else false for SRS.
 *  @param[in] sortable - true if result can be sorted by this property.
 *  @param[in] searchable - true if a search can be performed using this property.
 *  @param[in] priv - client private data to be associated with property.
 *  @param[out] ums_prop_id - equivalent UMS property id
 *  @retval #UMS_STATUS_OK - Successfully registered property.
 *  @retval #UMS_STATUS_FAILED - Failed to register property.
 *  @retval #UMS_STATUS_PROP_EXISTS - Failed, property already registered.
 */
SYSTEM_STATUS UMS_PROP_RegisterProp(const UMS_String upnp_prop_qname,
                                    const UMS_String upnp_prop_qattr,
                                    bool cds_prop,
                                    bool sortable,
                                    bool searchable,
                                    void *priv,
                                    uint32_t *ums_prop_id);

/** @brief Get the number of registered UPnP properties.
 *  @retval The number of registered UPnP properties.
 */
uint32_t UMS_PROP_GetNumRegProps(void);

/** @brief Checks that the supplied UMS property id is valid.
 *
 *  @return true if UMS property id is valid else false.
 */
bool UMS_PROP_IsValidUmsPropId(uint32_t ums_prop_id);

/** @brief Get the maximum possible UMS property id.
 *  @retval Maximum UMS property id.
 */
uint32_t UMS_PROP_GetMaxUmsPropId(void);

/** @brief Get the maximum UMS property id of the registered properties.
 *  @retval Maximum registered UMS property id.*/
uint32_t UMS_PROP_GetMaxRegUmsPropId(void);

/** @brief Create a property group.
 *
 *  The creation of a property group allows a set of properties to be associated
 *  with one another e.g. a set of SRS properties, a CDS container set of properties.
 *
 *  Private data can be associated with the property group via \p priv and
 *  retrieved using UMS_PROP_PgGetPriv(). When UMS_PROP_Term() is called and
 *  all the property groups are freed or UMS_PROP_DestroyPG() is called to destroy
 *  a particular property group, \p free_pg_priv_cb will be called to allow
 *  the registered \p priv data to be freed. \p free_pg_priv_cb can be set to NULL
 *  if \p priv is not used or its contents are not dynamically allocated.
 *
 *  When UMS_PROP_AddPropToPG() is called to add a property to a property group
 *  private data for that property can be specified. When UMS_PROP_Term() is
 *  called and all the property groups are freed or UMS_PROP_DestroyPG() is
 *  called to destroy a particular property group, \p free_prop_priv_cb will be
 *  called for each property to allow the registered property private data to be
 *  freed. \p free_prop_priv_cb can be set to NULL if property private data is
 *  not used or its contents are not dynamically allocated.
 *
 *  @param[in] priv - private data associated with property group.
 *  @param[in] free_pg_priv_cb - callback function to free property group's private data.
 *  @param[in] free_prop_priv_cb - callback function to free property's private data.
 *  @param[out] pg_id - property group id
 *  @retval #UMS_STATUS_OK - Successfully created property group.
 *  @retval #UMS_STATUS_FAILED - Failed to create property group.
 */
SYSTEM_STATUS UMS_PROP_CreatePG(void *priv,
                                ums_prop_FreePriv free_pg_priv_cb,
                                ums_prop_FreePriv free_prop_priv_cb,
                                uint32_t *pg_id);

/** @brief Destroys a property group.
 *
 *  @param[in] pg_id - property group id
 *  @retval #UMS_STATUS_OK - Successfully destroyed property group.
 *  @retval #UMS_STATUS_INVALID_PARAMETER - Invalid property group id.
 */
SYSTEM_STATUS UMS_PROP_DestroyPG(uint32_t pg_id);

/** @brief Get the current maximum property group id.
 *
 *  @return Maximum property group id.
 */
uint32_t UMS_PROP_GetNumPgIds(void);

/** @brief Add a UMS property to a property group.
 *
 *  \p required property should be set to true if a property is always to be added
 *  to a response even if it is not specified in the action's (property) filter.
 *  For example, "upnp:programID" must always have the "type" attribute added to
 *  define the type of the programID.
 *
 *  When adding dependent properties, all dependent properties \b MUST be registered
 *  \b IMMEDIATELY after the parent property has been registered and \b CONSECUTIVELY.
 *
 *  If the property has already been registered then #UMS_STATUS_PROP_EXISTS
 *  will be returned.
 *
 *  @param[in] pg_id - property group to add property to.
 *  @param[in] ums_prop_id - UMS property to add.
 *  @param[in] required_property - true if this is a required property.
 *  @param[in] priv - client private data to be associated with property.
 *  @retval #UMS_STATUS_OK - Successfully added property to property group.
 *  @retval #UMS_STATUS_FAILED - Failed to add property to property group.
 *  @retval #UMS_STATUS_PROP_EXISTS - Failed, property already registered.
 */
SYSTEM_STATUS UMS_PROP_AddPropToPG(uint32_t pg_id,
                                   uint32_t ums_prop_id,
                                   bool required_property,
                                   void *priv);

/** @brief Convert a UMS property id to the equivalent UPnP property.
 *  @param[in] ums_prop_id - id of UMS property to convert.
 *  @param[out] prop_qname - equivalent qualified UPnP property name.
 *  @param[out] prop_qattr - equivalent qualified UPnP attribute name.
 *  @retval #UMS_STATUS_OK - Conversion successful.
 *  @retval #UMS_STATUS_FAILED - Conversion failed.
 */
SYSTEM_STATUS UMS_PROP_UmsPropToUpnp(uint32_t ums_prop_id,
                                     const UMS_String *prop_qname,
                                     const UMS_String *prop_qattr);

/** @brief Convert a UPnP property to the equivalent UMS property id.
 *  @param[in] upnp_prop - UPnP property to convert e.g. upnp:artist\@role
 *  @param[out] ums_prop_id - equivalent UMS property id.
 *  @retval #UMS_STATUS_OK - Conversion successful.
 *  @retval #UMS_STATUS_FAILED - Conversion failed.
 */
SYSTEM_STATUS UMS_PROP_UpnpToUmsProp(const UMS_String upnp_prop,
                                     uint32_t *ums_prop_id);

/** @brief Converts the supplied property private value to the corresponding
 *  ums property id.
 *
 *  @note This is for CDS registered properties only.
 *
 *  @param[in] prop_priv -
 *  @param[out] ums_prop_id - corresponding ums property id.
 *
 *  @retval #UMS_STATUS_OK - successfully converted to ums property id.
 *  @retval #UMS_STATUS_FAILED - private value not found.
 */
SYSTEM_STATUS UMS_PROP_CDSPrivPropToUmsProp(const void *prop_priv,
                                            uint32_t *ums_prop_id);

/** @brief Converts the supplied ums property id to the corresponding
 *  property private value.
 *
 *  @param[in] ums_prop_id - corresponding ums property id.
 *  @param[out] prop_priv - private value associated with a property.
 *
 *  @note This is for CDS registered properties only.
 *
 *  @retval #UMS_STATUS_OK - successfully converted to private value.
 *  @retval #UMS_STATUS_FAILED - ums property id not valid.
 */
SYSTEM_STATUS UMS_PROP_UmsPropToCDSPrivProp(uint32_t ums_prop_id,
                                            void **prop_priv);

/** @brief Checks that the supplied property group id is valid.
 *
 *  @return true if PG is valid else false.
 */
bool UMS_PROP_PgIsValidPg(uint32_t pg_id);

/** @brief Get the private data associated with the property group.
 *  @param[in] pg_id - property group id.
 *  @param[out] priv - private data associated with the property group.
 *  @retval #UMS_STATUS_OK - Successfully got private data.
 *  @retval #UMS_STATUS_INVALID_PARAMETER - Invalid property group.
 */
SYSTEM_STATUS UMS_PROP_PgGetPriv(uint32_t pg_id, void **priv);

/** @brief Get the maximum UMS property id of the specified property group.
 *  @param[in] pg_id - property group id.
 *  @retval Maximum UMS property id or #UMS_PROP_UNDEFINED_ID if \p pg_id is invalid.
 */
uint32_t UMS_PROP_PgGetMaxPropId(uint32_t pg_id);

/** @brief Checks if the specified property is a member of the property group.
 *  @param[in] pg_id - property group id.
 *  @param[in] ums_prop_id - property to check to see if it is a member of the PG.
 *  @param[out] is_pg_prop - true if member of PG else false.
 *  @retval #UMS_STATUS_OK - Success
 *  @retval #UMS_STATUS_INVALID_PARAMETER - \p pg_id is invalid.
 */
SYSTEM_STATUS UMS_PROP_PgIsPgProp(uint32_t pg_id,
                                  uint32_t ums_prop_id,
                                  bool *is_pg_prop);

/** @brief Get the parent UMS property id
 *
 * If \p ums_prop_id is a dependent property then the UMS property id of its
 * parent (independent) property will be returned.
 * If \p ums_prop_id is an independent property then this value will be returned
 * for \p parent_ums_prop_id.
 *
 *  @param[in] pg_id - property group id.
 *  @param[in] ums_prop_id - UMS property id.
 *  @param[out] parent_ums_prop_id - parent UMS property id.
 *  @retval #UMS_STATUS_OK - Successfully got parent property.
 *  @retval #UMS_STATUS_FAILED - Failed to get parent property.
 */
SYSTEM_STATUS UMS_PROP_PgGetParentProp(uint32_t pg_id,
                                       uint32_t ums_prop_id,
                                       uint32_t *parent_ums_prop_id);

/** @brief Checks whether the property is a parent (independent) property.
 *
 *  This function will return true for \p is_parent if the specified
 *  property is an independent property, irrespective of whether it does or
 *  does not have any dependent properties defined.
 *
 *  @param[in] pg_id - property group id.
 *  @param[in] ums_prop_id - UMS property id.
 *  @param[out] is_parent - true if this is a parent (independent) property.
 *  @retval #UMS_STATUS_OK - Successfully got parent state.
 *  @retval #UMS_STATUS_FAILED - Failed to get parent state.
 */
SYSTEM_STATUS UMS_PROP_PgIsParentProp(uint32_t pg_id,
                                      uint32_t ums_prop_id,
                                      bool *is_parent);

/** @brief Returns the child properties for the specified independent property.
 *
 *  If \p ums_prop_id refers to a dependent property then #UMS_STATUS_FAILED will
 *  be returned.
 *  If \p ums_prop_id refers to an independent property with no children then
 *  #UMS_STATUS_OK will be returned with \p first_child_pg_prop and
 *  \p last_child_pg_prop set to #UMS_PROP_UNDEFINED_ID.
 *
 *  @param[in] pg_id - property group id.
 *  @param[in] ums_prop_id - UMS property id.
 *  @param[out] first_child_prop - first child PG UMS property id.
 *  @param[out] last_child_prop - last child PG UMS property id.
 *  @retval #UMS_STATUS_OK - Successfully got child properties.
 *  @retval #UMS_STATUS_FAILED - Failed to get child properties.
 */
SYSTEM_STATUS UMS_PROP_PgGetChildProps(uint32_t pg_id,
                                       uint32_t ums_prop_id,
                                       uint32_t *first_child_prop,
                                       uint32_t *last_child_prop);

/** @brief Returns all the required properties for the specified property group.
 *
 *  This only includes the required independent properties. Required child
 *  properties can be obtained via UMS_PROP_PgGetChildReqProps().
 *
 *  @note The property conversion module keeps ownership of the array \p req_props
 *  so this must not be freed.
 *
 *  @param[in] pg_id - property group id.
 *  @param[out] required_props - bit array of required properties.
 *  @retval #UMS_STATUS_OK - Successfully got required properties.
 *  @retval #UMS_STATUS_FAILED - Failed to get required properties.
 */
SYSTEM_STATUS UMS_PROP_PgGetReqProps(uint32_t pg_id,
                                     const struct bit_array **required_props);


/** @brief Returns all the child required properties for the specified property.
 *
 *  If \p ums_prop_id refers to a dependent property then #UMS_STATUS_FAILED will
 *  be returned.
 *
 *  @note The property conversion module keeps ownership of the array
 *  \p required_props so this must not be freed.
 *
 *  @param[in] pg_id - property group id.
 *  @param[in] ums_prop_id - UMS property id.
 *  @param[out] required_props - bit array of required properties.
 *  @retval #UMS_STATUS_OK - Successfully got child required properties.
 *  @retval #UMS_STATUS_FAILED - Failed to get child required properties.
 */
SYSTEM_STATUS UMS_PROP_PgGetChildReqProps(uint32_t pg_id,
                                          uint32_t ums_prop_id,
                                          const struct bit_array **required_props);

/** @brief Returns the private data associated with the specified PG UMS property id.
 *
 *  @param[in] pg_id - property group id.
 *  @param[in] ums_prop_id - ums property id.
 *  @param[out] priv - property's private data.
 *  @retval #UMS_STATUS_OK - Successfully got private data.
 *  @retval #UMS_STATUS_FAILED - Failed to get private data.
 */
SYSTEM_STATUS UMS_PROP_PgGetPropPriv(uint32_t pg_id,
                                       uint32_t ums_prop_id,
                                       void **priv);

/** @brief Returns a bit array of the UMS property ids configured for the specified
 *  property group.
 *  @param[in] pg_id - property group id.
 *  @return Bit array of UMS properties configured for \p pg_id or NULL if error
 *  (\p pg_id is invalid or no properties)
 *
 */
const struct bit_array *UMS_PROP_PgGetUmsProps(uint32_t pg_id);

/** @brief Returns a bit array of the sortable properties.
 *
 *  @return Bit array of the sortable properties in terms of their UMS property id.
 */
const struct bit_array *UMS_PROP_GetSortableProps(void);

/** @brief Returns a bit array of the searchable properties.
 *
 *  @return Bit array of the searchable properties in terms of their UMS property id.
 */
const struct bit_array *UMS_PROP_GetSearchableProps(void);

/** @} */

/** @endcond */

#endif /* UMS_PROP_CONV_H_ */

