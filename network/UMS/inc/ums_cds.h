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

#ifndef UMS_CDS_H_
#define UMS_CDS_H_

#include <stdint.h>
#include <stdbool.h>

#include "system_common.h"
#include "systemutil_xml.h"

#include "ums_if_id.h"
#include "ums_common.h"
#include "ums_cds_callbacks.h"


/** @defgroup UMS_CDS CDS Interface
 *
 * This is the main CDS interface that is used to:
 *
 * - Initialise the CDS interface.
 * - Start/stop the CDS interface.
 * - Register the features supported by the CDS service.
 * - Register the containers types and item types that are to be supported.
 * - Register the supported independent and dependent properties for each
 *   container type and item type.
 * - Dynamically create and destroy instances of a container type.
 * - Register the UMS client callbacks that UMS will call to get the list of
 *   of objects to be exported, values of object properties etc.
 * - Register a proprietary state variable.
 * - Register a proprietary action.
 *
 * As well as supporting containers that are explicitly registered and
 * unregistered with UMS, UMS also supports external containers. External
 * containers are containers that are not registered with UMS and for which the
 * UMS client is responsible for maintaining the container ids. When a Browse,
 * Search etc. action is received, UMS will invoke callbacks in order to get
 * details of the external container.
 *
 * When containers are registered with UMS, UMS knows the complete container
 * hierarchy and so can respond to Browse requests without having the overhead
 * of calling back into the client.
 *
 * However, if a large number of containers are registered with UMS e.g. for
 * a media aggregator, then the memory overhead may not be acceptable and so
 * using external containers may be more appropriate. As the UMS client is
 * now responsible for maintaining the container information including the
 * hierarchy and container update ids, it could store that information on disk
 * for example.
 *
 * UMS can be built to include or exclude CDS. To include CDS in the build define
 * the UMS_PRJ_USE_CDS profiling option.
 *
 * CDS has the following related interfaces:
 *
 * - @ref UMS_CDS_CALLBACK
 * - @ref UMS_SCP
 * - @ref UMS_FMT
 *
 * @section Usage
 *
 * @subsection InitTerm Initialisation and Termination
 *
 * Before calls are made to any of the CDS methods, the interface must be initialised.
 * This must be after the UMS component has been initialised via UMS_Init().
 *
 * @code

 SYSTEM_STATUS status;

 ...

 status = UMS_CDS_Init();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }
 ...
 @endcode
 *
 *
 * UMS will then be ready for the configuration of the CDS service i.e.
 * register containers, properties etc. before starting the CDS service.
 *
 * Similarly when shutting down UMS, the CDS interface must be terminated
 * first before terminating UMS. The CDS service must have been stopped first
 * via UMS_CDS_StopService().
 *
 *@code
 SYSTEM_STATUS status;

 ...
 status = UMS_CDS_StopService();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }

 status = UMS_CDS_Term();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }
 ...
 @endcode
 *
 *
 * @subsection Config Configuration of CDS Service
 *
 * Before starting the CDS service it must be configured with the containers
 * and properties etc. that are to be exported.
 *
 * The relevant configuration interfaces are:
 *
 * - UMS_CDS_RegisterCDSProp()
 * - UMS_CDS_RegisterContainerType()
 * - UMS_CDS_RegisterContainerProp()
 * - UMS_CDS_RegisterContainer()
 * - UMS_CDS_RegisterItemType()
 * - UMS_CDS_RegisterItemProp()
 * - UMS_CDS_RegisterFeature()
 * - UMS_CDS_RegisterStVar()
 * - UMS_CDS_RegisterVendorAction()
 * - UMS_CDS_SetUpnpErrorText()
 *
 * First register all the properties you want to use.
 *
 * @code

// enum to define all properties we are using.
enum prop
{
    UPNP_ACTOR = 0,
    UPNP_ARTIST,
    UPNP_PROG_ID,
    UPNP_PROG_ID_TYPE,
    .
    .
};

// structure to hold details of property to register
struct prop_table_entry
{
    const UMS_String upnp_prop_qname;
    const UMS_String upnp_prop_qattr;
    bool sortable;
    bool searchable;
    bool multi_valued;
    uint32_t ums_prop_id;

};

// create table of properties to register
struct prop_table_entry prop_table[NUM_PROPS] =
{
    {"upnp:actor",     "",     false, true,  true,  UMS_CDS_UNDEFINED_PROP_ID}, // UPNP_ACTOR
    {"upnp:artist",    "",     true,  true,  true,  UMS_CDS_UNDEFINED_PROP_ID}, // UPNP_ARTIST
    {"upnp:programID", "",     true,  true,  false, UMS_CDS_UNDEFINED_PROP_ID}, // UPNP_PROG_ID
    {"upnp:programID", "type", false, false, false, UMS_CDS_UNDEFINED_PROP_ID}, // UPNP_PROG_ID_TYPE
    .
    .
};

// Now register all the properties
for (i = 0; i < NUM_PROPS; i++)
{
    status = UMS_CDS_RegisterCDSProp(prop_table[i].upnp_prop_qname,
                                     prop_table[i].upnp_prop_qattr,
                                     prop_table[i].multi_valued,
                                     prop_table[i].sortable,
                                     prop_table[i].searchable,
                                     &prop_table[i].ums_prop_id);
}

struct item_prop_table_entry
{
    // UPnP CDS property to register
    enum prop property;

    // is this a required property
    bool required;

    // Callbacks to read, write and delete property
    UMS_CDS_ReadPropVal read_prop_cb;
    UMS_CDS_WritePropVal write_prop_cb;
    UMS_CDS_DeletePropVal delete_prop_cb;

    // Property id we need to access property in our database
    uint32_t db_prop_id;
};

// Create table of properties per item that we want to register
const struct item_prop_table_entry item_1_prop_table[NUM_ITEM_1_PROPS] =
{
    {UPNP_ACTOR,        false, dbGetStrProp,  NULL,         NULL,         DB_ACTOR_ID},
    {UPNP_ARTIST,       false, dbGetStrProp,  dbSetStrProp, dbDelStrProp, DB_ARTIST_ID},
    {UPNP_PROG_ID,      false, dbGetUintProp, NULL,         NULL,         DB_PROG_ID},
    {UPNP_PROG_ID_TYPE, true,  dbGetStrProp,  NULL,         NULL,         DB_PROG_ID_TYPE},
    .
    .
};

struct UMS_CDS_PropertyCbs property_cbs;
struct UMS_CDS_ItemCbs item_cbs;

item_cbs.handle_cds_id_cb = NULL;

// Create a new item type
status = UMS_CDS_RegisterItemType("CHAN", &item_cbs, &tuner_item_type);

// Now register all the properties
for (i = 0; i < NUM_ITEM_1_PROPS; i++)
{
    uint32_t ums_prop_id;
    uint32_t prop_id;

    property_cbs.read_prop_cb = item_1_prop_table[i].read_prop_cb;
    property_cbs.write_prop_cb = item_1_prop_table[i].write_prop_cb;
    property_cbs.delete_prop_cb = item_1_prop_table[i].delete_prop_cb;

    // get our property id
    prop_id = item_1_prop_table[i].property;

    // get the UMS equivalent property id
    ums_prop_id = prop_table[prop_id].ums_prop_id;

    // For our private data we pass in a pointer to the appropriate table entry.
    // This means that when we get the callback to read the value for example,
    // we immediately have access to appropriate entry and therefore equivalent
    // database property id which we can then use to get the actual value.
    //
    status = UMS_CDS_RegisterItemProp(tuner_item_type,
                                      ums_prop_id,
                                      item_1_prop_table[i].required,
                                      &item_1_prop_table[i],
                                      &property_cbs);
}
@endcode
 *
 * An example of one of the read callback functions would be:
 *
@code

SYSTEM_STATUS dbGetUintProp(void *client_prop_id,
                            uint32_t instance,
                            UMS_CDS_OBJECT_HANDLE object,
                            void *priv,
                            uint8_t *prop_value_buffer,
                            uint32_t buffer_length)
{
    // client_prop_id carries our container property table entry
    const struct item_prop_table_entry *prop_entry =
                           (const struct item_prop_table_entry *)client_prop_id;

    // get our database object handle
    DB_OBJECT db_obj = (DB_OBJECT)object;

    // get our database property id for this property
    uint32_t db_prop_id = prop_entry->db_prop_id;

    //now read property from our database
    uint32_t prop_val = DB_ReadUint(db_prop_id);

    // now format it and return to UMS
    UMS_FMT_FormatUint32(prop_val, prop_value_buffer);

    return UMS_CDS_STATUS_OK;
}
@endcode
 *
 * Register all the container types and their properties.
 *
 * @code

status = UMS_CDS_RegisterContainerType(chan_cbs, &tuner_container_type);

// As for the item properties above there will be a similar table for
// container properties.

for (i = 0; i < NUM_CONT_1_PROPS; i++)
{
    uint32_t ums_prop_id;
    uint32_t prop_id;

    property_cbs.read_prop_cb = cont_1_prop_table[i].read_prop_cb;
    property_cbs.write_prop_cb = cont_1_prop_table[i].write_prop_cb;
    property_cbs.delete_prop_cb = cont_1_prop_table[i].delete_prop_cb;

    // get our property id
    prop_id = cont_1_prop_table[i].property;

    // get the UMS equivalent property id
    ums_prop_id = prop_table[prop_id].ums_prop_id;

    // For our private data we pass in a pointer to the appropriate table entry.
    // This means that when we get the callback to read the value for example,
    // we immediately have access to the appropriate entry and therefore equivalent
    // database property id which we can then use to get the actual value.
    //
    status = UMS_CDS_RegisterContainerProp(tuner_container_type,
                                           ums_prop_id,
                                           cont_1_prop_table[i].required,
                                           &item_1_prop_table[i],
                                           &property_cbs);
}
@endcode
 *
 * Instances of that container can then be created dynamically even if the CDS
 * service is running.
 *
 * @note The root container must be registered first.
 *
 * @code

struct UMS_CDS_Container cont;
uint32_t tuner_cont_id;

cont.container_type = tuner_container_type;
cont.parent_cont_id = UMS_CDS_ROOT_CONTAINER_ID;
cont.restricted = true;
cont.searchable = true;
cont.priv = &tuner_container_priv;

// Bind container to tuner item type so CDS object id will be "CHAN:XXXX"
cont.bind_item_type = tuner_item_type;


// Create instance of container type and allow UMS to allocate container id.
status = UMS_CDS_RegisterContainer(&cont,
                                   UMS_CDS_INVALID_CONTAINER_ID,
                                   &tuner_cont_id);


@endcode
*
* Any features, proprietary state variables and actions are then registered
* via UMS_CDS_RegisterFeature(), UMS_CDS_RegisterStVar() and
* UMS_CDS_RegisterVendorAction() respectively.
*
* If the client wants to return proprietary UPnP error codes or provide
* alternative text for an error code it can do the following.
*
@code

// register a propietary error code
#define NO_SPACE UMS_CDS_MAKE_UPNP_ERROR_CODE(950);

status = UMS_CDS_SetUpnpErrorText(NO_SPACE, "No more space");
.
.
.
// sometimes the client might want to return the same upnp error code but with
// different text depending on the scenario
#define NO_SPACE_DISK UMS_CDS_MAKE_ALT_UPNP_ERROR_CODE(1, 950);
#define NO_SPACE_USB  UMS_CDS_MAKE_ALT_UPNP_ERROR_CODE(2, 950);

status = UMS_CDS_SetUpnpErrorText(NO_SPACE_DISK, "No more space on disk");
status = UMS_CDS_SetUpnpErrorText(NO_SPACE_USB,  "No more space on USB");

@endcode
*
* Finally the CDS service can be started by calling UMS_CDS_StartService().
*/

#ifdef __cplusplus
extern "C" {
#endif

/** @addtogroup UMS_CDS
 * @{
 */

/** @brief Macro for constructing return status.
 *
 * \p status in the range 0 to 99 is used for CDS statuses.
 * \p status in the range 100 upwards is used for CDS callback statuses.
 */
#define UMS_CDS_STATUS(status, severity)                     \
    SYSTEM_MAKE_COMPONENT_STATUS(UMS_COMP_ID, UMS_MAKE_IF_ID(UMS_CDS_IF_ID), \
                                 (severity), (status))

/** @brief Generic success */
#define UMS_CDS_STATUS_OK UMS_CDS_STATUS(0u, SEVERITY_NONE)

/** @brief Generic failure, unknown reason. */
#define UMS_CDS_STATUS_FAILED UMS_CDS_STATUS(1u, SEVERITY_SEVERE)

/** @brief Invalid input parameter passed into API (null pointer, array index
 * out of range, size too large)
 */
#define UMS_CDS_STATUS_INVALID_PARAMETER UMS_CDS_STATUS(2u, SEVERITY_SEVERE)

/** @brief Not a required property. */
#define UMS_CDS_STATUS_NOT_REQ_PROP UMS_CDS_STATUS(3u, SEVERITY_SEVERE)

/** @brief Property already registered. */
#define UMS_CDS_STATUS_PROP_EXISTS UMS_CDS_STATUS(4u, SEVERITY_SEVERE)

/** @brief Required CDS properties i.e. dc:title and upnp:class have not been
 *  registered.
 */
#define UMS_CDS_STATUS_REQ_PROP_NOT_REG UMS_CDS_STATUS(5u, SEVERITY_SEVERE)

/** @brief Maximum string length of CDS id prefix.
  *  CDS id has format 'prefix:locator'. */
#define UMS_CDS_MAX_PREFIX_LEN              (7u)

/** @brief Maximum buffer length including null terminator of CDS id prefix. */
#define UMS_CDS_MAX_PREFIX_BUFSIZE          (UMS_CDS_MAX_PREFIX_LEN + 1u)

/** @brief Maximum string length of vendor action name. */
#define UMS_CDS_MAX_ACTION_NAME_LEN      (47u)

/** @brief Maximum buffer length including null terminator of vendor action name. */
#define UMS_CDS_MAX_ACTION_NAME_BUFSIZE  (UMS_CDS_MAX_ACTION_NAME_LEN + 1u)

/** @brief Maximum string length of state variable name. */
#define UMS_CDS_MAX_SV_NAME_LEN             (31u)

/** @brief Maximum buffer length including null terminator of state variable name. */
#define UMS_CDS_MAX_SV_NAME_BUFSIZE         (UMS_CDS_MAX_SV_NAME_LEN + 1u)

/** @brief Invalid container id, use with UMS_CDS_RegisterContainer() */
#define UMS_CDS_INVALID_CONTAINER_ID        (0xFFFFFFFEu)

/** @brief Root container id as specified by the CDS specification. */
#define UMS_CDS_ROOT_CONTAINER_ID (0u)

/** @brief UMS_CDS_RegisterCDSProp() returns a UMS property id and this defines
  * the undefined property id value. */
#define UMS_CDS_UNDEFINED_PROP_ID   (0xFFFFFFFFUL)

/** @brief Invalid container type */
#define UMS_CDS_INVALID_CONT_TYPE (0xFFFFFFFFUL)

/** @brief Invalid item type */
#define UMS_CDS_INVALID_ITEM_TYPE (0xFFFFFFFFUL)

/** @brief Macro to create a standard or proprietary UPnP error code.
 *
 *  This macro expects \p upnp_error_code to be uint32_t and
 *  returns a uint32_t for use with UMS_CDS_SetUpnpErrorText().
 */
#define UMS_CDS_MAKE_UPNP_ERROR_CODE(upnp_error_code) (upnp_error_code & 0xFFFUL)

/** @brief Macro to create UPnP error code for alternative error text.
 *
 *  A client may want to return different error text for the same UPnP error code
 *  in different scenarios.
 *  In this case a special UPnP error code must be constructed using this macro.
 *  \p upnp_error_code should be set to the error code whose error text is to have
 *  alternatives. For each alternative, \p alt_version should be set to a unique
 *  number > 0.
 *
 *  This macro expects \p alt_version and \p upnp_error_code to be uint32_t and
 *  returns a uint32_t for use with UMS_CDS_SetUpnpErrorText().
 */
#define UMS_CDS_MAKE_ALT_UPNP_ERROR_CODE(alt_version, upnp_error_code) \
            ((upnp_error_code & 0xFFFUL) | ((alt_version & 0xFFFFFUL) << 12))


/* @brief This structure contains the details of an external container being updated.
 * @note When querying an external container via the callbacks the priv value
 * specified below will be passed in.
 */
struct UMS_CDS_ExtContUpdate
{
    const UMS_String ext_cont_id_str; /**< external container id string */
    uint32_t update_id; /**< update id associated with this update */
    uint32_t container_type; /**< type of the external container */
    void  *priv; /**< client's private data associated with the external container */
};

/* @brief This structure provides details of a container that is being updated.
 * It can either reference
 *
 *   a container that has been registered with UMS (is_reg_container = true,
 *   reg_container_id = value returned by UMS_CDS_RegisterContainer).
 * OR
 *   an external container (is_reg_container = false, ext_cont_details
 *   contains details of the external container being updated).
 */
struct UMS_CDS_Update
{
    bool is_reg_container;
    union
    {
        uint32_t reg_container_id;
        struct UMS_CDS_ExtContUpdate ext_cont_details;
    }u;
};

/** @brief Structure for registering containers.
 *
 * If \p cont_id_str is NULL then the container id will be an integer number as
 * specified via UMS_CDS_RegisterContainer().
 * If \p cont_id_str is not NULL then the supplied string will be used as the
 * container id i.e. this member allows arbitrary container id strings to be specified.
 *
 * \p container_type is the value allocated via UMS_CDS_RegisterContainerType.
 * \p parent_cont_id should be set to #UMS_CDS_ROOT_CONTAINER_ID if its parent is
 * the root container. When registering the root container this should be set to
 * #UMS_CDS_INVALID_CONTAINER_ID.
 * \p priv allows private data to be registered per container which is then
 * returned in the callbacks. See #UMS_CDS_ContainerCbs for details of the callbacks.
 *
 * @note \p priv must uniquely identify the container, so that the UMS client
 * supplied callbacks functions can identify the container being referenced via
 * \p priv.
 *
 * As searching is only allowed on leaf containers i.e. containers only containing
 * items, \p searchable should only be set to true for leaf containers.
 *
 * If \p bound_item_type is not #UMS_CDS_INVALID_ITEM_TYPE then this means that
 * the specified item type is only associated i.e. bound to a single instance of
 * a container. i.e. objects of that type can only appear in a single container.
 * The CDS Object ID for items in a bound container is
 *
 * \<item prefix\> : \<locator id\>
 *
 * As the specified item type can only be used for a single container, the item
 * prefix uniquely identifies a container. e.g. the prefix BOOK is bound to the
 * bookings container. If UMS receives a Browse Metadata request for BOOK:1234
 * then it knows this refers to the bookings container and so can use the
 * appropriate callbacks.
 *
 * If \p bind_item_type is #UMS_CDS_INVALID_ITEM_TYPE then the container can hold
 * multiple types of object. The CDS Object Id has the format
 *
 * \<container id\> @ \<item prefix\> : \<locator id\>
 *
 * This is because if the item prefix is not associated with a single container
 * then when a Browse Metadata request is received, UMS will not be able to
 * determine the container id from the item prefix.
 */
struct UMS_CDS_Container
{
    UMS_String cont_id_str;   /**< arbitrary container id string */
    uint32_t container_type;  /**< indicates the type of the container. **/
    uint32_t parent_cont_id;  /**< the parent container for this container. **/
    uint32_t bound_item_type; /**< indicates whether this container is bound to an item type. **/
    void *priv;               /**< private data to be returned in the registered callbacks. **/
    bool restricted;          /**< indicates whether child items may be modified. **/
    bool searchable;          /**< indicates whether container is searchable. **/
};

/** @brief Structure for registering property access methods.
 *
 * Used by UMS_CDS_RegisterItemProp() and UMS_CDS_RegisterContainerProp.
 * \p read_prop_cb must always be specified. If the property is not multi-valued
 * then \p num_prop_inst_cb should be set to NULL.
 *
 * @note If a property can not be updated or deleted via an UpdateObject action
 * then \p write_prop_cb and \p delete_prop_val should be set to NULL as appropriate.
 */
struct UMS_CDS_PropertyCbs
{
    UMS_CDS_GetNumPropInst num_prop_inst_cb;
    UMS_CDS_ReadPropVal read_prop_cb; /*!< @brief Read property callback */
    UMS_CDS_WritePropVal write_prop_cb; /*!< @brief Write property callback */
    UMS_CDS_DeletePropVal delete_prop_val; /*!< @brief Delete property callback */
};

/** @brief Initialises the CDS server.
 *  @param[in] serv_desc_filename - CDS Service Description XML filename
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @pre UMS_Init() must have been called.
 *  @post CDS Server initialised and ready to be configured.
 *
 *  If proprietary CDS actions have been defined then \p serv_desc_filename
 *  must define the filename of the CDS service description XML file that
 *  contains the standard actions/state variables as well as the proprietary
 *  ones.
 *
 *  If no proprietary CDS actions/state variables have been defined then
 *  \p serv_desc_filename should be set to NULL to indicate that the default
 *  file should be used.
 */
SYSTEM_STATUS UMS_CDS_Init(const char *serv_desc_filename);

/** @brief Terminates the CDS server.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @pre CDS Service has been stopped by calling UMS_CDS_StopService().
 *  @post CDS Server terminated.
 */
SYSTEM_STATUS UMS_CDS_Term(void);

/** @brief Starts CDS server.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @pre CDS Service has been initialised and configured.
 *  @post CDS Server started and ready to receive requests.
 */
SYSTEM_STATUS UMS_CDS_StartService(void);

/** @brief Stops previously started CDS server.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @pre CDS Service has been started by calling UMS_CDS_StartService().
 *  @post CDS Server stopped.
 */
SYSTEM_STATUS UMS_CDS_StopService(void);


/** @brief Registers features to be included in the CDS Server Feature List.
 *  @param[in] name - feature name, e.g. "EPG", "TUNER" etc.
 *  @param[in] object_ids - CSV list of container object ids.
 *  @param[in] version - version number.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *  @pre Can only be called after UMS_CDS_Init() but before UMS_CDS_StartService().
 * See Appendix E, CDS features of the ContentDirectory:2 Service Template document.
 */
SYSTEM_STATUS UMS_CDS_RegisterFeature(const UMS_String name,
                                      const UMS_String object_ids,
                                      uint32_t version);

/** @brief Registers a CDS property with UMS.
 *  @param[in] upnp_prop_qname - fully qualified property name string e.g. dc:date.
 *  @param[in] upnp_prop_qattr - fully qualified property attribute string.
 *  @param[in] multi_valued - true if this is a multi-valued independent property.
 *  @param[in] sortable - true if the results can be sorted on this property.
 *  @param[in] searchable - true if searches can be performed using this property.
 *  @param[in] client_cds_prop_id - client property id for this CDS property.
 *  @param[out] ums_prop_id - equivalent UMS property id.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *  @retval #UMS_CDS_STATUS_NOT_REQ_PROP
 *  @pre Can only be called after UMS_CDS_Init() but before first call to
 *  UMS_CDS_StartService().
 *
 *
 * All CDS and proprietary properties must first be registered with this function.
 * An equivalent UMS property id is returned which should be used with
 * UMS_CDS_RegisterItemProp() and/or UMS_CDS_RegisterContainerProp() to register
 * the property for use with a particular item and/or container type. The same
 * property can be registered with multiple container/item types.
 *
 * Properties can therefore be thought of in two contexts :
 *
 * - at the CDS level, independent of which container it is used by.
 * - with respect to the specific container and items types that use that property.
 *
 * UMS therefore allows the UMS client to specify separate client property ids
 * (private data) for both contexts. This function takes the client CDS
 * property id via \p client_cds_prop_id.
 * The item/container specific client property id is supplied via
 * UMS_CDS_RegisterItemProp() and UMS_CDS_RegisterContainerProp() and will
 * typically contain the database specific property id.
 *
 * In order to help the UMS client to convert between the UMS and client
 * representations of a property, UMS provides the following helper functions:
 * UMS_CDS_CDSPropToUmsProp() and UMS_CDS_UmsPropToCDSProp().
 *
 * @note For these conversion functions to work correctly, a unique client
 * CDS property id must be supplied for each property.
 *
 * The two required CDS properties must be registered first. dc:title must be
 * registered first then upnp:class. #UMS_CDS_STATUS_NOT_REQ_PROP wil be
 * returned if this is not the case.
 *
 * Certain independent properties can be multi-valued e.g. res. So if a property
 * is multi-valued then \p multi_valued should be set to \p true. When UMS requests
 * the value of a multi-valued property it will supply an instance parameter in
 * order to identify the individual instances of a property.
 *
 * @note UMS does not take a copy of \p upnp_prop_qname and \p upnp_prop_qattr
 * so these strings must not be freed after this function has been called.
 *
 * An independent property will have \p upnp_prop_qattr set to NULL and will be
 * represented by a child XML element of an item. For example, if "upnp:channelNr"
 * is registered for an EPG container.
 *
 * @verbatim
   .
   .
   <item id="PROG:1234" parentID="0" restricted="0">
        <upnp:class>object.item.epgItem</upnp:class>
        <upnp:channelNr>101</upnp:channelNr>
   .
   .
   @endverbatim
 *
 * A proprietary property may be registered but must be part of the NDS namespace
 * and therefore have a "vx" prefix.
 *
 * For a dependent property \p upnp_prop_qattr will be != NULL.
 * A registered dependent property will be represented by an XML attribute of the
 * parent property in the response XML.
 * For example, if "type" is registered against "upnp:rating".
 *
 * @verbatim
   .
   .
   <item id="PROG:1234" parentID="0" restricted="0">
        <upnp:class>object.item.epgItem</upnp:class>
        <upnp:rating type="xyz">10</upnp:ratingr>
   .
   .
   @endverbatim
 *
 * @note All dependent properties \b MUST be registered \b IMMEDIATELY after the
 * parent property has been registered and \b CONSECUTIVELY.
 *
 * The \p sort and \p search parameters are used by UMS to decide whether a
 * search or sort can be performed on the property and also to generate the
 * response to \e GetSearchCapabilities and \e GetSortCapabilities actions.
 *
 *  If the property has already been registered then the existing UMS property id
 *  will be returned.
 */
SYSTEM_STATUS UMS_CDS_RegisterCDSProp(const UMS_String upnp_prop_qname,
                                      const UMS_String upnp_prop_qattr,
                                      bool multi_valued,
                                      bool sortable,
                                      bool searchable,
                                      void *client_cds_prop_id,
                                      uint32_t *ums_prop_id);

/** @brief Creates a container type.
 *  @param[in] container_cbs - UMS callbacks associated with the container type.
 *  @param[out] container_type - allocated container type handle.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @pre Can only be called after UMS_CDS_Init().
 *
 *  A project may want to create multiple containers of the same type e.g.
 *  multiple album containers. The containers themselves will have the same set
 *  of properties and therefore can be considered to be of the same type. This
 *  API is used to create a container type and then UMS_CDS_RegisterContainerProp()
 *  is used to define the properties for that type.
 *
 *  @note Container properties refers to the metadata of the container object
 *        itself and not to the properties of the items that it contains.
 *
 *  Typically all the objects exported for instances of a particular container type
 *  will be obtained from the same source, therefore \p container_cbs defines the
 *  set of callbacks that UMS will invoke in order to get information about the
 *  container and its contents. See #UMS_CDS_ContainerCbs for details of how
 *  this should be populated.
 */
SYSTEM_STATUS UMS_CDS_RegisterContainerType(
                               const struct UMS_CDS_ContainerCbs *container_cbs,
                               uint32_t *container_type);

/** @brief Registers a property for a container type.
 *  @param[in] container_type - container type handle returned by UMS_CDS_RegisterContainerType()
 *  @param[in] ums_prop_id - identifies property to be registered.
 *  @param[in] required_property - true if this dependent property should always be added to the item.
 *  @param[in] client_prop_id - used to identify registered property in #UMS_CDS_PropertyCbs.
 *  @param[in] property_cbs - callbacks that should be used by UMS to read, write
 *             and delete a property.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *  @retval #UMS_CDS_STATUS_PROP_EXISTS
 *  @pre Can only be called after UMS_CDS_Init() and after property has been
 *  registered with UMS_CDS_RegisterCDSProp().
 *
 *
 * This function is used to define which registered CDS properties are valid
 * as independent properties for the specified container type.
 *
 * @note UMS will automatically add the following dependent properties
 *       \@id, \@parentID, \@restricted, \@searchable, \@childCount.
 *
 * The two required CDS properties must be registered first. dc:title must be
 * registered first then upnp:class. \p required_property must be set to
 * true in both cases. #UMS_CDS_STATUS_NOT_REQ_PROP will be
 * returned if this is not the case. They must both have the #UMS_CDS_ReadPropVal
 * callback defined.
 *
 * \p required property should be set to true if a property is always to be added
 * even if it is not specified in the action's (property) filter.
 * If the property is an independent property and \p required_property is true
 * then it will always be added.
 * If the property is a dependent property and \p required_property is true
 * then it will be added only if the parent independent property has been added.
 * e.g. if upnp:searchClass\@name has been registered as required it will only be
 * added to the response if upnp:searchClass has been specified in the filter.
 *
 * The client should supply a \p client_prop_id which will be passed back to the
 * client in the \p property_cbs callbacks and enables the client to uniquely
 * identify a registered property. E.g. the client may have a table containing
 * all the properties it registers for a particular table so \p client_prop_id
 * could directly reference its entry in the table. This parameter cannot be NULL.
 *
 * @note All dependent properties \b MUST be registered \b IMMEDIATELY after the
 * parent property has been registered and \b CONSECUTIVELY.
 *
 * If the property has already been registered then #UMS_CDS_STATUS_PROP_EXISTS
 * will be returned.
 *
 * UMS also provides the following helper functions to convert between UMS property
 * id and client property id: UMS_CDS_ContPropToUmsProp() and UMS_CDS_UmsPropToContProp().
 *
 * @note For these conversion functions to work correctly, a unique client
 * property id must be supplied for each property.
 */
SYSTEM_STATUS UMS_CDS_RegisterContainerProp(uint32_t container_type,
                                            uint32_t ums_prop_id,
                                            bool required_property,
                                            void *client_prop_id,
                                            const struct UMS_CDS_PropertyCbs *property_cbs);

/** @brief Creates an instance of a container type to be exported via CDS.
 *  @param[in] cont - structure of container information that is to be registered.
 *  @param[in] req_cont_id - requested numerical container ID (without prefix).
 *             May be set to #UMS_CDS_INVALID_CONTAINER_ID for dynamic ID allocation.
 *  @param[out] alloc_cont_id - allocated numerical container ID (without prefix).
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *  @pre Can only be called after UMS_CDS_Init().
 *
 * @note This is a blocking function.
 *
 * This function creates an instance of a container type. The required CDS
 * properties dc:title and upnp:class must have been registered for \p container_type
 * otherwise #UMS_CDS_STATUS_REQ_PROP_NOT_REG will be returned. Container
 * instances can be created without stopping the CDS service. SystemUpdateID will
 * be updated.
 *
 * The client can either supply an explicit container id string to use or
 * it can allow UMS to allocate an integer number for the container id.
 *
 * When using an explicit container id string, the \p cont_id_str of \p cont
 * should be set to the string to use and the \p req_cont_id parameter should be
 * set to #UMS_CDS_INVALID_CONTAINER_ID apart from the case where the root
 * container is being registered with an explicit container id string. In which
 * case it should be set to #UMS_CDS_ROOT_CONTAINER_ID. UMS will still allocate a
 * container id (\p alloc_cont_id) but this is just so that the container can
 * be referenced in other APIs.
 *
 * If the \p cont_id_str of \p cont is set to NULL then the container id will be
 * an integer number set as follows.
 * UMS supports static and dynamic container ID allocation, through
 * the \p req_cont_id parameter. If \p req_cont_id is #UMS_CDS_INVALID_CONTAINER_ID
 * then a container ID will be dynamically allocated. If a static ID is requested that
 * is currently assigned to another container then one will be dynamically assigned.
 * It is the responsibility of the caller to check the ID assigned.
 *
 * For dynamic container id allocation, UMS uses an incrementing value i.e. if a
 * container is unregistered then it will not immediately reuse this id. This is
 * to reduce the chances of a client incorrectly referencing an old container
 * whose id has now been assigned to another container.
 *
 * @note The root container must be the first registered container with
 * \p req_cont_id set to #UMS_CDS_ROOT_CONTAINER_ID and the parent_cont_id member
 * in \p cont set to UMS_CDS_INVALID_CONTAINER_ID.
 */
SYSTEM_STATUS UMS_CDS_RegisterContainer(const struct UMS_CDS_Container *cont,
                                        uint32_t req_cont_id,
                                        uint32_t *alloc_cont_id);

/** @brief Destroys an instance of a container type.
 *  @param[in] container_id - container to destroy.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *  @pre Can only be called after UMS_CDS_Init().
 *
 *
 * @note This is a blocking function.
 *
 * This function destroys a container instance. This can occur while the the CDS
 * service is running. SystemUpdateID will be updated.
 *
 * @note The caller is responsible for freeing the private data associated with
 * the container that was provided in the UMS_CDS_RegisterContainer() call.
 */
SYSTEM_STATUS UMS_CDS_UnregisterContainer(uint32_t container_id);

/** @brief Creates an item type.
 *  @param[in] item_prefix - prefix to be used for item in CDS Object ID.
 *  @param[in] item_cbs - UMS callbacks associated with the item type.
 *  @param[out] item_type - allocated item type handle.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @pre Can only be called after UMS_CDS_Init().
 *
 *  A container can hold multiple types of object. This API is used to create an
 *  item type. The properties associated with the item type are then defined using
 *  UMS_CDS_RegisterItemProp(). UMS dynamically determines what types of object
 *  a container holds when it calls the #UMS_CDS_GetListObject callback as this
 *  also returns the object's item type.
 *
 *  The \p item_prefix is used in the CDS Object ID in order to identify the
 *  item type. See the description for #UMS_CDS_Container for details of the
 *  format of the CDS Object ID.
 *
 *  \p item_cbs contains the callbacks associated with an item.
 */
SYSTEM_STATUS UMS_CDS_RegisterItemType(const UMS_String item_prefix,
                                       const struct UMS_CDS_ItemCbs *item_cbs,
                                       uint32_t *item_type);

/** @brief Registers a property for an item type.
 *  @param[in] item_type - identifies an item type created via UMS_CDS_RegisterItemType().
 *  @param[in] ums_prop_id - identifies property to be registered.
 *  @param[in] required_property - true if this dependent property should always be added to the item.
 *  @param[in] client_prop_id - used to identify registered property in #UMS_CDS_PropertyCbs.
 *  @param[in] property_cbs - callbacks that should be used by UMS to read, write
 *             and delete a property.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *  @retval #UMS_CDS_STATUS_PROP_EXISTS
 *  @pre Can only be called after UMS_CDS_Init() and after property has been
 *  registered with UMS_CDS_RegisterCDSProp().
 *
 *
 * This function is used to define which registered CDS properties are valid
 * for the specified item type.
 *
 * The two required CDS properties must be registered first. dc:title must be
 * registered first then upnp:class. \p required_property must be set to
 * true in both cases. #UMS_CDS_STATUS_NOT_REQ_PROP wil be
 * returned if this is not the case. They must both have the #UMS_CDS_ReadPropVal
 * callback defined.
 *
 * \p required property should be set to true if a property is always to be added
 * even if it is not specified in the action's (property) filter.
 * For example, "upnp:programID" must always have the "type" attribute added to
 * define the type of the programID.
 * If the property is an independent property and \p required_property is true
 * then it will always be added.
 * If the property is a dependent property and \p required_property is true
 * then it will be added only if the parent independent property has been added.
 * e.g. if upnp:programID\@type has been registered as required it will only be
 * added to the response if upnp:programID has been added.
 *
 * The client should supply a \p client_prop_id which will be passed back to the
 * client in the \p property_cbs callbacks and enables the client to uniquely
 * identify a registered property. E.g. the client may have a table containing
 * all the properties it registers for a particular table so \p client_prop_id
 * could directly reference its entry in the table. This parameter cannot be NULL.
 *
 * @note All dependent properties \b MUST be registered \b IMMEDIATELY after the
 * parent property has been registered and \b CONSECUTIVELY.
 *
 * If the property has already been registered then #UMS_CDS_STATUS_PROP_EXISTS
 * will be returned.
 *
 * UMS also provides the following helper functions to convert between UMS property
 * is and client property id: UMS_CDS_ItemPropToUmsProp() and UMS_CDS_UmsPropToItemProp().
 *
 * @note For these conversion functions to work correctly, a unique client
 * property id must be supplied for each property.
 */
SYSTEM_STATUS UMS_CDS_RegisterItemProp(uint32_t item_type,
                                       uint32_t ums_prop_id,
                                       bool required_property,
                                       void *client_prop_id,
                                       const struct UMS_CDS_PropertyCbs *property_cbs);

/*  The following are property helper functions which can be used by the UMS
 *  client to convert a UMS property id to the equivalent client property id and
 *  vice versa.
 *
 *  The client CDS property id refers to the client property id specified in
 *  the call to UMS_CDS_RegisterCDSProp().
 *
 *  The client property id refers to the client property id specified in the call
 *  to UMS_CDS_RegisterContainerProp() or UMS_CDS_RegisterItemProp(). i.e. the
 *  same CDS property can be assigned to multiple item/container types, however,
 *  it can have a different client property id in the context of each item/container
 *  type. Typically this will be the database property id.
 */

/** @brief Converts client CDS property id to the equivalent UMS property id.
 *  @param[in] client_cds_prop_id - client CDS property id.
 *  @param[out] ums_prop_id - equivalent UMS property id.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *  If \p client_cds_prop_id is not found then #UMS_CDS_STATUS_INVALID_PARAMETER
 *  will be returned.
 */
SYSTEM_STATUS UMS_CDS_CDSPropToUmsProp(const void *client_cds_prop_id,
                                       uint32_t *ums_prop_id);

/** @brief Converts a client's property id for a specific container type to the
 *  equivalent UMS property id.
 *  @param[in] container_type - container type that this client property is
 *                              associated with.
 *  @param[in] client_prop_id - container type specific client property id.
 *  @param[out] ums_prop_id - equivalent UMS property id.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *  If \p client_prop_id is not found or \p container_type is invalid then
 *  #UMS_CDS_STATUS_INVALID_PARAMETER will be returned.
 */
SYSTEM_STATUS UMS_CDS_ContPropToUmsProp(uint32_t container_type,
                                        const void *client_prop_id,
                                        uint32_t *ums_prop_id);

/** @brief Converts a client's property id for a specific item type to the
 *  equivalent UMS property id.
 *  @param[in] item_type - item type that this client property is associated with.
 *  @param[in] client_prop_id - item type specific client property id.
 *  @param[out] ums_prop_id - equivalent UMS property id.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *  If \p client_prop_id is not found or \p item_type is invalid then
 *  #UMS_CDS_STATUS_INVALID_PARAMETER will be returned.
 */
SYSTEM_STATUS UMS_CDS_ItemPropToUmsProp(uint32_t item_type,
                                        const void *client_prop_id,
                                        uint32_t *ums_prop_id);

/** @brief Converts UMS property id to the equivalent client CDS property id.
 *  @param[in] ums_prop_id - UMS property id.
 *  @param[out] client_cds_prop_id - equivalent client CDS property id.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *  If \p ums_prop_id is not valid then #UMS_CDS_STATUS_INVALID_PARAMETER
 *  will be returned.
 */
SYSTEM_STATUS UMS_CDS_UmsPropToCDSProp(uint32_t ums_prop_id,
                                       void **client_cds_prop_id);

/** @brief Converts UMS property id to the equivalent client's property id for a
 *  specific container type.
 *  @param[in] container_type - container type that this client property is
 *                              associated with.
 *  @param[in] ums_prop_id - UMS property id.
 *  @param[out] client_prop_id - equivalent container type specific client property id.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *  If \p ums_prop_id is invalid or \p container_type is invalid then
 *  #UMS_CDS_STATUS_INVALID_PARAMETER will be returned.
 */
SYSTEM_STATUS UMS_CDS_UmsPropToContProp(uint32_t container_type,
                                        uint32_t ums_prop_id,
                                        void **client_prop_id);

/** @brief Converts UMS property id to the equivalent client's property id for a
 *  specific item type.
 *  @param[in] item_type - item type that this client property is associated with.
 *  @param[in] ums_prop_id - UMS property id.
 *  @param[out] client_prop_id - equivalent item type specific client property id.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *  If \p ums_prop_id is invalid or \p item_type is invalid then
 *  #UMS_CDS_STATUS_INVALID_PARAMETER will be returned.
 */
SYSTEM_STATUS UMS_CDS_UmsPropToItemProp(uint32_t item_type,
                                        uint32_t ums_prop_id,
                                        void **client_prop_id);

/** @brief Creates a CDS Object ID string to be used with the @refID property.
 *  @param[in] reg_cont_id - registered_container id.
 *  @param[in] ext_cont_id_str - external_container id string.
 *  @param[in] item_type - type of CDS object created via UMS_CDS_RegisterItemType().
 *  @param[in] locator_id - object's locator id.
 *  @param[out] cds_obj_id - CDS object id
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *  When UMS invokes the UMS_CDS_GetItemRefId() callback, this function should be
 *  called to create the CDS Object ID string. Once the refId string has been
 *  copied into the UMS supplied buffer, it should be freed by calling
 *  UMS_CDS_FreeCdsObjId().
 *
 *  If the object is in a registered container then \p reg_cont_id should be set
 *  to the value returned by UMS_CDS_Register_Container() and \p ext_cont_id_str
 *  set to NULL.
 *
 *  If the object is in an external container then \p reg_cont_id should be set
 *  to #UMS_CDS_INVALID_CONTAINER_ID and \p ext_cont_id_str set to the external
 *  container id string.
 */
SYSTEM_STATUS UMS_CDS_CreateCdsObjId(uint32_t reg_cont_id,
                                     const UMS_String ext_cont_id_str,
                                     uint32_t item_type,
                                     const UMS_String locator_id,
                                     UMS_String *cds_obj_id);

/** @brief Frees a CDS Object ID string created via UMS_CDS_CreateCdsObjId().
 *  @param[in] cds_obj_id - CDS Object ID string created via UMS_CDS_CreateCdsObjId().
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 */
SYSTEM_STATUS UMS_CDS_FreeCdsObjId( UMS_String cds_obj_id);

/** @brief Sets the error text for a CDS UPnP error code.
 *  @param[in] upnp_error_code - may be standard or proprietary.
 *  @param[in] upnp_error_text - corresponding text. Recommended < 256 characters.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *  @pre Can only be called after UMS_CDS_Init() but before first call to
 *  UMS_CDS_StartService().
 *
 *
 *  UMS CDS supports UPnP error codes 401 to 404, 501, 701 to 706 , 708 to  720
 *  and the corresponding text as per the specs. If the client returns additional
 *  error codes for example via UMS_CDS_SendVendorActionResp() then it
 *  must register the error code and the corresponding error text.
 *
 *  If the client wishes to register additional error codes (standard ones not
 *  currently supported by UMS or proprietary ones) then this interface should
 *  be used and \p upnp_error_code constructed using #UMS_CDS_MAKE_UPNP_ERROR_CODE.
 *
 *  In some scenarios a client may want to return the same UPnP error code for
 *  each scenario but have different error text. In this case \p upnp_error_code
 *  should be constructed using #UMS_CDS_MAKE_ALT_UPNP_ERROR_CODE for each alternative
 *  and this function then called to supply the text for each alternative.
 */
SYSTEM_STATUS UMS_CDS_SetUpnpErrorText(uint32_t upnp_error_code,
                                       const UMS_String upnp_error_text);

/** @brief Registers a proprietary state variable.
 *  @param[in] st_var_name - state variable name.
 *  @param[in] priv - private data to be returned in callbacks.
 *  @param[in] get_cb - callback function to get variable value.
 *  @param[in] free_cb - callback function to free variable (may be NULL).
 *  @param[in] update_cb - callback function to update state variable.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *
 *  Proprietary state variables should be registered using this function,
 *  along with three callback functions.
 *  The maximum state variable name length is #UMS_CDS_MAX_SV_NAME_LEN. All
 *  proprietary state variable names MUST begin with X_NDS_ i.e X_NDS_<st var name>
 *
 *  When the value of the state variable is to be updated the client must
 *  notify UMS by calling UMS_CDS_NotifySystemUpdate(). UMS will then call
 *  \p update_cb with the updated SystemUpdateID and if appropriate, the
 *  ContainerUpdateID. The client should then update its internal copy of the state
 *  variable, possibly using the supplied update ids to tag the change. After the
 *  event moderation period has expired, UMS will call \p get_cb in order to get
 *  a buffer containing the updated value of the variable and will pass it to SSM.
 *  Finally it will call \p free_cb to free the client supplied buffer containing
 *  the updated state variable value. If the client is not using dynamically
 *  allocated memory then \p free_cb can be set to NULL.
 *
 *  @note The \p priv data registered here is returned in the \p get_cb, \p free_cb
 *  and \p update_cb callbacks and is different to that registered with
 *  UMS_CDS_RegisterContainer().
 */
SYSTEM_STATUS UMS_CDS_RegisterVendorStVar(const char *st_var_name,
                                          void *priv,
                                          UMS_CDS_GetStVar get_cb,
                                          UMS_CDS_FreeStVar free_cb,
                                          UMS_CDS_StVarUpdate update_cb);


/** @brief Informs UMS of a change to the CDS system.
 *
 *
 * This is called by the UMS client when there is a change of state in the CDS
 * system. This results in the SystemUpdateID being incremented and evented.
 */
void UMS_CDS_SystemUpdate(void);

/** @brief Informs UMS of an update to a registered or external container.
 *  @param[in] container_id - for registered containers this is the container
 *             number returned by UMS_CDS_RegisterContainer(), for external
 *             containers this should be set to #UMS_CDS_INVALID_CONTAINER_ID.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *
 *
 * This can be called to inform UMS of a change to a container resulting
 * in a change to the ContainerUpdateIDs state variable.
 *
 * For registered containers, it should be called with the container id that was
 * returned by UMS_CDS_RegisterContainer().
 *
 * For changes to external containers this should be called with container_id
 * set to #UMS_CDS_INVALID_CONTAINER_ID. It is the responsibility of the UMS
 * client to maintain and increment a container update id for each external container.
 * Following the moderation period, UMS will invoke the UMS_CDS_GetUpdatedContainers()
 * callback in order to get a list of the updated containers and their associated
 * container update ids.
 *
 * SystemUpdateID is always incremented.
 */
SYSTEM_STATUS UMS_CDS_ContainerUpdate(uint32_t container_id);

/** @brief Informs UMS of an update to a vendor state variable.
 *  @param[in] container_id - container number returned by
 *              UMS_CDS_RegisterContainer() (may be #UMS_CDS_INVALID_CONTAINER_ID
 *              if not applicable).
 *  @param[in] st_var_name - Vendor state variable name associated with change
 *             (it should match a variable previously registered with #UMS_CDS_RegisterVendorStVar).
 *  @param[in] st_var_priv - Optional private data handle relating to state
 *              variable change (may be NULL).
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *
 * This can be called to inform UMS of a change to a vendor state variable
 * registered via UMS_CDS_RegisterVendorStVar().
 *
 * This should be called with the appropriate container id and \p st_var_name
 * set to the registered vendor state variable name.
 *
 * If the update is associated with a container, then \p container_id should be
 * set to the appropriate value returned by UMS_CDS_RegisterContainer(). The
 * container update id will also be incremented.
 *
 * If the update is not associated with a container then \p container_id should
 * be set to #UMS_CDS_INVALID_CONTAINER_ID.
 *
 * If the update is associated with an external container then \p container_id
 * should be set to #UMS_CDS_INVALID_CONTAINER_ID and if the container id and
 * update id are required then the client should place these within \p st_var_priv.
 *
 * SystemUpdateID is always incremented.
 *
 * For vendor state variable updates, the update function registered with
 * UMS_CDS_RegisterVendorStVar() will be called by UMS passing in \p st_var_priv and
 * the updated container and system update ids for the UMS client to update its
 * copy of the state variable. UMS will ensure that state variables are evented
 * at the appropriate rate and will request the updated value of the variable via
 * the get function registered with UMS_CDS_RegisterVendorStVar() when it is time
 * to event the variable.
 */
SYSTEM_STATUS UMS_CDS_VendorStVarUpdate(uint32_t container_id,
                                        const char *st_var_name,
                                        void *st_var_priv);

/** @brief Informs UMS of the result of a DestroyObject action.
 *  @param[in] request_handle - supplied in call to UMS_CDS_DestroyObj() callback.
 *  @param[in] upnp_error_code - upnp error code for destroy object response.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 */
SYSTEM_STATUS UMS_CDS_SendDestroyObjResp(void *request_handle,
                                         uint32_t upnp_error_code);

/** @brief Registers an asynchronous proprietary action.
 *  @param [in] action_name - proprietary action name.
 *  @param [in] priv - private data to be supplied in UMS_CDS_ProprietaryAction() callback.
 *  @param [in] action_cb - callback to handle proprietary action.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *
 *  The proprietary action name must begin with "X_".
 *  The maximum action name string length is #UMS_CDS_MAX_ACTION_NAME_LEN.
 *  When the proprietary action is received, UMS will invoke \p action_cb
 *  callback passing in \p priv.
 */
SYSTEM_STATUS UMS_CDS_RegisterVendorAction(const char *action_name,
                                           void *priv,
                                           UMS_CDS_VendorAction action_cb);


/** @brief Registers the callbacks associated with CDS optional actions
 *  @param [in] action_cbs - callbacks to be registered
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 * @note This is a blocking function.
 *
 */
SYSTEM_STATUS UMS_CDS_RegisterOptCDSActions(const struct UMS_CDS_ActionCbs *action_cbs);

/** @brief Sends the response to an asynchronous action.
 *  @param [in] request_handle - from #UMS_CDS_VendorAction callback.
 *  @param [in] action_result - XML document containing action result.
 *  @param [in] upnp_error_code - upnp error code for action result.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *
 *  This function is part of an asynchronous interface. Following a
 *  #UMS_CDS_VendorAction callback to signal a proprietary action request,
 *  this function should be called to post the response.
 */
SYSTEM_STATUS UMS_CDS_SendVendorActionResp(void *request_handle,
                                           SYSTEMUTIL_XML_Node_t action_result,
                                           uint32_t upnp_error_code);

/** @brief Informs UMS of the result of a DeleteResource action.
 *  @param[in] request_handle - supplied in call to UMS_CDS_DeleteResource() callback.
 *  @param[in] upnp_error_code - upnp error code for delete resource response.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 */
SYSTEM_STATUS UMS_CDS_SendDeleteResResp(void *request_handle,
                                        uint32_t upnp_error_code);

/** @brief Calls custom handler based on CDS Id.
 *  @param [in] cds_id - CDS Id to process.
 *  @param [in] payload - private data to pass into handler, #UMS_CDS_HandleCdsId.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *
 *  This function looks up the container associated with the CDS Id and then
 *  calls the #UMS_CDS_HandleCdsId function that was registered with the
 *  the container passing in \p payload. This function therefore allows the
 *  client to perform an action based on the CDS Id.
 */
SYSTEM_STATUS UMS_CDS_DispatchToCdsIdHandler(const UMS_String cds_id,
                                             void *payload);

/** @brief Notification of object inserts into a container.
 *  @param[in] container_upd - details of container into which objects have been inserted.
 *  @param[in] list - list of objects inserted into the container.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *  @note UMS will only invoke the callbacks #UMS_CDS_GetItemLocator and
 *        #UMS_CDS_FreeObject for each object in the list.
 */
SYSTEM_STATUS UMS_CDS_InsertObjNotify(const struct UMS_CDS_Update *container_upd,
                                      UMS_CDS_LIST_HANDLE list);

/** @brief Notification of object deletion from a container.
 *  @param[in] container_upd - details of container from which objects have been deleted.
 *  @param[in] list - list of objects deleted from the container.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *  @note UMS will only invoke the callbacks #UMS_CDS_GetItemLocator and
 *        #UMS_CDS_FreeObject for each object.
 */
SYSTEM_STATUS UMS_CDS_DeleteObjNotify(const struct UMS_CDS_Update *container_upd,
                                      UMS_CDS_LIST_HANDLE list);

/** @brief Notification of object updates in a container.
 *  @param[in] container_upd - details of container in which objects have been modified.
 *  @param[in] list - list of objects updated in the container.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *  @note UMS will invoke the callbacks #UMS_CDS_GetItemLocator, #UMS_CDS_GetNumObjProps,
 *        #UMS_CDS_GetNumPropInst, #UMS_CDS_ReadPropVal and #UMS_CDS_FreeObject
 *        for each object.
 */
SYSTEM_STATUS UMS_CDS_UpdateObjNotify(const struct UMS_CDS_Update *container_upd,
                                      UMS_CDS_LIST_HANDLE list);

/** @brief Informs UMS of the result of a Get Offer Details action.
 *  @param[in] request_handle - supplied in call to X_NDS_GetOfferDetails().
 *  @param[in] upnp_error_code - upnp error code for offer details response.
 *  @param[in] entitlement_type - Entitle type of the offer
 *  @param[in] entitlement_status - Entitle status of the offer
 *  @parma[in] currency_code - currency code string
 *  @param[in] price_str_len - price string length
 *  @param[in] price_str - price string
 *  @param[in] num_problem - number of problem
 *  @param[in] problem_arr - purchase problem array
 *  @param[in] user_problem - user problem
 *  @param[in] pin_required - pin required [0/1]
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 */
SYSTEM_STATUS UMS_CDS_SendGetOfferDetailsResp(void      *request_handle,
                                              uint32_t  upnp_error_code,
                                              uint8_t   entitlement_type,
                                              uint8_t   entitlement_status,
                                              uint8_t   *currency_code,
                                              uint8_t   price_str_len,
                                              uint8_t   *price_str,
                                              uint8_t   num_problem,
                                              uint32_t  *problem_arr,
                                              uint32_t  user_problem,
                                              bool      pin_required);
/** @} */

/** @brief Get the response node from the handle
 *  @param[in] request_handle - supplied in call to X_NDS_GetDeviceInformation().
 *  @param[out] action_response - UMS response handle
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 */
SYSTEM_STATUS UMS_CDS_GetResponseNode(void *request_handle,
                                      SYSTEMUTIL_XML_Node_t *action_response);

#ifdef __cplusplus
};
#endif

#endif /* UMS_CDS_H_ */

