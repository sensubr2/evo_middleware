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
 *  ums_c_mock.c : This file contains the UMS client mock code
 *
 *
 */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h> /* for malloc and free */

#include "system_common.h"
#include "systemutil_xml_private.h"

#include "ums.h"
#include "ums_test.h"
#include "ums_cds.h"
#include "ums_common.h"
#include "ustring.h"
#include "ums_cds_callbacks.h"
#include "ums_c_test_callbacks.h"
#include "ums_c_mock.h"

#include "ixml.h"
#include "ssm_upnp_mock.h"

#include "xml_parse_utils.h"

#define MAX_OBJ_ID_STR_LEN (10u)
#define MAX_CDS_PROPERTIES (100u)
#define MAX_STATE_VARS (1u)
#define MAX_VENDOR_ACTIONS (1u)

/* Maximum number of containers supported by test harness */
#define MAX_NUM_CONTAINERS (10u)

/* Maximum number of external containers supported by test harness */
#define MAX_NUM_EXT_CONTAINERS (10u)

/* Maximum number of container types supported by the test harness */
#define MAX_NUM_CONT_TYPES (10u)

/* Maximum number of item types supported by the test harness */
#define MAX_NUM_ITEM_TYPES (10u)

/* Maximum container name length supported by test harness */
#define MAX_CONTAINER_NAME_LEN (10u)

/* Client Prop ID would be of the form prop_name@prop_attribute */
/* Max prop name len + max attr name len + 1 for '@' + 1 for NULL terminator */
#define MAX_CLIENT_PROP_ID_STR_LEN (MAX_PROP_NAME_LEN + MAX_ATTR_NAME_LEN + 2u)

#define MIN(a,b) ((a <= b) ? a : b)

#define NULL_VALIDATION(value, retval) \
    do { \
        if(value == NULL)                                                       \
        { \
            DBG(("%s is NULL in file %s line %u\n", #value, __FILE__, __LINE__ )); \
            retval = false; \
        } \
    } while(0)

/***************/
/* Local Types */
/***************/

/* Structure to store details of container type */
struct container_type
{
    const UMS_String name;
    uint32_t id;
};

/* Structure to store details of item type */
struct item_type
{
    const UMS_String name;
    uint32_t id;
};

/* Structure to store details of container instance */
struct container_info
{
    UMS_String name;
    uint32_t bound_item_type;
    uint32_t id;
};

struct st_var_info
{
    uint8_t st_var_name[UMS_CDS_MAX_SV_NAME_BUFSIZE];
};

struct Vendor_action_info
{
    char vendor_action_name[UMS_CDS_MAX_ACTION_NAME_BUFSIZE];
};

/** Structure to store various details required by the test harness
 *  of the UMS client
 *
 */
struct Test_Info
{
    IXML_Document *config_doc;
    struct container_type cont_type[MAX_NUM_CONT_TYPES];
    struct item_type item_type[MAX_NUM_ITEM_TYPES];
    struct container_info cont_inst[MAX_NUM_CONTAINERS];
    struct st_var_info st_var_list[MAX_STATE_VARS];
    struct Vendor_action_info vendor_action_info[MAX_VENDOR_ACTIONS];
};

/** Structure to store the client_prop_id and corresponding ums_prop_id
 *  client_prop_id will be of the form prop_name@prop_attr
 *  If prop_attr is not present then it will be just prop_name
 */
struct prop_info_list
{
    char qname[MAX_PROP_NAME_LEN + 1u];
    char qattr[MAX_ATTR_NAME_LEN + 1u];
    char client_prop_id[MAX_CLIENT_PROP_ID_STR_LEN];
    uint32_t ums_prop_id;
};

/* Global structure to store the test information */
static struct Test_Info f_test_info;

/* List that stores the prop name, prop attrm ums_prop_id and client_prop_id */
static struct prop_info_list f_prop_info_table[MAX_CDS_PROPERTIES];

/* List of external containers from database file */
const DOMString f_ext_cont_names[MAX_NUM_EXT_CONTAINERS];
uint32_t f_num_ext_conts = 0u;

/* Static Functions */
static bool ConfigGlobalPropertyList(IXML_Element *element);
static bool ConfigErrorTxtList(IXML_Element *element);
static bool ConfigStVarList(IXML_Element *element);
static bool ConfigVendorActionList(IXML_Element *element);
static bool ConfigFeatureList(IXML_Element *element);

static bool LoadConfigFromXML(const char *test_config_fn);
static void FreeTestInfo(void);
static void FormatClientPropId(char *qname, char *qattr,
                               char *client_prop_id,
                               uint32_t client_prop_str_len);
static void AddUMSPropIdAndCreateClientProp(uint32_t ums_prop_id,
                                            uint32_t indx);
static bool GetUmsPropIdAndClientPropId(const UMS_String qname,
                                        const UMS_String qattr,
                                        uint32_t *ums_prop_id,
                                        char **client_prop_id);

/** Initialises the global f_test_info structure
 *
 *
 */
static void InitTestInfo(void)
{
    memset(&f_test_info, 0, sizeof(f_test_info));
    memset(f_prop_info_table, 0, sizeof(f_prop_info_table));
    f_num_ext_conts = 0u;
}

/** Frees global test_info structure to be reused
 * Also frees any memory that has been allocated
 *
 *
 *
 */
static void FreeTestInfo(void)
{
    uint8_t i = 0u;

    if (NULL != f_test_info.config_doc)
    {
        ixmlDocument_free(f_test_info.config_doc);
        f_test_info.config_doc = NULL;
    }

    for (i = 0u; i < MAX_NUM_CONT_TYPES; i++)
    {
        if (f_test_info.cont_type[i].name != NULL)
        {
            free((void *)f_test_info.cont_type[i].name);
            f_test_info.cont_type[i].name = NULL;
        }
    }

    for (i = 0u; i < MAX_NUM_ITEM_TYPES; i++)
    {
        if (f_test_info.item_type[i].name != NULL)
        {
            free((void *)f_test_info.item_type[i].name);
            f_test_info.item_type[i].name = NULL;
        }
    }

    for (i = 0u; i < MAX_NUM_CONTAINERS; i++)
    {
        if (f_test_info.cont_inst[i].name != NULL)
        {
            free((void *)f_test_info.cont_inst[i].name);
            f_test_info.cont_inst[i].name = NULL;
        }
    }
}

/** Creates a duplicate of the string passed
 *
 *
 * @param [in] str : String to be duplicated.
 *
 * @return : UMS_String : if successful in duplicating
 * @return : NULL : If failed to duplicate the string
 */
static UMS_String test_strdup(const UMS_String str)
{
    size_t size;
    char *d = NULL;

    size = strlen((const char *)str);
    d = malloc(size + 1u);
    if (NULL != d)
    {
        strncpy(d, (const char *)str, size + 1u);
    }
    return (UMS_String)d;
}

/** Adds the ums_prop_id to the global list which
 * will be referred to while registering the property for a container.
 * Also generates the client_prop_id with the qname and qattr of the index
 * being passed
 *
 * @param [in] ums_prop_id : the ums property id.
 *
 * @param [in] indx : The index in the list to be used.
 *
 */
static void AddUMSPropIdAndCreateClientProp(uint32_t ums_prop_id,
                                            uint32_t indx)
{
    f_prop_info_table[indx].ums_prop_id = ums_prop_id;

    FormatClientPropId(f_prop_info_table[indx].qname,
                       f_prop_info_table[indx].qattr,
                       f_prop_info_table[indx].client_prop_id,
                       MAX_CLIENT_PROP_ID_STR_LEN);
    return;
}

/** Returns the client_prop_id and the ums_prop_id from the list for the
 *  matching qname and qattr.
 *
 * @param [in] qname : name of the property.
 * @param [in] qattr : name of the attribute.
 * @param [out] ums_prop_id : The UMS property id for the property
 * @param [out] client_prop_id : The client property id to be used for
 *                               registering this property with a container.
 *
 * @return true : If successful in getting the prop ids
 * @return false : If failed to get the prop ids
 */

static bool GetUmsPropIdAndClientPropId(const UMS_String qname,
                                        const UMS_String qattr,
                                        uint32_t *ums_prop_id,
                                        char **client_prop_id)
{
    char temp_str[MAX_CLIENT_PROP_ID_STR_LEN];
    uint32_t indx = 0u;
    bool retval = false;

    FormatClientPropId((char *)qname, (char *)qattr, temp_str,
                        MAX_CLIENT_PROP_ID_STR_LEN);

    for (indx = 0u;
        ((indx < MAX_CDS_PROPERTIES) && (f_prop_info_table[indx].qname[0] != 0));
        indx++)
    {
        if (strncmp((const char *)f_prop_info_table[indx].client_prop_id,
                    (const char *)temp_str,
                    MAX_CLIENT_PROP_ID_STR_LEN) == 0)
        {
            *client_prop_id = f_prop_info_table[indx].client_prop_id;
            *ums_prop_id = f_prop_info_table[indx].ums_prop_id;
            retval = true;
            break;
        }
    }
    return retval;
}

/** Formats the client property id in the form qname@qattr if qattr is present
 *  else client_prop_id will be qname.
 *
 * @param [in] qname : name of the property.
 * @param [in] qattr : name of the attribute.
 * @param [out] client_prop_id : The client property id to be used for
 *                               registering this property with a container.
 *
 */

static void FormatClientPropId(char *qname, char *qattr,
                               char *client_prop_id,
                               uint32_t client_prop_len)
{
    NON_CONST(qname);
    NON_CONST(qattr);

    memset(client_prop_id, 0, (size_t)client_prop_len);

    strncpy(client_prop_id,
            qname,
            MAX_PROP_NAME_LEN);

    if (qattr[0] != 0)
    {
        strcat(client_prop_id, "@");
        strncat(client_prop_id, qattr, MAX_ATTR_NAME_LEN);
    }

    return;
}

/** Lookups the item type based on the item type string of the external
 *  container item node.
 *
 * @param [in] item_node : item node in external container.
 * @param [out] item_type : corresponding item type.
 * @return true if item type found else false.
 */
static bool LookUpItemType(IXML_Node *item_node, uint32_t *item_type)
{
    bool found = false;
    const DOMString item_type_str;

    /* we need to get the type string from the item and then
     * look it up in our configured list of types */
    item_type_str = ixmlElement_getAttribute((IXML_Element *)item_node,
                                             U("type"));
    if (item_type_str == NULL)
    {
        DBG(("Item type missing\n"));
    }
    else
    {
        uint32_t j;

        for (j = 0u;
             (j < MAX_NUM_ITEM_TYPES) && (found == false);
             j++)
        {
            if (f_test_info.item_type[j].name != NULL)
            {
                if (ustrcmp(f_test_info.item_type[j].name,
                            item_type_str) == 0)
                {
                    *item_type = f_test_info.item_type[j].id;
                    found = true;
                }
            }
        }

        if (found == false)
        {
            DBG(("Item type %s not configured\n", item_type_str));
        }
    }

    return found;
}

/** Configures the UMS with the global property list supported by CDS
 *
 *
 * @param element : IXML element pointing to the <global_properties> element in
 *                   the testconfig XML file
 *
 * @return true : On successfully loading all the configurations
 * @return false : If failed to load the configuration
 */
static bool ConfigGlobalPropertyList(IXML_Element *element)
{
    uint32_t len = 0u;
    IXML_NodeList *list = NULL;
    IXML_Node *node_item = NULL;
    IXML_NamedNodeMap *nodemap = NULL;
    uint32_t i = 0u;
    IXML_Node *attr_node = NULL;
    const DOMString qname = NULL;
    const DOMString qattr = NULL;
    bool sortable = false;
    bool searchable = false;
    bool multi = false;
    uint32_t ums_prop_id = 0u;
    bool retval = true;
    SYSTEM_STATUS status = UMS_CDS_STATUS_FAILED;

    list = ixmlElement_getElementsByTagName(element, U("property"));
    NULL_VALIDATION(list, retval);

    len = ixmlNodeList_length(list);

    if (len > MAX_CDS_PROPERTIES)
    {
        retval = false;
        DBG(("No. of properties exceeds the max limit \n"));
    }
    else
    {
        for (i = 0u; ((i < len) && (retval == true)); i++)
        {
            node_item = ixmlNodeList_item(list, i);
            NULL_VALIDATION(node_item, retval);

            if (retval == true)
            {
                nodemap = ixmlNode_getAttributes(node_item);
                NULL_VALIDATION(nodemap, retval);
            }

            if (retval == true)
            {
                attr_node = ixmlNamedNodeMap_getNamedItem(nodemap, U("qname"));
                NULL_VALIDATION(attr_node, retval);
                if (retval == true)
                {
                    qname = ixmlNode_getNodeValue(attr_node);
                    NULL_VALIDATION(qname, retval);
                }
            }

            if (retval == true)
            {
                attr_node = ixmlNamedNodeMap_getNamedItem(nodemap, U("qattr"));
                NULL_VALIDATION(attr_node, retval);
                if (retval == true)
                {
                    qattr = ixmlNode_getNodeValue(attr_node);
                    NULL_VALIDATION(qattr, retval);
                }
            }

            if (retval == true)
            {
                attr_node = ixmlNamedNodeMap_getNamedItem(nodemap, U("multivalued"));
                NULL_VALIDATION(attr_node, retval);
                multi = XML_parseBool(ixmlNode_getNodeValue(attr_node));
            }

            if (retval == true)
            {
                attr_node = ixmlNamedNodeMap_getNamedItem(nodemap, U("searchable"));
                NULL_VALIDATION(attr_node, retval);
                searchable = XML_parseBool(ixmlNode_getNodeValue(attr_node));
            }

            if (retval == true)
            {
                attr_node = ixmlNamedNodeMap_getNamedItem(nodemap, U("sortable"));
                NULL_VALIDATION(attr_node, retval);
                sortable = XML_parseBool(ixmlNode_getNodeValue(attr_node));
            }

            if ((retval == true) && (qname != NULL))
            {
                /* if there's no attribute then UMS_CDS_RegisterCDSProp expects NULL */
                const UMS_String prop_qattr = NULL;

                strncpy(f_prop_info_table[i].qname, (const char *)qname,
                        MAX_PROP_NAME_LEN);

                if ((qattr != NULL) && (qattr[0] != 0u))
                {
                    strncpy(f_prop_info_table[i].qattr, (const char *)qattr,
                            MAX_ATTR_NAME_LEN);
                    prop_qattr = (UMS_String)f_prop_info_table[i].qattr;
                }

                status = UMS_CDS_RegisterCDSProp((UMS_String)f_prop_info_table[i].qname,
                                                 prop_qattr,
                                                 multi, sortable,
                                                 searchable, NULL, &ums_prop_id);

                if (UMS_CDS_STATUS_OK == status)
                {
                    AddUMSPropIdAndCreateClientProp(ums_prop_id, i);
                }
                else
                {
                    DBG(("UMS_CDS_RegisterCDSProp failed : prop %s@%s  st 0x%08x\n",
                         qname, prop_qattr, status));
                }

                retval = ((status == UMS_CDS_STATUS_OK) ? true : false);
            }
            else
            {
                DBG((" Something went wrong Not calling UMS_CDS_RegisterCDSProp \n"));
            }
            ixmlNamedNodeMap_free(nodemap);
        }
        ixmlNodeList_free(list);

    }

    return retval;
}

/** Configures UMS with all the container types as specified by the XML config file.
 *  Creates the container types and adds the specified properties to them.
 *
 * @param[in] list : IXML Nodelist pointing to the <container_type> element list in
 *                   the test config XML file
 *
 * @return true : On successfully configuring container types.
 * @return false : If failed to configure container types.
 */

static bool ConfigContainerTypes(IXML_NodeList *list)
{
    uint32_t i = 0u;
    uint32_t j = 0u;
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    bool retval = true;
    IXML_Node *node_item;
    IXML_NodeList *prop_list = NULL;
    IXML_Node *prop_node = NULL;
    IXML_NamedNodeMap *prop_node_map = NULL;
    IXML_Node *attr_node = NULL;
    uint32_t item_prop_len = 0u;
    bool required = false;
    uint32_t len;

    len = ixmlNodeList_length(list);

    if (len > MAX_NUM_CONT_TYPES)
    {
        DBG(("ERROR - Test harness only supports max %u container types\n",
             MAX_NUM_CONT_TYPES));
        retval = false;
    }
    else
    {
        for (i = 0u; ((i < len) && (retval == true)); i++)
        {
            node_item = ixmlNodeList_item(list, i);
            NULL_VALIDATION(node_item, retval);

            if (retval == true)
            {
                struct UMS_CDS_ContainerCbs callbacks;
                const DOMString cont_type_str;

                /* First register a container type with UMS */
                TH_GetContainerCallbacks(&callbacks);

                /* If this type isn't going to be used with external containers
                 * then we can set the external container callbacks to NULL */
                if (ixmlElement_getAttribute((IXML_Element *)node_item, U("ext_cont"))
                    == NULL)
                {
                    callbacks.get_ext_container_obj = NULL;
                    callbacks.get_ext_container_info = NULL;
                    callbacks.get_ext_cont_update_id_cb = NULL;
                    callbacks.get_updated_ext_conts_cb = NULL;
                    callbacks.free_updated_ext_conts_cb = NULL;
                }

                if (UMS_CDS_RegisterContainerType(
                               &callbacks,
                               &(f_test_info.cont_type[i].id)) != UMS_CDS_STATUS_OK)
                {
                    retval = false;
                }
                else
                {
                    cont_type_str = ixmlElement_getAttribute((IXML_Element *)node_item,
                                                             U("type"));
                    NULL_VALIDATION(cont_type_str, retval);

                    if (retval == true)
                    {
                        f_test_info.cont_type[i].name = test_strdup(cont_type_str);
                        NULL_VALIDATION(f_test_info.cont_type[i].name, retval);
                    }
                }
            }

            /* Now get the list of properties for this container type and add
             * them to the container. */
            if (retval == true)
            {
                prop_list = ixmlDocument_getElementsByTagName((IXML_Document *)node_item,
                                                              U("property"));

                NULL_VALIDATION(prop_list, retval);
            }

            if (retval == true)
            {
                struct UMS_CDS_PropertyCbs property_cbs;
                const UMS_String qname = NULL;
                const UMS_String qattr = NULL;
                char *client_prop_id = NULL;
                uint32_t ums_prop_id = 0u;

                TH_GetPropertyCbs(&property_cbs);
                item_prop_len = ixmlNodeList_length(prop_list);

                for (j = 0u; ((j < item_prop_len) && (retval == true)); j++)
                {
                    prop_node = ixmlNodeList_item(prop_list, j);
                    NULL_VALIDATION(prop_node, retval);

                    if (retval == true)
                    {
                        prop_node_map = ixmlNode_getAttributes(prop_node);
                        NULL_VALIDATION(prop_node_map, retval);
                    }

                    if (retval == true)
                    {
                        attr_node = ixmlNamedNodeMap_getNamedItem(prop_node_map,
                                                                  U("qname"));
                        NULL_VALIDATION(attr_node, retval);

                        qname  = ixmlNode_getNodeValue(attr_node);
                    }

                    if (retval == true)
                    {
                        attr_node = ixmlNamedNodeMap_getNamedItem(prop_node_map,
                                                                  U("qattr"));
                        NULL_VALIDATION(attr_node, retval);

                        qattr = ixmlNode_getNodeValue(attr_node);
                    }

                    if (retval == true)
                    {
                        attr_node = ixmlNamedNodeMap_getNamedItem(prop_node_map,
                                                                  U("required"));
                        NULL_VALIDATION(attr_node, retval);

                        required = XML_parseBool(ixmlNode_getNodeValue(attr_node));
                    }

                    if (retval == true)
                    {
                        retval = GetUmsPropIdAndClientPropId(qname, qattr,
                                                             &ums_prop_id,
                                                             &client_prop_id);

                        if (retval == false)
                        {
                            DBG(("Failed to find %s@%s in global prop list\n",
                                  qname, qattr));
                        }
                    }

                    if (retval == true)
                    {
                        status = UMS_CDS_RegisterContainerProp(
                                                f_test_info.cont_type[i].id,
                                                ums_prop_id,
                                                required,
                                                client_prop_id,
                                                &property_cbs);

                        retval = (status == UMS_CDS_STATUS_OK) ? true : false;
                    }
                    else
                    {
                        DBG(("UMS_CDS_RegisterContainerProp failed\n "));
                    }

                    ixmlNamedNodeMap_free(prop_node_map);
                }
                ixmlNodeList_free(prop_list);
            }
        }
    }

    return retval;
}

/** Configures UMS with all the item types as specified by the XML config file.
 *  Creates the item types and adds the specified properties to them.
 *
 * @param[in] list : IXML Nodelist pointing to the <item_type> element list in
 *                   the test config XML file
 *
 * @return true : On successfully configuring item types.
 * @return false : If failed to configure item types.
 */

static bool ConfigItemTypes(IXML_NodeList *list)
{
    uint32_t i = 0u;
    uint32_t j = 0u;
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    bool retval = true;
    IXML_Node *node_item;
    IXML_NodeList *prop_list = NULL;
    IXML_Node *prop_node = NULL;
    IXML_NamedNodeMap *prop_node_map = NULL;
    IXML_Node *attr_node = NULL;
    uint32_t item_prop_len = 0u;
    bool required = false;
    uint32_t len;

    len = ixmlNodeList_length(list);

    if (len > MAX_NUM_ITEM_TYPES)
    {
        DBG(("ERROR - Test harness only supports max %u item types\n",
             MAX_NUM_ITEM_TYPES));
        retval = false;
    }
    else
    {
        for (i = 0u; ((i < len) && (retval == true)); i++)
        {
            node_item = ixmlNodeList_item(list, i);
            NULL_VALIDATION(node_item, retval);

            /* First we'll register an item type with UMS */
            if (retval == true)
            {
                const DOMString item_type_str;
                const DOMString item_prefix;

                item_type_str = ixmlElement_getAttribute((IXML_Element *)node_item,
                                                         U("type"));
                NULL_VALIDATION(item_type_str, retval);

                if (retval == true)
                {
                    f_test_info.item_type[i].name = test_strdup(item_type_str);
                    NULL_VALIDATION(f_test_info.item_type[i].name, retval);
                }

                if (retval == true)
                {
                    item_prefix = ixmlElement_getAttribute((IXML_Element *)node_item,
                                                             U("prefix"));
                    NULL_VALIDATION(item_prefix, retval);
                }

                if (retval == true)
                {
                    struct UMS_CDS_ItemCbs callbacks;

                    TH_GetItemCallbacks(&callbacks);

                    if (UMS_CDS_RegisterItemType(item_prefix,
                                                 &callbacks,
                                                 &f_test_info.item_type[i].id)
                                                 != UMS_CDS_STATUS_OK)
                    {
                        retval = false;
                    }
                }
            }

            if (retval == true)
            {
                prop_list = ixmlDocument_getElementsByTagName((IXML_Document *)node_item,
                                                              U("property"));

                NULL_VALIDATION(prop_list, retval);
            }

            /* Now we'll get the list of properties for the item and register
             * them against the newly created item type. */
            if (retval == true)
            {
                struct UMS_CDS_PropertyCbs property_cbs;
                const UMS_String qname = NULL;
                const UMS_String qattr = NULL;
                char *client_prop_id = NULL;
                uint32_t ums_prop_id = 0u;

                TH_GetPropertyCbs(&property_cbs);
                item_prop_len = ixmlNodeList_length(prop_list);

                for (j = 0u; ((j < item_prop_len) && (retval == true)); j++)
                {
                    prop_node = ixmlNodeList_item(prop_list, j);
                    NULL_VALIDATION(prop_node, retval);

                    if (retval == true)
                    {
                        prop_node_map = ixmlNode_getAttributes(prop_node);
                        NULL_VALIDATION(prop_node_map, retval);
                    }

                    if (retval == true)
                    {
                        attr_node = ixmlNamedNodeMap_getNamedItem(prop_node_map,
                                                                  U("qname"));
                        NULL_VALIDATION(attr_node, retval);

                        qname  = ixmlNode_getNodeValue(attr_node);
                    }

                    if (retval == true)
                    {
                        attr_node = ixmlNamedNodeMap_getNamedItem(prop_node_map,
                                                                  U("qattr"));
                        NULL_VALIDATION(attr_node, retval);

                        qattr = ixmlNode_getNodeValue(attr_node);
                    }

                    if (retval == true)
                    {
                        attr_node = ixmlNamedNodeMap_getNamedItem(prop_node_map,
                                                                  U("required"));
                        NULL_VALIDATION(attr_node, retval);

                        required = XML_parseBool(ixmlNode_getNodeValue(attr_node));
                    }

                    if (retval == true)
                    {
                        retval = GetUmsPropIdAndClientPropId(qname, qattr,
                                                             &ums_prop_id,
                                                             &client_prop_id);

                        if (retval == false)
                        {
                            DBG(("Failed to find %s@%s in global prop list\n",
                                  qname, qattr));
                        }
                    }

                    if (retval == true)
                    {
                        status = UMS_CDS_RegisterItemProp(
                                                f_test_info.item_type[i].id,
                                                ums_prop_id,
                                                required,
                                                client_prop_id,
                                                &property_cbs);

                        retval = (status == UMS_CDS_STATUS_OK) ? true : false;
                    }
                    else
                    {
                        DBG(("UMS_CDS_RegisterItemProp failed\n "));
                    }

                    ixmlNamedNodeMap_free(prop_node_map);
                }
                ixmlNodeList_free(prop_list);
            }
        }
    }

    return retval;
}

/** Configures UMS with all the container instances as specified by the XML config file.
 *
 * @param[in] list : IXML Nodelist pointing to the <container> element list in
 *                   the test config XML file
 *
 * @return true : On successfully configuring the containers.
 * @return false : If failed to configure the containers.
 */

static bool ConfigContainerInstances(IXML_NodeList *list)
{
    uint32_t i = 0u;
    bool retval = true;
    IXML_Node *node_item;
    uint32_t len;

    len = ixmlNodeList_length(list);

    if (len > MAX_NUM_CONTAINERS)
    {
        DBG(("ERROR - Test harness only supports max %u containers\n",
             MAX_NUM_CONTAINERS));
        retval = false;
    }
    else
    {
        for (i = 0u; ((i < len) && (retval == true)); i++)
        {
            node_item = ixmlNodeList_item(list, i);
            NULL_VALIDATION(node_item, retval);

            if (retval == true)
            {
                uint32_t req_cont_id = UMS_CDS_INVALID_CONTAINER_ID;
                struct UMS_CDS_Container cont_cfg;
                const DOMString cont_type_str;
                const DOMString parent_cont_str;
                const DOMString cont_name_str;
                const DOMString bound_item_type_str;

                cont_type_str = ixmlElement_getAttribute((IXML_Element *)node_item,
                                                         U("type"));
                NULL_VALIDATION(cont_type_str, retval);

                if (retval == true)
                {
                    uint32_t j;

                    retval = false;
                    for (j = 0u; (j < MAX_NUM_CONT_TYPES) && (retval == false); j++)
                    {
                        if (f_test_info.cont_type[j].name != NULL)
                        {
                            if (ustrcmp(f_test_info.cont_type[j].name,
                                        cont_type_str) == 0)
                            {
                                cont_cfg.container_type =
                                    f_test_info.cont_type[j].id;
                                retval = true;
                            }
                        }
                    }

                    if (retval == false)
                    {
                        DBG(("Failed to find container type %s\n", cont_type_str));
                    }
                }

                if (retval == true)
                {
                    parent_cont_str = ixmlElement_getAttribute((IXML_Element *)node_item,
                                                             U("parent"));
                    NULL_VALIDATION(parent_cont_str, retval);

                    if (retval == true)
                    {
                        /* root container will have empty parent */
                        if (parent_cont_str[0] == 0u)
                        {
                            cont_cfg.parent_cont_id = UMS_CDS_INVALID_CONTAINER_ID;
                            req_cont_id = UMS_CDS_ROOT_CONTAINER_ID;
                        }
                        else
                        {
                            uint32_t j;

                            retval = false;
                            for (j = 0u; (j < MAX_NUM_CONTAINERS) && (retval == false); j++)
                            {
                                if (f_test_info.cont_inst[j].name != NULL)
                                {
                                    if (ustrcmp(f_test_info.cont_inst[j].name,
                                                parent_cont_str) == 0)
                                    {
                                        cont_cfg.parent_cont_id =
                                            f_test_info.cont_inst[j].id;
                                        retval = true;
                                    }
                                }
                            }

                            if (retval == false)
                            {
                                DBG(("Failed to find parent container %s\n", parent_cont_str));
                            }
                        }
                    }
                }

                if (retval == true)
                {
                    cont_name_str = ixmlElement_getAttribute((IXML_Element *)node_item,
                                                             U("name"));
                    NULL_VALIDATION(cont_name_str, retval);

                    if (retval == true)
                    {
                        f_test_info.cont_inst[i].name = test_strdup(cont_name_str);
                        NULL_VALIDATION(f_test_info.cont_inst[i].name, retval);
                    }
                }

                if (retval == true)
                {
                    bound_item_type_str = ixmlElement_getAttribute((IXML_Element *)node_item,
                                                             U("bound_item_type"));
                    NULL_VALIDATION(bound_item_type_str, retval);

                    if (retval == true)
                    {
                        if (bound_item_type_str[0] == 0u)
                        {
                            cont_cfg.bound_item_type = UMS_CDS_INVALID_ITEM_TYPE;
                            f_test_info.cont_inst[i].bound_item_type =
                                UMS_CDS_INVALID_ITEM_TYPE;
                        }
                        else
                        {
                            uint32_t j;

                            retval = false;
                            for (j = 0u;
                                 (j < MAX_NUM_ITEM_TYPES) && (retval == false);
                                 j++)
                            {
                                if (f_test_info.item_type[j].name != NULL)
                                {
                                    if (ustrcmp(f_test_info.item_type[j].name,
                                                bound_item_type_str) == 0)
                                    {
                                        cont_cfg.bound_item_type =
                                            f_test_info.item_type[j].id;
                                        f_test_info.cont_inst[i].bound_item_type =
                                            f_test_info.item_type[j].id;
                                        retval = true;
                                    }
                                }
                            }

                            if (retval == false)
                            {
                                DBG(("Failed to find bound_item_type %s\n",
                                      bound_item_type_str));
                            }
                        }
                    }
                }

                if (retval == true)
                {
                    const DOMString restricted_str;

                    restricted_str = ixmlElement_getAttribute((IXML_Element *)node_item,
                                                              U("restricted"));
                    NULL_VALIDATION(restricted_str, retval);

                    if (retval == true)
                    {
                        if (ustrcmp(restricted_str, "true") == 0)
                        {
                            cont_cfg.restricted = true;
                        }
                        else if (ustrcmp(restricted_str, "false") == 0)
                        {
                            cont_cfg.restricted = false;
                        }
                        else
                        {
                            retval = false;
                            DBG(("Invalid value for restricted : %s", restricted_str));
                        }
                    }
                }

                if (retval == true)
                {
                    const DOMString searchable_str;

                    searchable_str = ixmlElement_getAttribute((IXML_Element *)node_item,
                                                              U("searchable"));
                    NULL_VALIDATION(searchable_str, retval);

                    if (retval == true)
                    {
                        if (ustrcmp(searchable_str, "true") == 0)
                        {
                            cont_cfg.searchable = true;
                        }
                        else if (ustrcmp(searchable_str, "false") == 0)
                        {
                            cont_cfg.searchable = false;
                        }
                        else
                        {
                            retval = false;
                            DBG(("Invalid value for searchable : %s", searchable_str));
                        }
                    }
                }

                if (retval == true)
                {
                    cont_cfg.cont_id_str =
                        (DOMString)ixmlElement_getAttribute(
                                                      (IXML_Element *)node_item,
                                                      U("id"));

                    cont_cfg.priv = f_test_info.cont_inst[i].name;

                    if (UMS_CDS_RegisterContainer(&cont_cfg,
                                                  req_cont_id,
                                                  &f_test_info.cont_inst[i].id)
                                                  != UMS_CDS_STATUS_OK)
                    {
                        retval = false;
                        DBG(("Failed to register container\n"));
                    }
                }
            }
        }
    }

    return retval;
}

/** Configures the UMS with the additional error codes supported by CDS
 *
 *
 * @param list : IXML Nodelist pointing to the <error_text_list> element in
 *                   the testconfig XML file
 *
 * @return true : On successfully loading all the the error codes
 * @return false : If failed to load the error codes.
 */
static bool ConfigErrorTxtList(IXML_Element *element)
{
    IXML_NodeList *node_list = NULL;
    uint32_t len = 0u;
    uint32_t i = 0u;
    IXML_Node *node = NULL;
    uint32_t error_code = 0u;
    const UMS_String error_text = NULL;
    IXML_Node *error_code_node = NULL;
    IXML_Node *temp_node = NULL;
    IXML_Node *error_text_node = NULL;
    SYSTEM_STATUS status = UMS_STATUS_OK;
    bool retval = true;

    node_list = ixmlElement_getElementsByTagName(element, U("error_text_item"));

    if (NULL != node_list)
    {
        len = ixmlNodeList_length(node_list);

        for (i = 0u; ((i < len) && (retval == true)); i++)
        {
            node = ixmlNodeList_item(node_list, i);

            error_code_node = ixmlNode_getFirstChild(node);
            temp_node = ixmlNode_getFirstChild(error_code_node);
            error_code = XML_parseUint32(ixmlNode_getNodeValue(temp_node));
            error_code = UMS_CDS_MAKE_UPNP_ERROR_CODE(error_code);

            error_text_node = ixmlNode_getNextSibling(error_code_node);
            NULL_VALIDATION(error_text_node, retval);

            if (retval == true)
            {
                error_text = ixmlNode_getNodeValue(ixmlNode_getFirstChild(error_text_node));
                NULL_VALIDATION(error_text, retval);
            }
            if (retval == true)
            {
                status = UMS_CDS_SetUpnpErrorText(error_code, error_text);
                retval = ((status == UMS_CDS_STATUS_OK) ? true : false);
            }
            else
            {
                DBG((" Not calling UMS_CDS_SetUpnpErrorText !!!! \n"));
            }
        }
        ixmlNodeList_free(node_list);
    }

    return retval;
}

/** Configures the UMS with the proprietary state variables
 *
 * @param element : IXML_Element pointing to the <state_variable_list> element in
 *                   the testconfig XML file
 *
 * @return true : On successfully loading all the state variables
 * @return false : If failed to load the state variables.
 */

static bool ConfigStVarList(IXML_Element *element)
{
    IXML_NodeList *node_list = NULL;
    uint32_t len = 0u;
    uint32_t i = 0u;
    IXML_Node *node = NULL;
    IXML_Node *temp_node = NULL;
    const DOMString st_var = NULL;
    SYSTEM_STATUS status = UMS_STATUS_OK;
    bool retval = true;
    struct th_st_var_cb_list cb_list;
    uint32_t count;
    void *st_var_priv= NULL;

    node_list = ixmlElement_getElementsByTagName(element,
                                                 U("state_variable_entry"));

    if (NULL != node_list)
    {
        len = ixmlNodeList_length(node_list);
        count = MIN(len, MAX_STATE_VARS);

        for (i = 0u; ((i < count) && (retval == true)); i++)
        {
            node = ixmlNodeList_item(node_list, i);
            temp_node = ixmlNode_getFirstChild(node);
            st_var = ixmlNode_getNodeValue(ixmlNode_getFirstChild(temp_node));
            NULL_VALIDATION(st_var, retval);

            if (st_var != NULL)
            {
                memset(f_test_info.st_var_list[i].st_var_name, 0 ,
                       UMS_CDS_MAX_SV_NAME_BUFSIZE);
                strncpy((char *)f_test_info.st_var_list[i].st_var_name,
                        (char *)st_var,
                        UMS_CDS_MAX_SV_NAME_LEN);

                TH_GetStVariableCbs(&cb_list);

                st_var_priv = (void *)f_test_info.st_var_list[i].st_var_name;

                status = UMS_CDS_RegisterVendorStVar((const char *)st_var,
                                                      st_var_priv,
                                                      cb_list.get_cb,
                                                      cb_list.free_cb,
                                                      cb_list.update_cb);

                retval = ((status == UMS_CDS_STATUS_OK) ? true : false);
            }
            else
            {
                DBG((" Not calling UMS_CDS_RegisterStVar !!! \n"));
            }
        }
        ixmlNodeList_free(node_list);
    }

    return retval;
}

/** Configures the UMS with the vendor defined actions
 *
 * @param element : IXML Element pointing to the <vendor_action_list> element in
 *                   the testconfig XML file
 *
 * @return true : On successfully loading all the the vendor actions
 * @return false : If failed to load the vendor actions.
 */
static bool ConfigVendorActionList(IXML_Element *element)
{
    IXML_NodeList *node_list = NULL;
    uint32_t len = 0u;
    uint32_t i = 0u;
    IXML_Node *node = NULL;
    IXML_Node *temp_node = NULL;
    const DOMString action_name = NULL;
    SYSTEM_STATUS status = UMS_STATUS_OK;
    bool retval = true;
    UMS_CDS_VendorAction action_cb;
    uint32_t count;
    void *vendor_action_priv= NULL;

    node_list = ixmlElement_getElementsByTagName(element, U("action"));

    if (NULL != node_list)
    {
        len = ixmlNodeList_length(node_list);
        count = MIN(len, MAX_VENDOR_ACTIONS);

        for (i = 0u; ((i < count) && (retval == true)); i++)
        {
            node = ixmlNodeList_item(node_list, i);

            temp_node = ixmlNode_getFirstChild(node);
            action_name = ixmlNode_getNodeValue(ixmlNode_getFirstChild(temp_node));
            NULL_VALIDATION(action_name, retval);

            if (action_name != NULL)
            {
                memset(f_test_info.vendor_action_info[i].vendor_action_name, 0 ,
                       UMS_CDS_MAX_ACTION_NAME_BUFSIZE);

                strncpy((char *)f_test_info.vendor_action_info[i].vendor_action_name,
                        (char *)action_name,
                        UMS_CDS_MAX_ACTION_NAME_LEN);

                TH_GetVendorActionCb(&action_cb);

                vendor_action_priv = (void *)(&f_test_info.vendor_action_info[i]);

                status = UMS_CDS_RegisterVendorAction((const char *)action_name,
                                                      vendor_action_priv,
                                                      action_cb);

                retval = ((status == UMS_CDS_STATUS_OK) ? true : false);
            }
            else
            {
                DBG((" Not calling UMS_CDS_RegisterVendorAction !!!! \n"));
            }
        }
        ixmlNodeList_free(node_list);
    }

    return retval;
}
/** Configures the UMS with the feature list supported by CDS
 *
 * @param element : IXML_Element pointing to the <feature_list> element in
 *                   the testconfig XML file
 *
 * @return true : On successfully loading all the the vendor actions
 * @return false : If failed to load the vendor actions.
 */
static bool ConfigFeatureList(IXML_Element *element)
{
    const DOMString obj_id;
    IXML_NodeList *node_list = NULL;
    uint32_t len = 0u;
    uint32_t i = 0u;
    IXML_Node *node = NULL;
    IXML_Node *temp_node = NULL;
    const DOMString feature_name;
    SYSTEM_STATUS status = UMS_STATUS_OK;
    uint32_t version = 0u;
    bool retval = true;

    node_list = ixmlElement_getElementsByTagName(element, U("feature"));

    /* defining features is ooptional */
    if (NULL != node_list)
    {
        len = ixmlNodeList_length(node_list);

        for (i = 0u; ((i < len) && (retval == true)); i++)
        {
            node = ixmlNodeList_item(node_list, i);
            NULL_VALIDATION(node, retval);

            temp_node = ixmlNode_getFirstChild(node);
            NULL_VALIDATION(temp_node, retval);

            feature_name = ixmlNode_getNodeValue(ixmlNode_getFirstChild(temp_node));
            NULL_VALIDATION(feature_name, retval);

            temp_node = ixmlNode_getNextSibling(temp_node);
            NULL_VALIDATION(temp_node, retval);
            obj_id = ixmlNode_getNodeValue(ixmlNode_getFirstChild(temp_node));
            NULL_VALIDATION(obj_id, retval);

            temp_node = ixmlNode_getNextSibling(temp_node);
            NULL_VALIDATION(temp_node, retval);

            if (retval == true)
            {
                temp_node = ixmlNode_getFirstChild(temp_node);
                version = XML_parseUint32(ixmlNode_getNodeValue(temp_node));

                status = UMS_CDS_RegisterFeature(feature_name,
                                                 obj_id,
                                                 version);
                retval = ((status == UMS_CDS_STATUS_OK) ? true : false);
            }
            else
            {
                DBG((" Not calling UMS_CDS_RegisterFeature !!!!\n"));
            }
        }
        ixmlNodeList_free(node_list);
    }

    return retval;
}

/** Configures UMS with the list of external containers specified in the test's
 *  database file.
 *
 * @param[in] node_list : list of external container nodes or NULL if there aren't any.
 *
 * @return true if successfully configured external containers else false.
 */
static bool ConfigureExternalContainers(IXML_NodeList *node_list)
{
    bool retval = true;

    if (node_list != NULL)
    {
        uint32_t i;
        uint32_t len;
        IXML_Node *node;

        len = ixmlNodeList_length(node_list);

        for (i = 0u; ((i < len) && (retval == true)); i++)
        {
            node = ixmlNodeList_item(node_list, i);
            NULL_VALIDATION(node, retval);

            if (retval == true)
            {
                const DOMString id;

                id = ixmlElement_getAttribute((IXML_Element *)node, U("id"));
                NULL_VALIDATION(id, retval);

                if (retval == true)
                {
                    f_ext_cont_names[f_num_ext_conts] = id;
                    f_num_ext_conts++;
                }
            }
        }
    }

    return retval;
}

/** Loads the various configurations of the UMS client from the
 *  testconfig.xml file
 *
 * @return true : On successfully loading all the configurations
 * @return false : If failed to load the configuration
 */

static bool LoadConfigFromXML(const char *testconfig_fn)
{
    bool retval = true;
    IXML_Document *doc = NULL;
    IXML_NodeList *list = NULL;
    IXML_Element *element = NULL;

    doc = ixmlLoadDocument(testconfig_fn);
    NULL_VALIDATION(doc, retval);

    if (retval == true)
    {
        element = ixmlDocument_getElementById(doc, U("global_properties"));
        NULL_VALIDATION(element, retval);

        if (retval == true)
        {
            retval = ConfigGlobalPropertyList(element);
            if (retval != true)
            {
                DBG(("In LoadConfigFromXML() ConfigGlobalPropertyList fails\n"));
            }
        }

        if (retval == true)
        {
            element = ixmlDocument_getElementById(doc, U("container_types_list"));
            NULL_VALIDATION(element, retval);
            if (retval == true)
            {
                list = ixmlDocument_getElementsByTagName(doc, U("container_type"));
                NULL_VALIDATION(list, retval);

                if (retval == true)
                {
                    retval = ConfigContainerTypes(list);
                    ixmlNodeList_free(list);
                    if (retval != true)
                    {
                        DBG(("In LoadConfigFromXML() ConfigContainerTypes failed\n"));
                    }
                }
            }
        }

        if (retval == true)
        {
            element = ixmlDocument_getElementById(doc, U("item_types_list"));
            NULL_VALIDATION(element, retval);
            if (retval == true)
            {
                list = ixmlDocument_getElementsByTagName(doc, U("item_type"));
                NULL_VALIDATION(list, retval);

                if (retval == true)
                {
                    retval = ConfigItemTypes(list);
                    ixmlNodeList_free(list);
                    if (retval != true)
                    {
                        DBG(("In LoadConfigFromXML() ConfigItemTypes failed\n"));
                    }
                }
            }
        }

        if (retval == true)
        {
            element = ixmlDocument_getElementById(doc, U("containers"));
            NULL_VALIDATION(element, retval);
            if (retval == true)
            {
                list = ixmlDocument_getElementsByTagName(doc, U("container"));
                NULL_VALIDATION(list, retval);

                if (retval == true)
                {
                    retval = ConfigContainerInstances(list);
                    ixmlNodeList_free(list);
                    if (retval != true)
                    {
                        DBG(("In LoadConfigFromXML() ConfigContainerInstances failed\n"));
                    }
                }
            }
        }

        if (retval == true)
        {
            element = ixmlDocument_getElementById(doc, U("error_text_list"));
            if (NULL != element)
            {
                retval = ConfigErrorTxtList(element);
                if (retval != true)
                {
                    DBG(("In LoadConfigFromXML() ConfigErrorTxtList fails\n"));
                }
            }
        }

        if (retval == true)
        {
            element = ixmlDocument_getElementById(doc, U("state_variable_list"));

            if (NULL != element)
            {
                retval = ConfigStVarList(element);

                if (retval != true)
                {
                    DBG(("In LoadConfigFromXML() ConfigStVarList failed\n"));
                }
            }
        }

        if (retval == true)
        {
            element = ixmlDocument_getElementById(doc, U("vendor_action_list"));
            if (NULL != element)
            {
                retval = ConfigVendorActionList(element);

                if (retval != true)
                {
                    DBG(("In LoadConfigFromXML() ConfigVendorActionList fails \n"));
                }
            }
        }

        if (retval == true)
        {
            element = ixmlDocument_getElementById(doc, U("feature_list"));
            if (NULL != element)
            {
                retval = ConfigFeatureList(element);

                if (retval != true)
                {
                    DBG(("In LoadConfigFromXML() ConfigFeatureList fails \n"));
                }
            }
        }

        f_test_info.config_doc = doc;
    }

    return retval;
}

/** Prepares the UMS mock client for CDS
 *
 *
 * @param testconfig_fn - Name of the test config XML file
 * @param serv_desc_fn - Name of service description file name
 *
 *
 * @return 0 : If was successful in preparing the UMS mock client
 * @return 1 : If failure to prepare the UMS mock client
 */
int TH_PrepareUmsCDSConfig(const char *testconfig_fn, const char *serv_desc_fn)
{
    int rc = 1;
    bool ums_init = false;
    bool ums_cds_init = false;

    InitTestInfo();

    mock_ssm_upnp_init();

    mock_ssm_upnp_start_stop(true);

    if (UMS_Init(NULL) == UMS_STATUS_OK)
    {
        ums_init = true;

        if (UMS_CDS_Init(serv_desc_fn) == UMS_CDS_STATUS_OK)
        {
            ums_cds_init = true;

            if (LoadConfigFromXML(testconfig_fn) == true)
            {
                rc = 0;
            }
        }
    }

    if (rc == 1)
    {
        TH_CleanupUmsCDSConfig();

        if (ums_cds_init == true)
        {
            (void)UMS_CDS_Term();
        }

        if (ums_init == true)
        {
            (void)UMS_Term();
        }

        mock_ssm_upnp_start_stop(false);

        mock_ssm_upnp_term();
    }

    return rc;
}

/** Does the cleanup of UMS CDS configuration
 *
 *
 */

void TH_CleanupUmsCDSConfig()
{
    FreeTestInfo();
    memset(f_prop_info_table, 0, sizeof(f_prop_info_table));
    (void)UMS_CDS_Term();
    (void)UMS_Term();
    mock_ssm_upnp_start_stop(false);
    mock_ssm_upnp_term();
}

bool TH_GetContainerid(const char *cont_name, uint32_t *cont_id)
{
    uint32_t i = 0u;
    bool retval = false;

    if ((NULL != cont_name) && (NULL != cont_id))
    {
        for (i = 0u; i < MAX_NUM_CONTAINERS; i++)
        {
            if (NULL != f_test_info.cont_inst[i].name)
            {
                if (strcmp((const char *)f_test_info.cont_inst[i].name,
                           cont_name) == 0)
                {
                    *cont_id = f_test_info.cont_inst[i].id;
                    retval = true;
                    break;
                }
            }
        }
    }

    return retval;
}

char *TH_GetRegisteredClientPropId(const char *property)
{
    char *client_prop_id = NULL;
    uint32_t i = 0u;


    for (i = 0u; i < MAX_CDS_PROPERTIES; i++)
    {
        if (strncmp(property, f_prop_info_table[i].client_prop_id,
                   MAX_CLIENT_PROP_ID_STR_LEN) == 0)
        {
            client_prop_id = &(f_prop_info_table[i].client_prop_id[0]);
            break;
        }
    }

    return client_prop_id;
}

uint32_t TH_GetRegUmsPropIdByClientProp(const char *property)
{
    uint32_t ums_prop_id = UMS_CDS_UNDEFINED_PROP_ID;
    uint32_t i = 0u;


    for (i = 0u; i < MAX_CDS_PROPERTIES; i++)
    {
        if (strncmp(property, f_prop_info_table[i].client_prop_id,
                   MAX_CLIENT_PROP_ID_STR_LEN) == 0)
        {
            ums_prop_id = f_prop_info_table[i].ums_prop_id;
            break;
        }
    }

    return ums_prop_id;
}

uint32_t TH_GetRegUmsPropIdByPropName(const char *qname, const char *qattr)
{
    uint32_t ums_prop_id = UMS_CDS_UNDEFINED_PROP_ID;
    uint32_t i;

    for (i = 0u; i < ARRAY_SIZE(f_prop_info_table); i++)
    {
        if (strncmp(qname, f_prop_info_table[i].qname, MAX_PROP_NAME_LEN + 1u) == 0)
        {
            if (strncmp(qattr, f_prop_info_table[i].qattr,
                        MAX_PROP_NAME_LEN + 1u) == 0)
            {
                ums_prop_id = f_prop_info_table[i].ums_prop_id;
                break;
            }
        }
    }

    return ums_prop_id;
}

void *TH_GetRegisteredContPriv(const char *cont_name)
{
    void *cont_priv = NULL;
    uint32_t i = 0u;

    for (i = 0u; i < MAX_NUM_CONTAINERS; i++)
    {
        if (strncmp(cont_name, (const char *)f_test_info.cont_inst[i].name,
                    MAX_CONTAINER_NAME_LEN) == 0)
        {
            cont_priv = (void *)f_test_info.cont_inst[i].name;
            break;
        }
    }

    return cont_priv;
}

void *TH_GetExternalContPriv(const char *ext_cont_name)
{
    void *cont_priv = NULL;
    uint32_t i;

    /* Check the container name against the list of valid external containers
     * obtained from the test's database file. */
    if (ext_cont_name != NULL)
    {
        for (i = 0u; i < f_num_ext_conts; i++)
        {
            if (strcmp(ext_cont_name, (char *)f_ext_cont_names[i]) == 0)
            {
                cont_priv = (void *)f_ext_cont_names[i];
                break;
            }
        }
    }

    return cont_priv;
}

bool TH_IsExternalContainer(const char *cont)
{
    bool retval = false;
    uint32_t i;

    /* Check the container name against the list of valid external containers
     * obtained from the test's database file. */
    if (cont != NULL)
    {
        for (i = 0u; i < f_num_ext_conts; i++)
        {
            if (strcmp(cont, (char *)f_ext_cont_names[i]) == 0)
            {
                retval = true;
                break;
            }
        }
    }

    return retval;
}

bool TH_IsRegisteredContPriv(void *priv)
{
    uint32_t i = 0u;
    bool retval = false;

    NON_CONST(priv);

    /* Is this an external container ? */
    if (priv == (void *)UMS_CDS_EXT_CONTAINER_PRIV)
    {
        retval = true;
    }
    else
    {
        /* No, so check if this priv corresponds to a registered container */
        if (priv != NULL)
        {
            for (i = 0u; i < MAX_NUM_CONTAINERS; i++)
            {
                if (f_test_info.cont_inst[i].name != NULL)
                {
                    if (strncmp(priv, (const char *)f_test_info.cont_inst[i].name,
                                MAX_CONTAINER_NAME_LEN) == 0)
                    {
                        retval = true;
                        break;
                    }
                }
            }

            if (retval == false)
            {
                /* Is it an external container? */
                retval = TH_IsExternalContainer((const char *)priv);
            }
        }
    }

    return retval;
}

bool TH_IsRegisteredStVarPriv(void *priv)
{
    uint32_t i = 0u;
    bool retval = false;
    void *st_var_priv;

    NON_CONST(priv);

    for (i = 0u; i < MAX_STATE_VARS; i++)
    {
        st_var_priv = (void *)f_test_info.st_var_list[i].st_var_name;
        if (st_var_priv == priv)
        {
            retval = true;
            break;
        }
    }

    return retval;

}

bool TH_IsRegisteredVendorActionPriv(void *priv)
{
    uint32_t i = 0u;
    bool retval = false;
    void *vendor_action_priv;

    NON_CONST(priv);

    for (i = 0u; i < MAX_VENDOR_ACTIONS; i++)
    {
        vendor_action_priv = (void *)(&f_test_info.vendor_action_info[i]);
        if (vendor_action_priv == priv)
        {
            retval = true;
            break;
        }
    }

    return retval;
}

bool TH_GetItemType(IXML_Node *item_node, const char *cont_name, uint32_t *item_type)
{
    uint32_t i = 0u;
    bool retval = false;

    if (NULL != item_type)
    {
        bool failure = false;
        const DOMString node_name;

        node_name = ixmlNode_getNodeName(item_node);

        /* Is this node an external container? */
        if ((strcmp((char *)node_name, "ext_container") == 0) ||
            (strcmp((char *)node_name, "child_ext_container") == 0))
        {
            const DOMString cont_type_str;

            /* we need to get the type string from the item and then
             * look it up in our configured list of types */
            cont_type_str = ixmlElement_getAttribute((IXML_Element *)item_node,
                                                     U("type"));
            if (cont_type_str == NULL)
            {
                DBG(("Container type missing\n"));
                failure = true;
            }
            else
            {
                uint32_t j;

                /* now look up type in our configured list of types */
                for (j = 0u;
                     (j < MAX_NUM_CONT_TYPES) && (retval == false);
                     j++)
                {
                    if (f_test_info.cont_type[j].name != NULL)
                    {
                        if (ustrcmp(f_test_info.cont_type[j].name,
                                    cont_type_str) == 0)
                        {
                            *item_type = f_test_info.cont_type[j].id;
                            retval = true;
                        }
                    }
                }

                if (retval == false)
                {
                    DBG(("Container type %s not configured\n", cont_type_str));
                }
            }
        }
        else if (TH_IsExternalContainer(cont_name) == true)
        {
            retval = LookUpItemType(item_node, item_type);
        }
        else if (cont_name == NULL)
        {
            DBG(("cont_name is NULL for registered container"));
        }
        else
        {
            for (i = 0u;
                 (i < MAX_NUM_CONTAINERS) && (failure == false) && (retval == false);
                 i++)
            {
                if (NULL != f_test_info.cont_inst[i].name)
                {
                    if (strcmp((const char *)f_test_info.cont_inst[i].name,
                               cont_name) == 0)
                    {
                        /* Does this container only contain a single type of object?
                         * i.e. it is bound to a single item type */
                        if (f_test_info.cont_inst[i].bound_item_type !=
                                UMS_CDS_INVALID_ITEM_TYPE)
                        {
                            *item_type = f_test_info.cont_inst[i].bound_item_type;
                            retval = true;
                        }
                        else
                        {
                            retval = LookUpItemType(item_node, item_type);
                        }
                    }
                }
            }
        }
    }

    if (retval == false)
    {
        DBG(("TH_GetItemType failed for container %s\n", cont_name));
    }
    return retval;
}

uint32_t TH_GetRegisteredItemType(const char *item_type_name)
{
    uint32_t item_type = UMS_CDS_INVALID_ITEM_TYPE;
    uint32_t i;

    if (item_type_name != NULL)
    {
        for (i = 0u; i < MAX_NUM_ITEM_TYPES; i++)
        {
            if (f_test_info.item_type[i].name != NULL)
            {
                if (strcmp((const char *)f_test_info.item_type[i].name,
                           item_type_name) == 0)
                {
                    item_type = f_test_info.item_type[i].id;
                    break;
                }
            }
        }
    }

    if (item_type == UMS_CDS_INVALID_ITEM_TYPE)
    {
        DBG(("Item type %s is not registered\n", item_type_name));
    }

    return item_type;
}

uint32_t TH_GetContainerType(const char *cont_type_name)
{
    uint32_t cont_type = UMS_CDS_INVALID_CONT_TYPE;
    uint32_t i;

    if (cont_type_name != NULL)
    {
        for (i = 0u; i < MAX_NUM_ITEM_TYPES; i++)
        {
            if (f_test_info.cont_type[i].name != NULL)
            {
                if (strcmp((const char *)f_test_info.cont_type[i].name,
                           cont_type_name) == 0)
                {
                    cont_type = f_test_info.cont_type[i].id;
                    break;
                }
            }
        }
    }

    if (cont_type == UMS_CDS_INVALID_CONT_TYPE)
    {
        DBG(("Container type %s is not registered\n", cont_type_name));
    }

    return cont_type;
}

void *TH_GetContPriv(const char *cont_name)
{
    uint32_t i = 0u;
    void *priv = NULL;

    if (cont_name != NULL)
    {
        for (i = 0u; i < MAX_NUM_CONTAINERS; i++)
        {
            if (f_test_info.cont_inst[i].name != NULL)
            {
                if (strncmp(cont_name, (const char *)f_test_info.cont_inst[i].name,
                            MAX_CONTAINER_NAME_LEN) == 0)
                {
                    priv = f_test_info.cont_inst[i].name;
                    break;
                }
            }
        }

        if (i == MAX_NUM_CONTAINERS)
        {
            DBG(("Container %s not found", cont_name));
        }
    }
    else
    {
        DBG(("cont_name is NULL\n"));
    }

    return priv;

}

bool TH_ConfigExternalContainers(IXML_Document *doc)
{
    IXML_NodeList *node_list = NULL;
    bool retval;

    node_list = ixmlDocument_getElementsByTagName(doc, U("ext_container"));
    retval = ConfigureExternalContainers(node_list);

    if (retval == true)
    {
        node_list = ixmlDocument_getElementsByTagName(doc, U("child_ext_container"));
        retval = ConfigureExternalContainers(node_list);
    }

    return retval;
}

