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
 *
 *  ums_c_test_callbacks.c : This file contains the UMS client callback function
 *                           implementation.
 *
 *
 */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

#include "CUnit.h"

#include "system_common.h"
#include "systemutil_xml.h"
#include "systemutil_xml_private.h"

#include "ums_test.h"
#include "ums_c_mock.h"
#include "ums_cds.h"
#include "ums_common.h"
#include "ums_cds_callbacks.h"
#include "ums_scp.h"
#include "ustring.h"

#include "ixml.h"

#include "xml_parse_utils.h"

#include "ums_c_test_callbacks.h"
#include "ums_c_mock.h"

#define NULL_VALIDATION(value, retval) \
    do { \
        if(value == NULL)                                                       \
        { \
            DBG(("%s is NULL in file %s line %u\n", #value, __FILE__, __LINE__ )); \
            retval = false; \
        } \
    } while(0)

/* UPnP error codes */
#define UPNP_SOAP_E_ACTION_SUCCESS          0
#define UPNP_SOAP_E_ACTION_FAILED           501

#define MAX_TEST_SESSIONS (2u)

#define MAX_TEST_OBJECT_LISTS (10u)

#define MAX_TEST_OBJECTS (10u)

#define MAX_SORT_ORDERS (1u)

#define MAX_FILTER_HANDLES (1u)

/* Maximum number of read or delete properties */
#define MAX_PROP_UPDATES 5u

#define MAX_SV_BUFSIZE (16u)

#define MIN(a,b) ((a <= b) ? a : b)


/***************/
/* Local Types */
/***************/

/* Structure to store the Test Database information */
struct Test_Db_Info
{
    IXML_Document *database_doc;
    uint32_t testcase_id;
};

/* Structure to Object info returned as the object_handle in get_list_object
   or get_located_object callback */
struct Test_obj_info
{
    IXML_Node *obj_node;
    void *req_priv;
    bool in_use;
};

/* Structure to Object list info returned as the list_handle in get_list callback */
struct Test_get_list_info
{
    IXML_NodeList *list;
    uint32_t start_index;
    uint32_t req_num_items;
    bool in_use;
    void *req_priv;
    struct Test_obj_info obj_list[MAX_TEST_OBJECTS];
};

/* Structure to hold the Object info returned get_located_obj callback */
struct located_object_info
{
    IXML_NodeList *obj_list;
    struct Test_obj_info obj_info;
};

/* Structure to hold the parameters required to validate the parameters
   passed by UMS in Handle cds id callback */
struct handle_cds_id_params
{
    const UMS_String obj_id;
    uint32_t item_type;
    void *payload;
    void *priv;
};

/* Structure to be used as sort handle in callback test_sort_cri_to_order */
struct test_sort_order
{
    bool in_use;
    void *priv;
};

/* Structure to be used as filter handle in callback test_get_def_obj_filter
    and test_create_obj_filter */
struct test_filter_handle
{
    bool in_use;
    void *priv;
};

struct state_var_info
{
    uint32_t cont_id;
    uint32_t st_var_value;
    char st_var_str[MAX_SV_BUFSIZE];
    char st_var_name[UMS_CDS_MAX_SV_NAME_BUFSIZE];
    void *st_var_priv;
};

static struct state_var_info f_st_var_info = {0u};

struct vendor_action_params
{
    SYSTEMUTIL_XML_Node_t action_request;
};
/* Global structure to store all the test database related info */
static struct Test_Db_Info f_test_db_info;

/* Global list to store the objects lists returned in the get list call */
static struct Test_get_list_info f_test_obj_list[MAX_TEST_OBJECT_LISTS];

/* Global list to store the objects returned in the get_located_object call */
static struct located_object_info f_test_located_obj_list[MAX_TEST_OBJECT_LISTS];

/* Incremented when get_ext_cont_info callback is called and decremented when
 * the corresponding free function is called. Allows us to check at the end of a
 * test suite, that everything has been freed. */
static uint32_t f_get_ext_cont_info_count = 0u;

/* Holds details of external container updates, set by a test and to be returned
 * by test_get_updated_ext_conts_cb() callback. */
static const struct UMS_CDS_ExtContainerUpdate *f_ext_cont_updates = NULL;

/* Number of updates held in f_ext_cont_updates */
static uint32_t f_ext_cont_num_updates = 0u;

/* Holds status set by a test and to be returned by test_get_updated_ext_conts_cb()
 * callback. */
static SYSTEM_STATUS f_ext_cont_updates_cb_status = UMS_CDS_CB_STATUS_OK;

/* Incremented when get_updated_ext_conts callback is called and decremented when
 * the corresponding free function is called. Allows us to check at the end of a
 * test suite, that everything has been freed. */
static uint32_t f_get_ext_cont_updates_count = 0u;

/* Global variable which stores the params set by the test case used to validate
   handle cds id callback parameters returned by UMS */
static struct handle_cds_id_params f_handle_cds_id_params =
                                {NULL, UMS_CDS_INVALID_ITEM_TYPE, NULL, NULL};

/* Global list to hold the sort handles */
static struct test_sort_order f_sort_handle_list[MAX_SORT_ORDERS];

/* Global list to hold the filter handles */
static struct test_filter_handle f_filter_handle_list[MAX_FILTER_HANDLES];

/* Holds expected write property values */
static struct th_write_prop f_exp_write_prop[MAX_PROP_UPDATES];

/* Number of expected writes in above array */
static uint32_t f_num_exp_write_prop = 0u;

/* Current expected write index into above array */
static uint32_t f_curr_write_idx = 0u;

/* Holds expected delete property strings */
static char *f_exp_delete_prop[MAX_PROP_UPDATES];

/* Number of expected deletes in above array */
static uint32_t f_num_exp_delete_prop = 0u;

/* Current expected delete index into above array */
static uint32_t f_curr_delete_idx = 0u;

/* Contains expected result of update commit callback */
static bool f_update_commit_exp_res = false;

/* Global variable to store the search criteria callback function
   which can be set by the Test case in case it needs to validate the
   search criteria string */
Test_Search_filter_Cb f_test_search_criteria_cb = NULL;

/* Global variable to store the sort criteria callback function
   which can be set by the Test case in case it needs to validate the
   sort criteria tree */
Test_Sort_criteria_Cb f_test_sort_criteria_cb = NULL;

/* Stores the custom filter processing callback */
UMS_CDS_UpdateCDSFilter f_update_cds_filter_cb = NULL;

/* Contains details of whether browse/search start/end callbacks were invoked. */
static struct th_browse_search_cb_status f_browse_search_cb_status =
{ false, false, false, false };

static struct vendor_action_params f_vendor_action_params;

/* Expected secure key buffer for DestroyObject callback */
static const uint8_t *f_exp_secure_key_buffer = NULL;

/* Expected length of secure key buffer for DestroyObject callback */
static uint32_t f_exp_secure_key_buffer_len = 0u;

/* Static Functions */
static SYSTEM_STATUS GetActionStatus(IXML_Node *node, uint32_t testcase_id,
                                     const char *fun_name, const char* property);
static SYSTEM_STATUS GetDatabaseActionStatus(uint32_t testcase_id,
                                             const char *fun_name);
static SYSTEM_STATUS parseStatus(const DOMString value);
static IXML_NodeList *GetContainerItemNodeList(IXML_Document *doc,
                                               const char *cont_name);
static SYSTEM_STATUS GetContainerActionStatus(IXML_Document *doc,
                                              uint32_t testcase_id,
                                              const char *cont_name,
                                              const char *fun_name);
struct Test_Db_Session_info *GetTestSessionInfo(void);
struct Test_Db_Session_info *FindTestSessionInfo(void *priv);

/** Initialises the global f_test_db_info structure
 *
 *
 */
static void InitTestDbInfo(void)
{
    uint32_t i, j;

    f_test_db_info.database_doc = NULL;
    f_test_db_info.testcase_id = 0u;

    for (i = 0u; i < MAX_TEST_OBJECT_LISTS; i++)
    {
        f_test_obj_list[i].in_use = false;
        f_test_obj_list[i].list = NULL;
        f_test_obj_list[i].req_num_items = 0u;
        f_test_obj_list[i].start_index = 0u;

        for (j = 0u; j < MAX_TEST_OBJECTS; j++)
        {
            f_test_obj_list[i].obj_list[j].in_use = false;
            f_test_obj_list[i].obj_list[j].obj_node = NULL;
            f_test_obj_list[i].obj_list[j].req_priv = NULL;
        }

        f_test_located_obj_list[i].obj_list = NULL;
        f_test_located_obj_list[i].obj_info.in_use = false;
        f_test_located_obj_list[i].obj_info.obj_node = NULL;
        f_test_located_obj_list[i].obj_info.req_priv = false;
    }

    for (i = 0u; i < MAX_SORT_ORDERS; i++)
    {
        f_sort_handle_list[i].in_use = false;
        f_sort_handle_list[i].priv = NULL;
    }

    for (i = 0u; i < MAX_FILTER_HANDLES; i++)
    {
        f_filter_handle_list[i].in_use = false;
        f_filter_handle_list[i].priv = NULL;
    }
}

/**
 * Checks whether a database action has been defined for the current testcase_id
 * and function name . If yes returns the corresponding status defined in XML.
 *  Example action looks like
 *        <is_db_available testcase_id="1" status="failed" />
 *
 *
 * @param [in] testcase_id : the testcase_id of the test being executed
 *
 * @param [in] fun_name : the callback function name.
 *
 *
 * @return UMS_CDS_CB_STATUS_OK : If no action exists for the testcase_id and
 *                                fun_name passed
 * @return UMS_CDS_CB_FAILED : If no action status is "failed"
 *
 * @return UMS_CDS_CB_STATUS_INVALID_PARAM : If action status is "invalid_param"
 *
 * @return UMS_CDS_CB_STATUS_NO_OBJECTS: If action status is "no_objects"
 *
 * */
static SYSTEM_STATUS GetDatabaseActionStatus(uint32_t testcase_id,
                                             const char *fun_name)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_FAILED;
    IXML_Element *element = NULL;
    bool retval = true;

    element = ixmlDocument_getElementById(f_test_db_info.database_doc,
                                          U("database"));
    NULL_VALIDATION(element, retval);

    if (retval == true)
    {
        status = GetActionStatus((IXML_Node *)element, testcase_id, fun_name, NULL);
    }

    return status;
}


/**
 * Checks whether a container action has been defined for the current testcase_id
 * and function name . If yes returns the corresponding status defined in XML.
 *  Example action looks like
 * <container>
 *    <name>TUNER</name>
 *      <testcases>
 *          <sort_criteria_to_order testcase_id="1" status="failed" />
 *      </testcases>
 *
 * @param [in] doc : the pointer to IXML doc referring to test database file.
 * @param [in] container_name : the name of the container
 * @param [in] testcase_id : the testcase_id of the test being executed
 * @param [in] fun_name : the callback function name.
 *
 * @return UMS_CDS_CB_STATUS_OK : If no action exists for the testcase_id and
 *                                fun_name passed
 * @return UMS_CDS_CB_FAILED : If no action status is "failed"
 *
 * @return UMS_CDS_CB_STATUS_INVALID_PARAM : If action status is "invalid_param"
 *
 * @return UMS_CDS_CB_STATUS_NO_OBJECTS: If acion status is "no_objects"
 *
 * */

static SYSTEM_STATUS GetContainerActionStatus(IXML_Document *doc,
                                              uint32_t testcase_id,
                                              const char *cont_name,
                                              const char *fun_name)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_OK;
    bool retval = true;
    IXML_Node *cont_node = NULL;
    IXML_NodeList *child_node_list = NULL;
    IXML_Node *child_node = NULL;
    IXML_NodeList *list = NULL;
    uint32_t len = 0u;
    uint32_t i = 0u;
    const DOMString cont_name_str = NULL;

    list = ixmlDocument_getElementsByTagName(doc, U("container"));
    NULL_VALIDATION(list, retval);

    if ((retval == true) && (cont_name != (const char *)UMS_CDS_EXT_CONTAINER_PRIV))
    {
        len = ixmlNodeList_length(list);

        for (i = 0u; i < len;  i++)
        {
            IXML_Node *text_node = NULL;

            cont_node = ixmlNodeList_item(list, i);
            child_node_list = ixmlDocument_getElementsByTagName((IXML_Document *)cont_node,
                                                            U("name"));
            NULL_VALIDATION(child_node_list, retval);
            if (retval == true)
            {
                child_node = ixmlNodeList_item(child_node_list, 0u);
                NULL_VALIDATION(child_node, retval);
            }

            if (retval == true)
            {
                text_node = ixmlNode_getFirstChild(child_node);
                NULL_VALIDATION(text_node, retval);
            }

            if (retval == true)
            {
                cont_name_str = ixmlNode_getNodeValue(text_node);

                if (NULL != cont_name_str)
                {
                    if (strcmp(cont_name, (const char *)cont_name_str) == 0)
                    {
                        status = GetActionStatus(cont_node, testcase_id,
                                                 fun_name, NULL);
                        ixmlNodeList_free(child_node_list);
                        break;
                    }
                }
                else
                {
                    CU_FAIL("Container Name is NULL !!");
                }
                ixmlNodeList_free(child_node_list);
            }
        }
        ixmlNodeList_free(list);
    }

    return status;
}

/**
 * Returns the action status of an action node
 *  Example action looks like
 *        <is_db_available testcase_id="1" status="failed" [prop="XXX"]/>
 *
 * The property attribute is optional and is only used for callback
 * functions which apply to properties. e.g. we may only want to return
 * fail when reading a particular property.
 *
 * @param [in] node : IXML_Node pointing to the action
 *
 * @param [in] testcase_id : the testcase_id of the test being executed
 *
 * @param [in] fun_name : the callback function name.
 *
 * @param[in] property - optional property name.
 *
 * @return UMS_CDS_CB_STATUS_OK : If no action exists for the testcase_id and
 *                                fun_name passed
 * @return UMS_CDS_CB_FAILED : If no action status is "failed"
 *
 * @return UMS_CDS_CB_STATUS_INVALID_PARAM : If action status is "invalid_param"
 *
 * @return UMS_CDS_CB_STATUS_NO_OBJECTS: If action status is "no_objects"
 *
 * */

static SYSTEM_STATUS GetActionStatus(IXML_Node *node, uint32_t testcase_id,
                                     const char *fun_name, const char* property)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_OK;
    IXML_NamedNodeMap *attr_map = NULL;
    IXML_Node *action_node = NULL;
    uint32_t test_case_id = 0u;
    IXML_NodeList *action_ele_list = NULL;
    uint32_t action_list_len;
    IXML_NodeList *testcase_list = NULL;
    IXML_Node *node_ele = NULL;
    IXML_Node *action_attr = NULL;
    bool retval = true;
    uint32_t i = 0u;

    testcase_list = ixmlDocument_getElementsByTagName((IXML_Document *)node,
                                                      U("testcases"));

    /* testcases are optional */
    if (testcase_list != NULL)
    {
        node_ele = ixmlNodeList_item(testcase_list, 0u);
        action_ele_list = ixmlDocument_getElementsByTagName((IXML_Document *)node_ele,
                                                            (const DOMString)fun_name);
        /* for a particular testcase there may not be an entry for each function */
        if (action_ele_list == NULL)
        {
            retval = false;
        }
    }
    if (retval == true)
    {
        action_list_len = ixmlNodeList_length(action_ele_list);
        for (i = 0u; i < action_list_len; i++)
        {
            action_node = ixmlNodeList_item(action_ele_list, i);
            attr_map = ixmlNode_getAttributes(action_node);
            NULL_VALIDATION(attr_map, retval);

            if (retval == true)
            {
                action_attr = ixmlNamedNodeMap_getNamedItem(attr_map, U("testcase_id"));
                NULL_VALIDATION(action_attr, retval);
            }
            if (retval == true)
            {
                test_case_id = XML_parseUint32(ixmlNode_getNodeValue(action_attr));
            }

            if (test_case_id == testcase_id)
            {
                if (property != NULL)
                {
                    /* check to see if this status should only be returned for a
                     * particular property. */
                    action_node = ixmlNamedNodeMap_getNamedItem(attr_map, U("property"));

                    if (action_node != NULL)
                    {
                        const DOMString test_case_prop_name = ixmlNode_getNodeValue(action_node);

                        if (strcmp(property, (char *)test_case_prop_name) != 0)
                        {
                            /* This status does not apply to this property so just
                               return ok */
                            status = UMS_CDS_CB_STATUS_OK;
                            ixmlNamedNodeMap_free(attr_map);
                            break;
                        }
                    }
                }

                action_node = ixmlNamedNodeMap_getNamedItem(attr_map, U("status"));
                NULL_VALIDATION(action_node, retval);
                if (retval == true)
                {
                    status = parseStatus(ixmlNode_getNodeValue(action_node));

                    ixmlNamedNodeMap_free(attr_map);
                    break;
                }
            }
            ixmlNamedNodeMap_free(attr_map);
        }
        ixmlNodeList_free(action_ele_list);
    }

    ixmlNodeList_free(testcase_list);

    return status;
}

/**
 * Finds the external container in the test's database file and returns the
 * corresponding node and the complete list of external container nodes.
 *
 * @param [in] container_id_str : external container id string.
 *
 * @param [out] ext_cont_list : list of external containers.
 *
 *
 * @param [out] ext_cont_node : external container node.
 *
 * @return true if external container found else false.
 * */
static bool FindExternalContainer(const UMS_String container_id_str,
                                  IXML_NodeList **ext_cont_list,
                                  IXML_Node **ext_cont_node)
{
    bool found_cont = false;
    IXML_NodeList *ext_containers;
    bool retval = true;

    *ext_cont_list = NULL;
    *ext_cont_node = NULL;

    ext_containers = ixmlDocument_getElementsByTagName(f_test_db_info.database_doc,
                                                       U("external_containers"));
    NULL_VALIDATION(ext_containers, retval);
    if (retval == true)
    {
        *ext_cont_node = ixmlNodeList_item(ext_containers, 0u);
        NULL_VALIDATION(*ext_cont_node, retval);

        if (retval == true)
        {
            *ext_cont_list = ixmlElement_getElementsByTagName((IXML_Element *)*ext_cont_node,
                                                              U("ext_container"));
            NULL_VALIDATION(*ext_cont_list, retval);
            if (retval == true)
            {
                uint32_t i;
                uint32_t len = ixmlNodeList_length(*ext_cont_list);

                for (i = 0u; i < len;  i++)
                {
                    IXML_Node *cont_node;
                    const DOMString id;

                    cont_node = ixmlNodeList_item(*ext_cont_list, i);
                    id = ixmlElement_getAttribute((IXML_Element *)cont_node, U("id"));
                    NULL_VALIDATION(id,retval);

                    if (retval == true)
                    {
                        if (strcmp((const char *)id, (const char *)container_id_str) == 0)
                        {
                            *ext_cont_node = cont_node;
                            found_cont = true;
                            break;
                        }
                    }
                }
            }
        }
        ixmlNodeList_free(ext_containers);
    }

    if (found_cont == false)
    {
        if (*ext_cont_list != NULL)
        {
            ixmlNodeList_free(*ext_cont_list);
        }

        if (ext_cont_node != NULL)
        {
            *ext_cont_node = NULL;
        }
    }

    return found_cont;
}

/**
 * Returns the Nodelist of the items of a particular container
 *
 * @param [in] doc : IXML_Document pointing to the database
 *
 * @param [in] cont_name : the container name.
 *
 *
 * @return IXML_NodeList *: pointer to the nodelist if successfull
 *
 * @return NULL : If failed to retrieve the nodelist
 *
 * */
static IXML_NodeList *GetContainerItemNodeList(IXML_Document *doc,
                                               const char *cont_name)
{
    IXML_NodeList *list = NULL;
    IXML_NodeList *ret_list = NULL;
    IXML_NodeList *child_node_list = NULL;
    uint32_t len = 0u;
    uint32_t i = 0u;
    IXML_Node *cont_node;
    IXML_Node *child_node;
    bool retval = true;
    const DOMString cont_name_str = NULL;

    if (TH_IsExternalContainer(cont_name) == true)
    {
        IXML_NodeList *ext_cont_list;
        IXML_Node *ext_cont_node;

        if (FindExternalContainer((const UMS_String)cont_name,
                                  &ext_cont_list,
                                  &ext_cont_node) == true)
        {
            ret_list = ixmlElement_getElementsByTagName((IXML_Element *)ext_cont_node,
                                                         U("item"));
            ixmlNodeList_free(ext_cont_list);
        }
    }
    else
    {
        list = ixmlDocument_getElementsByTagName(doc, U("container"));
        NULL_VALIDATION(list, retval);

        if (retval == true)
        {
            len = ixmlNodeList_length(list);

            for (i = 0u; i < len;  i++)
            {
                cont_node = ixmlNodeList_item(list, i);

                child_node_list = ixmlDocument_getElementsByTagName((IXML_Document *)cont_node,
                                                                    U("name"));
                NULL_VALIDATION(child_node_list, retval);
                if (retval == true)
                {
                    IXML_Node *text_node;

                    child_node = ixmlNodeList_item(child_node_list, 0u);
                    text_node = ixmlNode_getFirstChild(child_node);
                    cont_name_str = ixmlNode_getNodeValue(text_node);

                    if (NULL != cont_name_str)
                    {
                        if (strcmp(cont_name, (const char *)cont_name_str) == 0)
                        {
                            ret_list = ixmlDocument_getElementsByTagName((IXML_Document *)cont_node,
                                                                         U("item"));
                            ixmlNodeList_free(child_node_list);
                            break;
                        }
                    }
                    else
                    {
                        CU_FAIL("Container Name is Null !!!");
                    }
                }
                ixmlNodeList_free(child_node_list);
            }
            ixmlNodeList_free(list);
        }
    }

    return ret_list;
}

/**
 * Returns the Nodelist of the items within a particular container.
 *
 * @param [in] doc : IXML_Document pointing to the database.
 *
 * @param [in] cont_name : the container name.
 *
 *
 * @return IXML_NodeList *: pointer to the nodelist if successful.
 *
 * @return NULL : If failed to retrieve the nodelist.
 *
 * */
static IXML_NodeList *GetExtContainerList(IXML_Document *doc,
                                          const char *cont_name)
{
    IXML_NodeList *list = NULL;
    IXML_NodeList *ret_list = NULL;
    IXML_NodeList *child_node_list = NULL;
    uint32_t len = 0u;
    uint32_t i = 0u;
    IXML_Node *cont_node;
    IXML_Node *child_node;
    bool retval = true;
    const DOMString cont_name_str = NULL;

    if (TH_IsExternalContainer(cont_name) == false)
    {
        list = ixmlDocument_getElementsByTagName(doc, U("container"));
        NULL_VALIDATION(list, retval);

        if (retval == true)
        {
            len = ixmlNodeList_length(list);

            for (i = 0u; i < len;  i++)
            {
                cont_node = ixmlNodeList_item(list, i);

            /* get the name of this container and see if it matches the one we
             * are looking for. */
                child_node_list = ixmlDocument_getElementsByTagName((IXML_Document *)cont_node,
                                                                    U("name"));
                NULL_VALIDATION(child_node_list, retval);
                if (retval == true)
                {
                    IXML_Node *text_node;

                    child_node = ixmlNodeList_item(child_node_list, 0u);
                    text_node = ixmlNode_getFirstChild(child_node);
                    cont_name_str = ixmlNode_getNodeValue(text_node);

                    if (NULL != cont_name_str)
                    {
                        if (strcmp(cont_name, (const char *)cont_name_str) == 0)
                        {
                        /* return the list of external container nodes that this
                         * container node has */
                            ret_list = ixmlDocument_getElementsByTagName((IXML_Document *)cont_node,
                                                                         U("ext_container"));
                            ixmlNodeList_free(child_node_list);
                            break;
                        }
                    }
                    else
                    {
                        CU_FAIL("Container Name is Null !!!");
                    }
                }
                ixmlNodeList_free(child_node_list);
            }
            ixmlNodeList_free(list);
        }
    }
    else
    {
        /* external container */
        ret_list = ixmlDocument_getElementsByTagName(doc, U("child_ext_container"));
    }

    return ret_list;
}

/**
 * Returns a node containing the properties for a particular container
 *
 * @param [in] doc : IXML_Document pointing to the database
 *
 * @param [in] cont_name : the container name.
 *
 *
 * @return Node containing container properties
 *
 * @return NULL : If failed to retrieve the nodelist
 *
 * */
static IXML_Node *GetContainerPropertiesNode(IXML_Document *doc,
                                             const char *cont_name)
{
    IXML_NodeList *list = NULL;
    IXML_NodeList *child_node_list = NULL;
    uint32_t len = 0u;
    uint32_t i = 0u;
    IXML_Node *cont_node;
    IXML_Node *child_node;
    IXML_Node *prop_node = NULL;
    bool retval = true;
    const DOMString cont_name_str = NULL;

    list = ixmlDocument_getElementsByTagName(doc, U("container"));
    NULL_VALIDATION(list, retval);

    if (retval == true)
    {
        len = ixmlNodeList_length(list);

        for (i = 0u; i < len;  i++)
        {
            cont_node = ixmlNodeList_item(list, i);

            child_node_list = ixmlElement_getElementsByTagName((IXML_Element *)cont_node,
                                                                U("name"));
            NULL_VALIDATION(child_node_list, retval);
            if (retval == true)
            {
                IXML_Node *text_node;

                child_node = ixmlNodeList_item(child_node_list, 0u);
                text_node = ixmlNode_getFirstChild(child_node);
                cont_name_str = ixmlNode_getNodeValue(text_node);

                if (NULL != cont_name_str)
                {
                    if (strcmp(cont_name, (const char *)cont_name_str) == 0)
                    {
                        IXML_NodeList *cont_prop_list;

                        cont_prop_list = ixmlElement_getElementsByTagName(
                                                   (IXML_Element *)cont_node,
                                                   U("container_properties"));

                        /* we should only have 1 set of container properties */
                        if (ixmlNodeList_length(cont_prop_list) != 1u)
                        {
                            CU_FAIL("Invalid number of container properties");
                            prop_node = NULL;
                        }
                        else
                        {
                            prop_node = ixmlNodeList_item(cont_prop_list, 0u);
                        }

                        ixmlNodeList_free(cont_prop_list);
                        ixmlNodeList_free(child_node_list);
                        break;
                    }
                }
                else
                {
                    CU_FAIL("Container Name is Null !!!");
                }
            }
            ixmlNodeList_free(child_node_list);
        }
        ixmlNodeList_free(list);
    }
    return prop_node;
}

/**
 * Retrieves the property value of an item
 *
 * @param [in] item_node : the IXML_Node pointing to an item
 * @param [in] client_prop_id : The client_prop_id string of the property requested
 * @param [in/out] prop_value_buffer : buffer to store the property value
 * @param [in] buffer_length : size of the buffer
 *
 *
 * @return callback status
 *
 * */

static SYSTEM_STATUS GetItemProperty(IXML_Node *item_node, const char *client_prop_id,
                                     uint32_t instance, uint8_t *prop_value_buffer,
                                     uint32_t buffer_length)
{
    IXML_NodeList *item_prop_list = NULL;
    IXML_NamedNodeMap *attr_map = NULL;
    IXML_Node *prop_node = NULL;
    SYSTEM_STATUS retval = UMS_CDS_CB_STATUS_FAILED;
    bool valid = true;
    char prop_name[MAX_PROP_NAME_LEN + 1u] = {0};
    char prop_attr[MAX_ATTR_NAME_LEN + 1u] = {0};
    const char *temp_buf = NULL;
    uint32_t diff_len = 0u;
    const UMS_String prop_string;
    uint32_t copy_len = 0u;
    uint32_t attr_value_len = 0u;
    ALLOW_POINTER_ARITHMETIC();

    /* Split the client_prop_id to prop_name and attr_name separated by '@' */
    temp_buf = strrchr(client_prop_id, '@');
    if (temp_buf != NULL)
    {
        diff_len = temp_buf - client_prop_id;
        strncpy(prop_name, client_prop_id, (size_t)diff_len);

        strncpy(prop_attr, (temp_buf + 1), MAX_ATTR_NAME_LEN);
    }
    else
    {
        strncpy(prop_name, client_prop_id, MAX_PROP_NAME_LEN);
    }

    item_prop_list = ixmlDocument_getElementsByTagName((IXML_Document *)item_node,
                                                      (const DOMString)prop_name);

    /* if property is not present then return skip */
    if (item_prop_list == NULL)
    {
        retval = UMS_CDS_CB_STATUS_SKIP;
        valid = false;
    }

    if (valid == true)
    {
        prop_node = ixmlNodeList_item(item_prop_list, instance);
        NULL_VALIDATION(prop_node, valid);

        if (valid == true)
        {
            if (prop_attr[0] != 0)
            {
                attr_map = ixmlNode_getAttributes(prop_node);
                NULL_VALIDATION(attr_map, valid);

                if (valid == true)
                {
                    prop_node = ixmlNamedNodeMap_getNamedItem(attr_map,
                                                              (const DOMString)prop_attr);
                    /* if property is not present then return skip */
                    if (prop_node == NULL)
                    {
                        retval = UMS_CDS_CB_STATUS_SKIP;
                        valid = false;
                    }
                }
            }
            else
            {
                prop_node = ixmlNode_getFirstChild(prop_node);
                NULL_VALIDATION(prop_node, valid);
            }
        }

        if (valid == true)
        {
            prop_string = ixmlNode_getNodeValue(prop_node);
            NULL_VALIDATION(prop_string, valid);
            if ((prop_string != NULL) && (prop_string[0] != 0u))
            {
                attr_value_len = ustrlen(prop_string);
                copy_len = ((buffer_length >= attr_value_len) ? buffer_length :
                             attr_value_len);

                memcpy((void *)prop_value_buffer, (const void *)prop_string,
                       (size_t)copy_len);
                retval = UMS_CDS_CB_STATUS_OK;
            }
        }
    }
    return retval;
}

/**
 * Converts status string to SYSTEM_STATUS
 *
 * @param [in] value : status string such as "failed" , "invalid_param" etc
 *
 *
 * @return SYSTEM_STATUS : corresponding CDS CB Status values.
 *
 *
 * */

static SYSTEM_STATUS parseStatus(const DOMString value)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_OK;

    if (value != NULL)
    {
        if (ustrcasecmp(U("ok"), value) == 0)
        {
            status = UMS_CDS_CB_STATUS_OK;
        }
        else if (ustrcasecmp(U("failed"), value) == 0)
        {
            status = UMS_CDS_CB_STATUS_FAILED;
        }
        else if (ustrcasecmp(U("invalid_param"), value) == 0)
        {
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
        else if (ustrcasecmp(U("no_objects"), value) == 0)
        {
            status = UMS_CDS_CB_STATUS_NO_OBJECTS;
        }
        else if (ustrcasecmp(U("no_such_object"), value) == 0)
        {
            status = UMS_CDS_CB_NO_SUCH_OBJECT;
        }
        else if (ustrcasecmp(U("invalid_search"), value) == 0)
        {
            status = UMS_CDS_CB_STATUS_INVALID_SEARCH;
        }
        else if (ustrcasecmp(U("invalid_sort"), value) == 0)
        {
            status = UMS_CDS_CB_STATUS_INVALID_SORT;
        }
        else if (ustrcasecmp(U("read_only"), value) == 0)
        {
            status = UMS_CDS_CB_STATUS_READ_ONLY;
        }
        else if (ustrcasecmp(U("invalid_value"), value) == 0)
        {
            status = UMS_CDS_CB_STATUS_INVALID_VALUE;
        }
        else if (ustrcasecmp(U("skip"), value) == 0)
        {
            status = UMS_CDS_CB_STATUS_SKIP;
        }
        else
        {
            DBG(("\nAction status value passed = %s\n", value));
            CU_FAIL("Invalid action status !!");
        }
    }
    return status;
}

/**
 * Frees the entry in the list of located objects to be re-used
 *
 * @param list_entry : List entry to be freed
 *
 * @return true : If successfully freed the list handle.
 * @return false : If failed to free the list handle
 *
 * */

static bool FreeLocatedObjHandle(struct located_object_info *list_entry)
{
    bool retval = false;

    if ((NULL != list_entry) && (list_entry->obj_info.in_use == true))
    {
        if (NULL != list_entry->obj_list)
        {
            ixmlNodeList_free(list_entry->obj_list);
            list_entry->obj_list = NULL;
        }
        list_entry->obj_info.in_use = false;
        list_entry->obj_info.obj_node = NULL;
        retval = true;
    }
    return retval;
}

/**
 * Check if the object handle points to a located object, if yes release the
 * object from the list
 *
 * @param object : Object handle
 *
 * @return true : If the object handle points to a located object
 * @return false : If the object handle doesn't point to a located object
 * */
static bool CheckLocatedObjAndFree(UMS_CDS_OBJECT_HANDLE object)
{
    uint32_t i = 0u;
    IXML_Node *node;
    bool retval = false;
    struct Test_obj_info *obj_handle;

    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
    obj_handle = (struct Test_obj_info *)object;

    node = obj_handle->obj_node;

    for (i = 0u; i < MAX_TEST_OBJECT_LISTS; i++)
    {

        if ((f_test_located_obj_list[i].obj_info.in_use == true) &&
            (f_test_located_obj_list[i].obj_info.obj_node == node))
        {
            retval = FreeLocatedObjHandle(&f_test_located_obj_list[i]);
            break;
        }
    }
    return retval;
}


/**
 * Gets an entry in the free list of objects to be used as the list handle
 *
 * @return Test_get_list_info * : If a free test object list handle was retrieved
 *
 * @return NULL : If all entries are in use.
 *
 * */
static struct Test_get_list_info *GetListHandle(void)
{
    uint32_t i = 0u;
    struct Test_get_list_info *list_entry = NULL;

    for (i = 0u; i < MAX_TEST_OBJECT_LISTS; i++)
    {
        if (f_test_obj_list[i].in_use == false)
        {
            f_test_obj_list[i].in_use = true;
            list_entry = &f_test_obj_list[i];
            break;
        }
    }

    if (NULL == list_entry)
    {
        CU_FAIL("All object lists are in use ");
    }

    return list_entry;
}

/**
 * Frees the entry in the free list of objects to be re-used
 *
 * @param list_entry : List entry to be freed
 *
 * @return true : If successfully freed the list handle.
 * @return false : If failed to free the list handle
 *
 * */

static bool FreeListHandle(struct Test_get_list_info *list_entry)
{
    bool retval = false;
    uint32_t i;

    if ((NULL != list_entry) && (list_entry->in_use == true))
    {
        if (NULL != list_entry->list)
        {
            ixmlNodeList_free(list_entry->list);
            list_entry->list = NULL;
        }
        list_entry->in_use = false;
        list_entry->start_index = 0u;
        list_entry->req_num_items = 0u;
        list_entry->req_priv = NULL;
        retval = true;
        for (i = 0u; i < MAX_TEST_OBJECTS; i++)
        {
            if (list_entry->obj_list[i].obj_node  != NULL)
            {
                DBG(("List is being released before freeing all the objects "));
                retval = false;
            }
            list_entry->obj_list[i].obj_node = NULL;
            list_entry->obj_list[i].req_priv = NULL;
        }
    }
    else
    {
        CU_FAIL("Trying to free a List not in use or NULL");
    }

    return retval;
}

/**
 * Gets an entry in the free list of objects to be used as the object handle
 *
 * @return struct Test_obj_info * : If a free test object handle was retrieved
 *
 * @return NULL : If all entries are in use.
 *
 * */
static struct Test_obj_info *GetObjHandle(struct Test_get_list_info *obj_list)
{
    uint32_t i = 0u;
    struct Test_obj_info *obj_entry = NULL;

    for (i = 0u; i < MAX_TEST_OBJECTS; i++)
    {
        if (obj_list->obj_list[i].in_use == false)
        {
            obj_list->obj_list[i].in_use = true;
            obj_entry = &obj_list->obj_list[i];
            break;
        }
    }

    if (NULL == obj_entry)
    {
        CU_FAIL("All objects are in use ");
    }

    return obj_entry;
}

/**
 * Frees the entry in the free list of objects to be re-used
 *
 * @param list_entry : List entry to be freed
 *
 * @return true : If successfully freed the list handle.
 * @return false : If failed to free the list handle
 *
 * */

static bool FreeObjHandle(UMS_CDS_OBJECT_HANDLE object)
{
    bool retval = false;
    struct Test_obj_info *obj_handle;

    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
    obj_handle = (struct Test_obj_info *)object;

    /* First check whether the object handle was passed in get_located_object
       callback */
    retval = CheckLocatedObjAndFree(object);

    /* Else it would be passed in get_list_object so just free it */
    if (retval == false)
    {
        if (obj_handle->in_use == true)
        {
            obj_handle->in_use = false;
            obj_handle->obj_node = NULL;
            obj_handle->req_priv = NULL;
            retval = true;
        }
        else
        {
            CU_FAIL("Trying to Free an object handle not in use");
        }
    }
    return retval;
}

/**
 * Gets an entry in the free list of located objects
 *
 * @return located_object_info * : If a free test located object handle was retrieved
 *
 * @return NULL : If all entries are in use.
 *
 * */
static struct located_object_info *GetLocatedObjectHandle(void)
{
    uint32_t i = 0u;
    struct located_object_info *list_entry = NULL;

    for (i = 0u; i < MAX_TEST_OBJECT_LISTS; i++)
    {
        if (f_test_located_obj_list[i].obj_info.in_use == false)
        {
            f_test_located_obj_list[i].obj_info.in_use = true;
            list_entry = &f_test_located_obj_list[i];
            break;
        }
    }

    if (NULL == list_entry)
    {
        CU_FAIL("All object lists are in use ");
    }

    return list_entry;
}

/**
 * Gets an entry in the free list of sort handles
 *
 * @return test_sort_order * : If a free sort handle was retrieved
 *
 * @return NULL : If all entries are in use.
 *
 * */
static struct test_sort_order *GetSortHandle(void)
{
    uint32_t i = 0u;
    struct test_sort_order *list_entry = NULL;

    for (i = 0u; i < MAX_SORT_ORDERS; i++)
    {
        if (f_sort_handle_list[i].in_use == false)
        {
            f_sort_handle_list[i].in_use = true;
            list_entry = &f_sort_handle_list[i];
            break;
        }
    }

    if (NULL == list_entry)
    {
        CU_FAIL("All sort handles are in use ");
    }

    return list_entry;
}

/**
 * Frees the entry in the free list of sort handles to be re-used
 *
 * @param handle : handle to be freed
 *
 * @return true : If successfully freed the Sort handle.
 * @return false : If failed to free the Sort handle
 *
 * */

static bool FreeSortHandle(UMS_CDS_SORT_ORDER handle)
{
    bool retval = false;
    struct test_sort_order *sort_handle;

    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
    sort_handle = (struct test_sort_order*)handle;

    if (sort_handle->in_use == true)
    {
        sort_handle->in_use = false;
        sort_handle->priv = NULL;
        retval = true;
    }
    else
    {
        CU_FAIL("Trying to Free a sort handle not in use");
    }

    return retval;
}

/**
 * Gets an entry in the free list of filter handles
 *
 * @return test_filter_handle * : If a free filter handle was retrieved
 *
 * @return NULL : If all entries are in use.
 *
 * */
static struct test_filter_handle *GetFilterHandle(void)
{
    uint32_t i = 0u;
    struct test_filter_handle *list_entry = NULL;

    for (i = 0u; i < MAX_FILTER_HANDLES; i++)
    {
        if (f_filter_handle_list[i].in_use == false)
        {
            f_filter_handle_list[i].in_use = true;
            list_entry = &f_filter_handle_list[i];
            break;
        }
    }

    if (NULL == list_entry)
    {
        CU_FAIL("All filter handles are in use ");
    }

    return list_entry;
}

/**
 * Frees the entry in the free list of filter handles to be re-used
 *
 * @param handle : handle to be freed
 *
 * @return true : If successfully freed the Filter handle.
 * @return false : If failed to free the Filter handle
 *
 * */

static bool FreeFilterHandle(UMS_CDS_FILTER_HANDLE handle)
{
    bool retval = false;
    struct test_filter_handle *fltr_handle;

    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
    fltr_handle = (struct test_filter_handle*)handle;

    if (fltr_handle->in_use == true)
    {
        fltr_handle->in_use = false;
        fltr_handle->priv = NULL;
        retval = true;
    }
    else
    {
        CU_FAIL("Trying to Free a filter handle not in use");
    }

    return retval;
}

/**
 * Check if all the memory allocated by UMS mock client in various callbacks
 * has been successfully released by UMS
 *
 *
 * @return true : If all memory has been freed.
 * @return false : If any part of memory is left unfreed.
 *
 * */
static bool IsMemoryFreed(void)
{
    uint32_t i;
    bool retval = true;
    bool list_freed = true;
    bool located_objs_freed = true;
    bool sort_orders_freed = true;
    bool filter_handles_freed = true;

    /* Check all the object lists are freed */
    for (i = 0u; i < MAX_TEST_OBJECT_LISTS; i++)
    {
        if ((f_test_obj_list[i].in_use == true) &&
            (f_test_obj_list[i].list != NULL))
        {
            DBG(("The object lists are not completely freed\n "));
            list_freed = false;
            break;
        }
    }

    /* Check all located objects  are freed */
    for (i = 0u; i < MAX_TEST_OBJECT_LISTS; i++)
    {
        if ((f_test_located_obj_list[i].obj_info.in_use == true) &&
            (f_test_located_obj_list[i].obj_list != NULL))
        {
            DBG(("The located object lists are not completely freed\n "));
            located_objs_freed = false;
            break;
        }
    }

    /* Check all sort orders are freed */
    for (i = 0u; i < MAX_SORT_ORDERS; i++)
    {
        if ((f_sort_handle_list[i].in_use == true) &&
            (f_sort_handle_list[i].priv != NULL))
        {
            DBG(("The sort orders are not completely freed\n "));
            sort_orders_freed = false;
            break;
        }
    }

    /* Check all filter handles are freed */
    for (i = 0u; i < MAX_FILTER_HANDLES; i++)
    {
        if ((f_filter_handle_list[i].in_use == true) &&
            (f_filter_handle_list[i].priv != NULL))
        {
            DBG(("The filter handles are not completely freed\n "));
            filter_handles_freed = false;
            break;
        }
    }

    if ((list_freed == false) || (located_objs_freed == false) ||
        (sort_orders_freed == false) || (filter_handles_freed == false))
    {
        retval = false;
    }

    if (f_get_ext_cont_info_count != 0u)
    {
        DBG(("Ext container info not completely freed\n "));
        retval = false;
    }

    if (f_get_ext_cont_updates_count != 0u)
    {
        DBG(("Ext container updates not completely freed\n "));
        retval = false;
    }

    return retval;
}

static void test_browse_start(void *priv)
{
    UNUSED(priv);

    f_browse_search_cb_status.start_browse_cb_called = true;
}

static void test_browse_end(void *priv)
{
    UNUSED(priv);

    f_browse_search_cb_status.end_browse_cb_called = true;
}

static void test_search_start(void *priv)
{
    UNUSED(priv);

    f_browse_search_cb_status.start_search_cb_called = true;
}

static void test_search_end(void *priv)
{
    UNUSED(priv);

    f_browse_search_cb_status.end_search_cb_called = true;
}

static uint32_t test_update_object_start(UMS_CDS_OBJECT_HANDLE object,
                                         void *priv,
                                         const uint8_t *secure_key_buffer,
                                         uint32_t secure_key_buffer_len)
{
    SYSTEM_STATUS status;
    uint32_t upnp_err_code = UPNP_SOAP_E_ACTION_FAILED;
    UNUSED(priv);

    status = GetDatabaseActionStatus(f_test_db_info.testcase_id,
                                     "updateobjectstart");

    if (status == UMS_CDS_CB_STATUS_OK)
    {
        if ((f_exp_secure_key_buffer == NULL) && (secure_key_buffer != NULL))
        {
            CU_FAIL("secure_key_buffer not NULL");
        }
        else if ((f_exp_secure_key_buffer != NULL) && (secure_key_buffer == NULL))
        {
            CU_FAIL("secure_key_buffer is NULL");
        }
        else if (secure_key_buffer_len != f_exp_secure_key_buffer_len)
        {
            CU_FAIL("not expected secure_key_buffer_len");
        }
        else if (memcmp(f_exp_secure_key_buffer, secure_key_buffer,
                        f_exp_secure_key_buffer_len) != 0)
        {
            CU_FAIL("not expected contents for secure_key_buffer");
        }
        else
        {
            upnp_err_code = UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }

    return upnp_err_code;
}

static uint32_t test_update_commit_start(UMS_CDS_OBJECT_HANDLE object,
                                         void *priv,
                                         bool commit)
{
    SYSTEM_STATUS status;
    uint32_t upnp_err_code = UPNP_SOAP_E_ACTION_FAILED;

    UNUSED(priv);

    status = GetDatabaseActionStatus(f_test_db_info.testcase_id,
                                     "updateobjectcommit");

    if (status == UMS_CDS_CB_STATUS_OK)
    {
        CU_ASSERT_EQUAL(commit, f_update_commit_exp_res);
        upnp_err_code = UPNP_SOAP_E_ACTION_SUCCESS;
    }

    return upnp_err_code;
}

static SYSTEM_STATUS test_is_db_avail(void *priv, bool *db_is_available)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    bool retval;

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {

        status = GetDatabaseActionStatus(f_test_db_info.testcase_id,
                                         "is_db_available");

        if (UMS_CDS_CB_STATUS_OK == status)
        {
            *db_is_available = true;
        }
        else
        {
            *db_is_available = false;
        }
    }
    else
    {
        CU_FAIL(" Invalid priv data passed in test_is_db_avail callback \n");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return status;
}

static SYSTEM_STATUS test_sort_cri_to_order(const struct UMS_CDS_SortCriteria *sort_criteria,
                                            void *priv,
                                            UMS_CDS_FILTER_HANDLE object_filter,
                                            UMS_CDS_SORT_ORDER *sort_order)
{
    SYSTEM_STATUS status;
    bool retval;
    struct test_sort_order *sort_handle = NULL;

    NON_CONST(sort_criteria);
    NON_CONST(priv);

    CU_ASSERT_NOT_EQUAL(sort_criteria, NULL);
    CU_ASSERT_NOT_EQUAL(sort_order, NULL);
    CU_ASSERT_NOT_EQUAL(object_filter, UMS_CDS_NULL_FILTER_HANDLE);

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        status = GetContainerActionStatus(f_test_db_info.database_doc,
                                          f_test_db_info.testcase_id,
                                          (char *)priv,
                                          "sort_criteria_to_order");

        if (status == UMS_CDS_CB_STATUS_OK)
        {
            if (f_test_sort_criteria_cb != NULL)
            {
                (*f_test_sort_criteria_cb)(sort_criteria);
            }
            sort_handle = GetSortHandle();
            if (NULL != sort_handle)
            {
                sort_handle->priv = priv;
                ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
                *sort_order = (UMS_CDS_SORT_ORDER)sort_handle;
            }
            else
            {
                DBG(("Failed to get the sort order"));
                status = UMS_CDS_CB_STATUS_FAILED;
            }
        }
    }
    else
    {
        CU_FAIL(" Invalid priv data passed in test_sort_cri_to_order callback \n");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return status;

}

static SYSTEM_STATUS test_free_sort_order(UMS_CDS_SORT_ORDER sort_order,
                                          void *priv)
{
    SYSTEM_STATUS status;
    bool retval;
    struct test_sort_order *sort_handle;

    retval = TH_IsRegisteredContPriv(priv);
    if (retval == true)
    {
        ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
        sort_handle = (struct test_sort_order *)sort_order;

        if ((sort_handle->in_use == true) && (sort_handle->priv == priv))
        {
            retval = FreeSortHandle(sort_order);
            CU_ASSERT_EQUAL(retval, true);

            status = GetContainerActionStatus(f_test_db_info.database_doc,
                                              f_test_db_info.testcase_id,
                                              (char *)priv,
                                              "freesortorder");
        }
        else
        {
            CU_FAIL(" Invalid sort handle passed in test_free_sort_order callback \n");
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        CU_FAIL(" Invalid priv data passed in test_free_sort_order callback \n");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return status;

}

static SYSTEM_STATUS test_get_list(const struct UMS_CDS_GetListParams *params,
                                   uint32_t *total_num_items,
                                   uint32_t *actual_num_items,
                                   UMS_CDS_LIST_HANDLE *list)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_FAILED;
    const char *cont_name = (const char *)params->cont_priv;
    IXML_NodeList *obj_list = NULL;
    uint32_t list_len = 0u;
    bool retval = true;
    bool reg_cont;
    uint32_t diff_len = 0u;
    struct Test_get_list_info *list_handle = NULL;

    reg_cont = TH_IsRegisteredContPriv(params->cont_priv);

    if (reg_cont == true)
    {
        /* This is a registered container */
        status = GetContainerActionStatus(f_test_db_info.database_doc,
                                          f_test_db_info.testcase_id,
                                          cont_name,
                                          "getlist");
    }
    else
    {
        /* This is an external container so just default to ok */
        status = UMS_CDS_CB_STATUS_OK;
    }

    if (status == UMS_CDS_CB_STATUS_OK)
    {
        /* This list will be used as the list handle and will be released
         * in the free list call.
         *
         * Are we requesting items or external containers? */
        if (params->list_object_type == UMS_CDS_OT_ITEM)
        {
            obj_list = GetContainerItemNodeList(f_test_db_info.database_doc,
                                                cont_name);
        }
        else
        {
            obj_list = GetExtContainerList(f_test_db_info.database_doc,
                                           cont_name);
        }

        list_len = ixmlNodeList_length(obj_list);

        if ((list_len > params->start_index) && (params->req_num_objs != 0u))
        {
            list_handle = GetListHandle();
            NULL_VALIDATION(list_handle, retval);

            if (NULL != list_handle)
            {
                *total_num_items = list_len;
                diff_len = list_len - params->start_index;
                *actual_num_items = MIN(diff_len, params->req_num_objs);

                list_handle->list = obj_list;
                list_handle->start_index = params->start_index;
                list_handle->req_num_items = *actual_num_items;
                list_handle->req_priv = params->cont_priv;

                ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
                *list = (UMS_CDS_LIST_HANDLE)list_handle;
            }
            else
            {
                status = UMS_CDS_CB_STATUS_FAILED;
            }
        }
        else
        {
            *actual_num_items = 0u;
            *total_num_items = list_len;
            ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
            *list = (UMS_CDS_LIST_HANDLE)UMS_CDS_NULL_LIST_HANDLE;
        }
    }

    return status;
}

static SYSTEM_STATUS test_free_list(UMS_CDS_LIST_HANDLE list_handle,
                                    void *priv)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_OK;
    struct Test_get_list_info *node_list;
    bool retval = false;

    retval = TH_IsRegisteredContPriv(priv);
    if (retval == true)
    {
        ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
        node_list = (struct Test_get_list_info *)list_handle;

        if ((list_handle != UMS_CDS_NULL_LIST_HANDLE) && (node_list->req_priv == priv))
        {
            /* Free the list irrespective of the action status */
            retval = FreeListHandle(node_list);
            CU_ASSERT_EQUAL(retval, true);
        }
        else
        {
            CU_FAIL("Invalid list handle passed in free_list \n");
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }

        if (status == UMS_CDS_CB_STATUS_OK)
        {
            status = GetContainerActionStatus(f_test_db_info.database_doc,
                                              f_test_db_info.testcase_id,
                                              (char *)priv,
                                              "freelist");
        }
    }
    else
    {
        CU_FAIL(" Invalid priv data passed in test_free_list callback \n");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return status;

}

static SYSTEM_STATUS test_get_num_list_obj(UMS_CDS_LIST_HANDLE list_handle,
                                           void *priv,
                                           uint32_t *num_obj)
{
    bool retval;
    SYSTEM_STATUS status;
    struct Test_get_list_info *list_info;

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
        list_info = (struct Test_get_list_info *)list_handle;

        if ((list_info->in_use == true) && (list_info->req_priv == priv))
        {
            status = GetContainerActionStatus(f_test_db_info.database_doc,
                                              f_test_db_info.testcase_id,
                                              (char *)priv,
                                              "getlistobject");

            if (status == UMS_CDS_CB_STATUS_OK)
            {
                /* The list stored in the list_info would contain the entire list
                   but the object_index passed in this call may be within the
                   fliltered list . So we consider the object_index from the start_index
                   that was stored in the list_info when the list was requested */

                if (list_info->list != NULL)
                {
                    *num_obj = ixmlNodeList_length(list_info->list);
                    status = UMS_CDS_CB_STATUS_OK;
                }
                else
                {
                    CU_FAIL("Invalid list handle passed ");
                    status = UMS_CDS_CB_STATUS_INVALID_PARAM;
                }
            }
        }
        else
        {
            CU_FAIL(" Invalid list handle passed in get_num_list_obj callback \n");
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        CU_FAIL(" Invalid priv data passed in get_num_list_obj callback \n");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    return status;

}

static SYSTEM_STATUS test_get_list_obj(UMS_CDS_LIST_HANDLE list_handle,
                                       uint32_t object_index,
                                       void *priv,
                                       UMS_CDS_OBJECT_HANDLE *object,
                                       uint32_t *object_type)
{
    SYSTEM_STATUS status;
    struct Test_get_list_info *list_info;
    uint32_t list_len;
    uint32_t actual_index;
    struct Test_obj_info *obj_handle;
    bool retval;

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
        list_info = (struct Test_get_list_info *)list_handle;

        if ((list_info->in_use == true) && (list_info->req_priv == priv))
        {
            status = GetContainerActionStatus(f_test_db_info.database_doc,
                                              f_test_db_info.testcase_id,
                                              (char *)priv,
                                              "getlistobject");

            if (status == UMS_CDS_CB_STATUS_OK)
            {
                /* The list stored in the list_info would contain the entire list
                   but the object_index passed in this call may be within the
                   fliltered list . So we consider the object_index from the start_index
                   that was stored in the list_info when the list was requested */

                if (list_info->list != NULL)
                {
                    list_len = ixmlNodeList_length(list_info->list);

                    actual_index = list_info->start_index + object_index;

                    if ((list_len > actual_index) &&
                        (object_index < list_info->req_num_items))
                    {
                        obj_handle = GetObjHandle(list_info);
                        if (obj_handle != NULL)
                        {
                            obj_handle->obj_node = ixmlNodeList_item(list_info->list,
                                                                     actual_index);
                            obj_handle->req_priv = priv;
                            ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
                            *object = (UMS_CDS_OBJECT_HANDLE)obj_handle;

                            if (TH_GetItemType(obj_handle->obj_node,
                                               (char *)priv,
                                               object_type) == false)
                            {
                                DBG(("Failed to get object type \n"));
                                if (FreeObjHandle(*object) == false)
                                {
                                    DBG(("FreeObjHandle failed"));
                                }
                                status = UMS_CDS_CB_STATUS_FAILED;
                            }
                        }
                        else
                        {
                            DBG(("Failed to get object handle \n"));
                            status = UMS_CDS_CB_STATUS_FAILED;
                        }
                    }
                    else
                    {
                        CU_FAIL("Invalid object index requested");
                        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
                    }
                }
                else
                {
                    CU_FAIL("Invalid list handle passed ");
                    status = UMS_CDS_CB_STATUS_INVALID_PARAM;
                }
            }
        }
        else
        {
            CU_FAIL(" Invalid list handle passed in get_list_obj callback \n");
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        CU_FAIL(" Invalid priv data passed in get_list_obj callback \n");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    return status;

}

static SYSTEM_STATUS test_free_obj(UMS_CDS_OBJECT_HANDLE object,
                                   void *priv)
{
    SYSTEM_STATUS status;
    bool retval;
    struct Test_obj_info *obj_handle;

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
        obj_handle = (struct Test_obj_info *)object;

        if ((object != UMS_CDS_NULL_OBJECT_HANDLE) &&
            (obj_handle->req_priv == priv))
        {
            retval = FreeObjHandle(object);
            CU_ASSERT_EQUAL(retval, true);

            /* setting callback return status is currently not supported for
             * external container tests */
            if (priv != (void *)UMS_CDS_EXT_CONTAINER_PRIV)
            {
                status = GetContainerActionStatus(f_test_db_info.database_doc,
                                                  f_test_db_info.testcase_id,
                                                  (char *)priv,
                                                  "freelistobject");
            }
            else
            {
                status = UMS_CDS_CB_STATUS_OK;
            }
        }
        else
        {
            CU_FAIL("Invalid obj handle passed in free_list_obj");
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        CU_FAIL("Invalid priv data passed in free_list_obj");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return status;
}

static SYSTEM_STATUS test_get_located_obj(uint32_t item_type,
                                          const UMS_String item_locator,
                                          void *priv,
                                          UMS_CDS_OBJECT_HANDLE *object)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_FAILED;
    struct located_object_info *list_handle = NULL;
    IXML_Node *item_node;
    IXML_NodeList *item_node_list = NULL;
    IXML_NamedNodeMap *attr_map;
    IXML_Node *attr_node;
    const DOMString attribute_value = NULL;
    bool retval = true;
    uint32_t list_len;
    uint32_t i;

    /* In the test harness, item_locator will uniquely identify an item so we
     * don't have to use the item_type so this can just be ignored. However, we
     * will check that item_type has an expected value. */
    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        status = GetContainerActionStatus(f_test_db_info.database_doc,
                                          f_test_db_info.testcase_id,
                                          (char *)priv,
                                          "getlocatedobject");

        if (status == UMS_CDS_CB_STATUS_OK)
        {
            if (retval == true)
            {
                status = UMS_CDS_CB_NO_SUCH_OBJECT;
                item_node_list = GetContainerItemNodeList(f_test_db_info.database_doc,
                                                         (const char *)priv);
                NULL_VALIDATION(item_node_list, retval);

                if (retval == true)
                {
                    uint32_t actual_item_type;

                    list_handle = GetLocatedObjectHandle();

                    if (list_handle != NULL)
                    {

                        list_len = ixmlNodeList_length(item_node_list);

                        for (i = 0u; (i < list_len) && (retval == true); i++)
                        {
                            item_node = ixmlNodeList_item(item_node_list, i);
                            attr_map = ixmlNode_getAttributes(item_node);
                            NULL_VALIDATION(attr_map, retval);

                            /* we now need to check that the item_type UMS passes in
                             * is as expected. */
                            retval = TH_GetItemType(item_node,
                                                   (const char *)priv,
                                                   &actual_item_type);

                            if ((retval == true) && (actual_item_type == item_type))
                            {
                                attr_node = ixmlNamedNodeMap_getNamedItem(attr_map,
                                                                          U("locator"));
                                NULL_VALIDATION(attr_node, retval);
                                if (retval == true)
                                {
                                    attribute_value = ixmlNode_getNodeValue(attr_node);
                                    NULL_VALIDATION(attribute_value, retval);
                                }
                            }
                            if ((retval == true ) && (item_locator != NULL) &&
                                (attribute_value != NULL))
                            {
                                if (strcmp((const char *)item_locator,
                                           (const char *)attribute_value) == 0)
                                {
                                    list_handle->obj_list = item_node_list;
                                    list_handle->obj_info.obj_node = item_node;
                                    list_handle->obj_info.req_priv = priv;

                                    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
                                    *object = (UMS_CDS_OBJECT_HANDLE)(&list_handle->obj_info);
                                    status = UMS_CDS_CB_STATUS_OK;
                                    break;
                                }
                            }
                        }

                        if (i == list_len)
                        {
                            /* we've reached the end of the list but not found the item. */
                            retval = false;
                        }

                        if (retval == false)
                        {
                            if (FreeLocatedObjHandle(list_handle) == false)
                            {
                                DBG(("FreeLocatedObjHandle failed"));
                            }
                        }
                    }
                }
            }
        }
    }
    else
    {
        CU_FAIL("Invalid priv data passed in test_get_located_obj \n");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return status;
}

static SYSTEM_STATUS test_get_item_ref_id(UMS_CDS_OBJECT_HANDLE object,
                                          void *priv,
                                          uint32_t buffer_length,
                                          uint8_t *refCdsId_buffer)
{
    IXML_Node *item_node;
    SYSTEM_STATUS status;
    bool retval = false;
    IXML_NamedNodeMap *attr_map = NULL;
    IXML_Node *attr_node = NULL;
    const DOMString attribute_value = NULL;
    struct Test_obj_info *obj_handle;

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
        obj_handle = (struct Test_obj_info *)object;

        if ((obj_handle->in_use == true) && (obj_handle->req_priv == priv))
        {
            item_node = obj_handle->obj_node;
            status = GetActionStatus(item_node, f_test_db_info.testcase_id,
                                     "getitemrefid", NULL);

            if (status == UMS_CDS_CB_STATUS_OK)
            {
                attr_map = ixmlNode_getAttributes(item_node);
                NULL_VALIDATION(attr_map, retval);

                if (retval == true)
                {
                    attr_node = ixmlNamedNodeMap_getNamedItem(attr_map, U("refId"));
                }
                if (attr_node != NULL)
                {
                    attribute_value = ixmlNode_getNodeValue(attr_node);
                    NULL_VALIDATION(attribute_value, retval);
                    if (attribute_value != NULL)
                    {
                        memcpy((void *)refCdsId_buffer,
                               (const void *)attribute_value,
                                (size_t)buffer_length);
                    }
                    status = ((retval == true) ? UMS_CDS_CB_STATUS_OK :
                                                 UMS_CDS_CB_STATUS_FAILED);
                }
                else
                {
                    *refCdsId_buffer = 0u;
                }
            }
        }
        else
        {
            CU_FAIL("Invalid object handle passed in get_item_ref_id ");
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        CU_FAIL("Invalid Priv data passed in get_item_ref_id ");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return status;
}

static SYSTEM_STATUS test_get_item_restricted(UMS_CDS_OBJECT_HANDLE object,
                                              void *priv,
                                              bool *restricted)
{
    IXML_Node *item_node;
    IXML_NamedNodeMap *attr_map = NULL;
    IXML_Node *attr_node = NULL;
    SYSTEM_STATUS status;
    bool retval = true;
    const DOMString attribute_value = NULL;
    struct Test_obj_info *obj_handle;

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
        obj_handle = (struct Test_obj_info *)object;

        if ((obj_handle->in_use == true) && (obj_handle->req_priv == priv))
        {
            item_node = obj_handle->obj_node;

            status = GetActionStatus(item_node, f_test_db_info.testcase_id,
                                     "getitemrestricted", NULL);

            if (status == UMS_CDS_CB_STATUS_OK)
            {
                attr_map = ixmlNode_getAttributes(item_node);
                NULL_VALIDATION(attr_map, retval);

                if (retval == true)
                {
                    attr_node = ixmlNamedNodeMap_getNamedItem(attr_map, U("restricted"));
                    NULL_VALIDATION(attr_node, retval);
                }
                if (retval == true)
                {
                    attribute_value = ixmlNode_getNodeValue(attr_node);
                    NULL_VALIDATION(attribute_value, retval);
                }
                if (retval == true)
                {
                    *restricted = XML_parseBool(attribute_value);
                }

                status = ((retval == true) ? UMS_CDS_CB_STATUS_OK : UMS_CDS_CB_STATUS_FAILED);
            }
        }
        else
        {
            CU_FAIL("Invalid obj_handle passed in get_item_restricted \n");
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        CU_FAIL("Invalid Priv data passed in get_item_restricted \n");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    return status;
}

static SYSTEM_STATUS test_get_item_locator(UMS_CDS_OBJECT_HANDLE object,
                                           void *priv,
                                           uint32_t buffer_length,
                                           uint8_t *locator_buffer)
{
    IXML_Node *item_node;
    SYSTEM_STATUS status;
    bool retval = true;
    IXML_NamedNodeMap *attr_map = NULL;
    IXML_Node *attr_node = NULL;
    const DOMString attribute_value = NULL;
    struct Test_obj_info *obj_handle;

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
        obj_handle = (struct Test_obj_info *)object;

        if ((obj_handle->in_use == true) && (obj_handle->req_priv == priv))
        {
            item_node = obj_handle->obj_node;

            status = GetActionStatus(item_node, f_test_db_info.testcase_id,
                                     "getitemlocator", NULL);

            if (status == UMS_CDS_CB_STATUS_OK)
            {
                attr_map = ixmlNode_getAttributes(item_node);
                NULL_VALIDATION(attr_map, retval);

                if (retval == true)
                {
                    attr_node = ixmlNamedNodeMap_getNamedItem(attr_map, U("locator"));
                    NULL_VALIDATION(attr_node, retval);
                }
                if (retval == true)
                {
                    attribute_value = ixmlNode_getNodeValue(attr_node);
                    NULL_VALIDATION(attribute_value, retval);
                }
                if (attribute_value != NULL)
                {
                    memcpy((void *)locator_buffer,
                           (const void *)attribute_value,
                            (size_t)buffer_length);
                }
                status = ((retval == true) ? UMS_CDS_CB_STATUS_OK : UMS_CDS_CB_STATUS_FAILED);
            }
        }
        else
        {
            CU_FAIL("Invalid Object handle passed in get_item_locator \n");
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        CU_FAIL("Invalid Priv data passed in get_item_locator \n");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return status;

}

static SYSTEM_STATUS test_destroy_obj(UMS_CDS_OBJECT_HANDLE object,
                                      void *priv,
                                      const uint8_t *secure_key_buffer,
                                      uint32_t secure_key_buffer_len,
                                      void *request_handle)
{

    SYSTEM_STATUS status;
    struct Test_obj_info *obj_handle;
    bool retval;

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
        obj_handle = (struct Test_obj_info *)object;

        if ((obj_handle->in_use == true) && (obj_handle->req_priv == priv))
        {

            status = GetContainerActionStatus(f_test_db_info.database_doc,
                                              f_test_db_info.testcase_id,
                                              (char *)priv,
                                              "destroy_object");

            if (status == UMS_CDS_CB_STATUS_OK)
            {
                uint32_t upnp_err_code = UPNP_SOAP_E_ACTION_FAILED;

                if ((f_exp_secure_key_buffer == NULL) && (secure_key_buffer != NULL))
                {
                    CU_FAIL("secure_key_buffer not NULL");
                }
                else if ((f_exp_secure_key_buffer != NULL) && (secure_key_buffer == NULL))
                {
                    CU_FAIL("secure_key_buffer is NULL");
                }
                else if (secure_key_buffer_len != f_exp_secure_key_buffer_len)
                {
                    CU_FAIL("not expected secure_key_buffer_len");
                }
                else if (memcmp(f_exp_secure_key_buffer, secure_key_buffer,
                                f_exp_secure_key_buffer_len) != 0)
                {
                    CU_FAIL("not expected contents for secure_key_buffer");
                }
                else
                {
                    upnp_err_code = UPNP_SOAP_E_ACTION_SUCCESS;
                }

                if (UMS_CDS_SendDestroyObjResp(request_handle,
                                               upnp_err_code) != UMS_CDS_STATUS_OK)
                {
                    CU_FAIL("UMS_CDS_SendDestroyObjResp failed");
                    DBG(("UMS_CDS_SendDestroyObjResp failed\n"));
                }
            }
        }
        else
        {
            CU_FAIL("Invalid bj handle passed in test_destroy_object \n");
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        CU_FAIL("Invalid Priv data passed in test_destroy_object \n");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return status;
}

static SYSTEM_STATUS test_get_def_obj_filter(void *priv,
                                             UMS_CDS_FILTER_HANDLE *object_filter)
{

    SYSTEM_STATUS status;
    bool retval;
    struct test_filter_handle *handle = NULL;

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        status = GetContainerActionStatus(f_test_db_info.database_doc,
                                          f_test_db_info.testcase_id,
                                          (char *)priv,
                                          "getdefaultobjfilter");

        if (status == UMS_CDS_CB_STATUS_OK)
        {
            handle = GetFilterHandle();
            if (handle != NULL)
            {
                handle->priv = priv;
                ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
                *object_filter = (UMS_CDS_FILTER_HANDLE)handle;
            }
            else
            {
                DBG(("Failed to get the filter handle "));
                status = UMS_CDS_CB_STATUS_FAILED;
            }
        }
    }
    else
    {
        CU_FAIL("Invalid Priv data passed in test_get_default_filter \n");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return status;
}

static SYSTEM_STATUS test_create_obj_filter(const UMS_String search_criteria,
                                            void *priv,
                                            UMS_CDS_FILTER_HANDLE *object_filter)
{
    SYSTEM_STATUS status;
    bool retval;
    struct test_filter_handle *handle = NULL;

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        status = GetContainerActionStatus(f_test_db_info.database_doc,
                                          f_test_db_info.testcase_id,
                                          (char *)priv,
                                          "createobjfilter");

        if (status == UMS_CDS_CB_STATUS_OK)
        {
            if (f_test_search_criteria_cb != NULL)
            {
                (*f_test_search_criteria_cb)(search_criteria);
            }

            handle = GetFilterHandle();
            if (handle != NULL)
            {
                handle->priv = priv;
                ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
                *object_filter = (UMS_CDS_FILTER_HANDLE)handle;
                status = UMS_CDS_CB_STATUS_OK;
            }
            else
            {
                DBG(("Failed to get the filter handle "));
                status = UMS_CDS_CB_STATUS_FAILED;
            }
        }
    }
    else
    {
        CU_FAIL("Invalid Priv data passed in test_create_obj_filter \n");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return status;

}

static SYSTEM_STATUS test_free_obj_filter(UMS_CDS_FILTER_HANDLE object_filter,
                                          void *priv)
{
    SYSTEM_STATUS status;
    bool retval;
    struct test_filter_handle *handle = NULL;

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
        handle = (struct test_filter_handle *)object_filter;

        if ((handle->in_use == true) && (handle->priv == priv))
        {
            retval = FreeFilterHandle(object_filter);
            CU_ASSERT_EQUAL(retval, true);

            status = GetContainerActionStatus(f_test_db_info.database_doc,
                                              f_test_db_info.testcase_id,
                                              (char *)priv,
                                              "destroybjfilter");
        }
        else
        {
            CU_FAIL("Invalid Obj filter passed in test_free_obj_filter \n");
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        CU_FAIL("Invalid Priv data passed in test_free_obj_filter \n");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return status;

}

static SYSTEM_STATUS test_get_num_obj_props(UMS_CDS_OBJECT_HANDLE object,
                                            void *priv,
                                            uint32_t *num_props)
{
    IXML_Node *item_node;
    SYSTEM_STATUS status;
    struct Test_obj_info *obj_handle;
    bool retval;

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
        obj_handle = (struct Test_obj_info *)object;

        if ((obj_handle->in_use == true) && (obj_handle->req_priv == priv))
        {
            item_node = obj_handle->obj_node;
            status = GetActionStatus(item_node, f_test_db_info.testcase_id,
                                     "numobjprops", NULL);

            if (status == UMS_CDS_CB_STATUS_OK)
            {
                IXML_NodeList *node_list = ixmlNode_getChildNodes(item_node);
                NULL_VALIDATION(node_list, retval);

                if (retval == true)
                {
                    *num_props = ixmlNodeList_length(node_list);
                    ixmlNodeList_free(node_list);
                }
                else
                {
                    status = UMS_CDS_CB_STATUS_FAILED;
                }
            }
        }
        else
        {
            CU_FAIL("Invalid obj handle passed in test_get_num_obj_props");
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        CU_FAIL("Invalid Priv data passed in test_get_num_obj_props");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    return status;
}

static SYSTEM_STATUS test_get_obj_prop(UMS_CDS_OBJECT_HANDLE object,
                                       uint32_t prop_index,
                                       void *priv,
                                       uint32_t *ums_prop_id)
{
    IXML_Node *item_node;
    SYSTEM_STATUS status;
    struct Test_obj_info *obj_handle;
    bool retval;

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
        obj_handle = (struct Test_obj_info *)object;

        if ((obj_handle->in_use == true) && (obj_handle->req_priv == priv))
        {
            item_node = obj_handle->obj_node;
            status = GetActionStatus(item_node, f_test_db_info.testcase_id,
                                     "numobjprops", NULL);

            if (status == UMS_CDS_CB_STATUS_OK)
            {
                IXML_NodeList *node_list = ixmlNode_getChildNodes(item_node);
                NULL_VALIDATION(node_list, retval);

                if (retval == true)
                {
                    uint32_t num_props = ixmlNodeList_length(node_list);

                    if (prop_index < num_props)
                    {
                        IXML_Node *node = ixmlNodeList_item(node_list, prop_index);
                        NULL_VALIDATION(node, retval);

                        if (retval == true)
                        {
                            const char *node_name;

                            node_name = (char *)ixmlNode_getNodeName(node);
                            NULL_VALIDATION(node_name, retval);

                            if (retval == true)
                            {
                                *ums_prop_id = TH_GetRegUmsPropIdByClientProp(node_name);
                                if (*ums_prop_id == UMS_CDS_UNDEFINED_PROP_ID)
                                {
                                    CU_FAIL("Property not registered");
                                    status = UMS_CDS_CB_STATUS_FAILED;
                                }
                            }
                        }
                        else
                        {
                            status = UMS_CDS_CB_STATUS_FAILED;
                        }
                    }
                    else
                    {
                        CU_FAIL("prop_index out of range");
                        status = UMS_CDS_CB_STATUS_FAILED;
                    }
                    ixmlNodeList_free(node_list);
                }
                else
                {
                    status = UMS_CDS_CB_STATUS_FAILED;
                }
            }
        }
        else
        {
            CU_FAIL("Invalid obj handle passed in test_get_num_obj_props");
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        CU_FAIL("Invalid Priv data passed in test_get_num_obj_props");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    return status;
}

static SYSTEM_STATUS test_num_item_inst(void *client_prop_id,
                                        UMS_CDS_OBJECT_HANDLE object,
                                        void *priv,
                                        uint32_t *num_prop_inst)
{
    IXML_NodeList *item_prop_list = NULL;
    IXML_Node *item_node;
    SYSTEM_STATUS status;
    struct Test_obj_info *obj_handle;

    NON_CONST(client_prop_id);

    if (TH_IsRegisteredContPriv(priv) == true)
    {
        /* are we about to read a container property? */
        if (object == UMS_CDS_NULL_OBJECT_HANDLE)
        {
            item_node = GetContainerPropertiesNode(f_test_db_info.database_doc,
                                                   priv);
        }
        else
        {
            ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
            obj_handle = (struct Test_obj_info *)object;

            if ((obj_handle->in_use == true) && (obj_handle->req_priv == priv))
            {
                item_node = obj_handle->obj_node;
            }
            else
            {
                CU_FAIL("Invalid obj handle passed in test_num_item_inst ");
                item_node = NULL;
                status = UMS_CDS_CB_STATUS_INVALID_PARAM;
            }
        }

        if (item_node != NULL)
        {
            status = GetActionStatus(item_node, f_test_db_info.testcase_id,
                                     "numiteminstance", NULL);

            if (status == UMS_CDS_CB_STATUS_OK)
            {
                const DOMString node_name = ixmlElement_getTagName((IXML_Element *)item_node);

                if (node_name != NULL)
                {
                    IXML_NodeList *node_list = NULL;

                    /* if this is an external container we need to locate the
                     *  container properties element */
                    if (strcmp((char *)node_name, "ext_container") == 0)
                    {
                        node_list = ixmlElement_getElementsByTagName((IXML_Element *)item_node,
                                                                      U("container_properties"));
                        item_node = ixmlNodeList_item(node_list, 0u);
                    }

                    item_prop_list = ixmlElement_getElementsByTagName((IXML_Element *)item_node,
                                                           (const DOMString)client_prop_id);

                    if (item_prop_list != NULL)
                    {
                        *num_prop_inst = ixmlNodeList_length(item_prop_list);
                        ixmlNodeList_free(item_prop_list);
                    }
                    else
                    {
                        /* if property is missing for this item then it is not to be output
                         * so return 0. */
                        *num_prop_inst = 0u;
                    }
                    if (node_list != NULL)
                    {
                        ixmlNodeList_free(node_list);
                    }
                }
            }
        }
    }
    else
    {
        CU_FAIL("Invalid Priv data passed in test_num_item_inst");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    return status;
}

static SYSTEM_STATUS test_read_item_prop(void *client_prop_id,
                                         uint32_t instance,
                                         UMS_CDS_OBJECT_HANDLE object,
                                         void *priv,
                                         uint8_t *prop_value_buffer,
                                         uint32_t buffer_length)
{
    IXML_Node *item_node;
    SYSTEM_STATUS status;
    bool retval = true;
    char *client_property_id = (char *)client_prop_id;
    struct Test_obj_info *obj_handle;

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        /* are we reading a container property? */
        if (object == UMS_CDS_NULL_OBJECT_HANDLE)
        {
            item_node = GetContainerPropertiesNode(f_test_db_info.database_doc,
                                                   priv);
        }
        else
        {
            ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
            obj_handle = (struct Test_obj_info *)object;

            if ((obj_handle->in_use == true) && (obj_handle->req_priv == priv))
            {
                item_node = obj_handle->obj_node;
            }
            else
            {
                CU_FAIL("Invalid object handle passed in test_read_item_prop");
                item_node = NULL;
                status = UMS_CDS_CB_STATUS_INVALID_PARAM;
            }
        }

        if (item_node != NULL)
        {
            status = GetActionStatus(item_node, f_test_db_info.testcase_id,
                                     "readitemprop", client_prop_id);

            if (status == UMS_CDS_CB_STATUS_OK)
            {
                const DOMString node_name = ixmlElement_getTagName((IXML_Element *)item_node);

                if (node_name != NULL)
                {
                    IXML_NodeList *node_list = NULL;

                    /* if this is an external container we need to locate the
                     *  container properties element */
                    if (strcmp((char *)node_name, "ext_container") == 0)
                    {
                        node_list = ixmlElement_getElementsByTagName((IXML_Element *)item_node,
                                                                      U("container_properties"));
                        item_node = ixmlNodeList_item(node_list, 0u);
                    }

                    status = GetItemProperty(item_node, client_property_id, instance,
                                             prop_value_buffer, buffer_length);

                    if (node_list != NULL)
                    {
                        ixmlNodeList_free(node_list);
                    }
                }
            }
        }
    }
    else
    {
        CU_FAIL("Invalid Priv data passed in test_read_item_prop ");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    return status;
}

static SYSTEM_STATUS test_write_item_prop(void *client_prop_id,
                                          uint32_t instance,
                                          UMS_CDS_OBJECT_HANDLE object,
                                          void *priv,
                                          const UMS_String prop_value_str)
{
    IXML_Node *item_node;
    SYSTEM_STATUS status;
    struct Test_obj_info *obj_handle;
    bool retval;

    NON_CONST(client_prop_id);

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
        obj_handle = (struct Test_obj_info *)object;

        if ((obj_handle->in_use == true) && (obj_handle->req_priv == priv))
        {
            item_node = obj_handle->obj_node;

            status = GetActionStatus(item_node, f_test_db_info.testcase_id,
                                     "writeitemprop", client_prop_id);

            if (status == UMS_CDS_CB_STATUS_OK)
            {
                if (f_num_exp_write_prop != 0u)
                {
                    if (f_curr_write_idx == f_num_exp_write_prop)
                    {
                        DBG(("Max num writes exceeded\n"));
                        CU_FAIL("Max num writes exceeded");
                    }
                    else
                    {
                        CU_ASSERT(client_prop_id == f_exp_write_prop[f_curr_write_idx].property);
                        CU_ASSERT(strcmp((char *)prop_value_str, f_exp_write_prop[f_curr_write_idx].value) == 0);
                        f_curr_write_idx++;
                    }
                }
            }
        }
        else
        {
            CU_FAIL("Invalid obj_handle passed in test_write_item_prop ");
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        CU_FAIL("Invalid Priv data passed in test_write_item_prop");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    return status;
}

static SYSTEM_STATUS test_delete_item_prop(void *client_prop_id,
                                           uint32_t instance,
                                           UMS_CDS_OBJECT_HANDLE object,
                                           void *priv)
{
    IXML_Node *item_node;
    SYSTEM_STATUS status;
    struct Test_obj_info *obj_handle;
    bool retval;

    UNUSED(client_prop_id);

    retval = TH_IsRegisteredContPriv(priv);

    if (retval == true)
    {
        ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
        obj_handle = (struct Test_obj_info *)object;

        if ((obj_handle->in_use == true) && (obj_handle->req_priv == priv))
        {
            item_node = obj_handle->obj_node;

            status = GetActionStatus(item_node, f_test_db_info.testcase_id,
                                     "deleteitemprop", client_prop_id);

            if (status == UMS_CDS_CB_STATUS_OK)
            {
                if (f_num_exp_delete_prop != 0u)
                {
                    if (f_curr_delete_idx == f_num_exp_delete_prop)
                    {
                        DBG(("Max num deletes exceeded\n"));
                        CU_FAIL("Max num deletes exceeded");
                    }
                    else
                    {
                        CU_ASSERT(client_prop_id == f_exp_delete_prop[f_curr_delete_idx]);
                        f_curr_delete_idx++;
                    }
                }
            }
        }
        else
        {
            CU_FAIL("Invalid obj_handle passed in test_delete_item_prop \n");
            status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        CU_FAIL("Invalid Priv data passed in test_delete_item_prop \n");
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return status;
}

static void test_get_st_var(void *priv, char **buffer)
{
    bool retval;

    UNUSED(buffer);

    retval = TH_IsRegisteredStVarPriv(priv);

    if (retval == true)
    {
        memset(f_st_var_info.st_var_str, 0 , MAX_SV_BUFSIZE);
        sprintf(f_st_var_info.st_var_str, "%u", f_st_var_info.st_var_value);
        *buffer = f_st_var_info.st_var_str;
    }
    else
    {
        CU_FAIL("Invalid Priv data passed in test_get_st_var");
    }

    return;
}

static void test_free_st_var(void *priv, char *buffer)
{
    bool retval;

    UNUSED(buffer);

    retval = TH_IsRegisteredStVarPriv(priv);

    if (retval != true)
    {
        CU_FAIL("Invalid Priv data passed in test_free_st_var");
    }
    return;
}

static void test_update_st_var(void *priv,
                               uint32_t system_update_id,
                               uint32_t container_id,
                               uint32_t cont_update_id,
                               void *st_var_priv)
{
    bool retval;

    UNUSED(st_var_priv);

    retval = TH_IsRegisteredStVarPriv(priv);

    if (retval == true)
    {
        if ((container_id == f_st_var_info.cont_id) &&
            (st_var_priv == f_st_var_info.st_var_priv))
        {
            f_st_var_info.st_var_value++;
        }
        else
        {
            CU_FAIL("Invalid state var priv\cont id passed in test_update_st_var");
        }
    }
    else
    {
        CU_FAIL("Invalid Priv passed in test_update_st_var");
    }

    return;
}

static uint32_t test_vendor_ac_cb(SYSTEMUTIL_XML_Node_t action_request,
                                  SYSTEMUTIL_XML_Node_t action_result,
                                  void *priv,
                                  void *request_handle)
{
    bool retval;
    int32_t status = UPNP_SOAP_E_ACTION_FAILED;
    SYSTEM_STATUS action_status;

    UNUSED(priv);

    UNUSED(action_request);
    UNUSED(action_result);

    retval = TH_IsRegisteredVendorActionPriv(priv);
    if (retval == true)
    {
        action_status = GetDatabaseActionStatus(f_test_db_info.testcase_id,
                                                "vendor_action_cb");

        if (UMS_CDS_CB_STATUS_OK == action_status)
        {
            if (action_request == f_vendor_action_params.action_request)
            {
                status = UPNP_SOAP_E_ACTION_SUCCESS;
                (void)UMS_CDS_SendVendorActionResp(request_handle, action_result,
                                          (uint32_t)UPNP_SOAP_E_ACTION_SUCCESS);
            }
        }
        else
        {
            if (action_status == UMS_CDS_CB_STATUS_FAILED)
            {
                status = UPNP_SOAP_E_ACTION_FAILED;
            }
        }
    }

    return (uint32_t)status;
}

static SYSTEM_STATUS test_handle_cds_id(void *priv,
                                        uint32_t item_type,
                                        const UMS_String obj_id,
                                        void *payload)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_FAILED;
    NON_CONST(payload);

    status = GetContainerActionStatus(f_test_db_info.database_doc,
                                      f_test_db_info.testcase_id,
                                      (char *)priv,
                                      "handle_cds_id");

    if (status == UMS_CDS_CB_STATUS_OK)
    {
        status = UMS_CDS_CB_STATUS_FAILED;
        if (f_handle_cds_id_params.obj_id != NULL)
        {
            if ((strcmp((const char *)obj_id,
                (const char *)f_handle_cds_id_params.obj_id) == 0)
                && (item_type == f_handle_cds_id_params.item_type)
                && (payload == f_handle_cds_id_params.payload)
                && (priv == f_handle_cds_id_params.priv))
            {
                status = UMS_CDS_CB_STATUS_OK;
            }
        }
    }

    return status;
}

static SYSTEM_STATUS test_get_ext_container_info(UMS_CDS_OBJECT_HANDLE container_object,
                                                 struct UMS_CDS_ExtContainerInfo *ext_cont_info)
{
    SYSTEM_STATUS ret_status;
    struct Test_obj_info *obj_handle;
    IXML_Node *cont_node;
    bool retval;

    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
    obj_handle = (struct Test_obj_info *)container_object;

    /* Check this is a valid object */
    if (obj_handle->in_use == true)
    {
        IXML_NamedNodeMap *attr_map = NULL;
        IXML_Node *attr_node;
        const DOMString attr_val;

        cont_node = obj_handle->obj_node;

        ret_status = GetActionStatus(cont_node, f_test_db_info.testcase_id,
                                     "getextcontainerinfo", NULL);

        if (ret_status == UMS_CDS_CB_STATUS_OK)
        {
            /* The object contains the container node so just extract the info
             * from the node. */
            retval = TH_GetItemType(cont_node,
                                    NULL,
                                    &ext_cont_info->container_type);

            if (retval == false)
            {
                DBG(("Failed to get object type \n"));
            }
            else
            {
                attr_map = ixmlNode_getAttributes(cont_node);
                NULL_VALIDATION(attr_map, retval);
            }

            if (retval == true)
            {
                attr_node = ixmlNamedNodeMap_getNamedItem(attr_map, U("id"));
                NULL_VALIDATION(attr_node, retval);
            }
            if (retval == true)
            {
                ext_cont_info->container_id_str = (UMS_String)ixmlNode_getNodeValue(attr_node);
                NULL_VALIDATION(ext_cont_info->container_id_str, retval);
            }

            if (retval == true)
            {
                attr_node = ixmlNamedNodeMap_getNamedItem(attr_map, U("parent_id"));
                NULL_VALIDATION(attr_node, retval);
            }
            if (retval == true)
            {
                ext_cont_info->parent_container_id_str = (UMS_String)ixmlNode_getNodeValue(attr_node);
                NULL_VALIDATION(ext_cont_info->parent_container_id_str, retval);
            }

            if (retval == true)
            {
                attr_node = ixmlNamedNodeMap_getNamedItem(attr_map, U("child_count"));
                NULL_VALIDATION(attr_node, retval);
            }
            if (retval == true)
            {
                attr_val = ixmlNode_getNodeValue(attr_node);
                NULL_VALIDATION(attr_val, retval);
            }
            if (retval == true)
            {
                ext_cont_info->child_count = XML_parseUint32(attr_val);
            }

            if (retval == true)
            {
                attr_node = ixmlNamedNodeMap_getNamedItem(attr_map, U("restricted"));
                NULL_VALIDATION(attr_node, retval);
            }
            if (retval == true)
            {
                attr_val = ixmlNode_getNodeValue(attr_node);
                NULL_VALIDATION(attr_val, retval);
            }
            if (retval == true)
            {
                ext_cont_info->restricted = XML_parseBool(attr_val);
            }

            if (retval == true)
            {
                attr_node = ixmlNamedNodeMap_getNamedItem(attr_map, U("searchable"));
                NULL_VALIDATION(attr_node, retval);
            }
            if (retval == true)
            {
                attr_val = ixmlNode_getNodeValue(attr_node);
                NULL_VALIDATION(attr_val, retval);
            }
            if (retval == true)
            {
                ext_cont_info->searchable = XML_parseBool(attr_val);
            }

            if (retval == true)
            {
                attr_node = ixmlNamedNodeMap_getNamedItem(attr_map, U("parent_id"));
                NULL_VALIDATION(attr_node, retval);
            }
            if (retval == true)
            {
                ext_cont_info->parent_container_id_str = (UMS_String)ixmlNode_getNodeValue(attr_node);
                NULL_VALIDATION(ext_cont_info->parent_container_id_str, retval);
            }

            ext_cont_info->priv = (void *)ext_cont_info->container_id_str;

            if (retval == true)
            {
                /* keep track of the external container info allocations */
                f_get_ext_cont_info_count++;
                ret_status = UMS_CDS_CB_STATUS_OK;
            }
            else
            {
                ret_status = UMS_CDS_CB_STATUS_FAILED;
            }
        }
    }
    else
    {
        DBG(("Invalid object handle"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

static SYSTEM_STATUS test_free_ext_container_info(const struct UMS_CDS_ExtContainerInfo *ext_cont_info)
{
    if (f_get_ext_cont_info_count > 0u)
    {
        f_get_ext_cont_info_count--;
    }
    else
    {
        CU_FAIL("Execessive calls to free ext container info");
    }

    return UMS_CDS_CB_STATUS_OK;
}

static SYSTEM_STATUS test_get_ext_container_obj(const UMS_String container_id_str,
                                                UMS_CDS_OBJECT_HANDLE *container_object)
{
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_FAILED;
    IXML_NodeList *ext_cont_list;
    IXML_Node *ext_cont_node;
    bool retval = true;

    retval = FindExternalContainer(container_id_str,
                                   &ext_cont_list,
                                   &ext_cont_node);
    if (retval == true)
    {
        struct located_object_info *list_handle;

        list_handle = GetLocatedObjectHandle();
        if (list_handle != NULL)
        {
                list_handle->obj_list = ext_cont_list;
                list_handle->obj_info.obj_node = ext_cont_node;
                list_handle->obj_info.req_priv = (void *)UMS_CDS_EXT_CONTAINER_PRIV;

                ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
                *container_object = (UMS_CDS_OBJECT_HANDLE)(&list_handle->obj_info);
                ret_status = UMS_CDS_CB_STATUS_OK;
        }
        else
        {
            DBG(("Failed to get object handle \n"));
            ixmlNodeList_free(ext_cont_list);
        }
    }

    return ret_status;
}

static SYSTEM_STATUS test_get_ext_cont_update_id_cb(const UMS_String container_id_str,
                                                    uint32_t *update_id)
{
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_FAILED;
    bool retval = true;
    IXML_NodeList *ext_containers;
    IXML_NodeList *ext_cont_list;

    ext_containers = ixmlDocument_getElementsByTagName(f_test_db_info.database_doc,
                                                       U("external_containers"));
    NULL_VALIDATION(ext_containers, retval);
    if (retval == true)
    {
        IXML_Node *ext_cont_node;

        ext_cont_node = ixmlNodeList_item(ext_containers, 0u);
        NULL_VALIDATION(ext_cont_node, retval);

        if (retval == true)
        {
            ext_cont_list = ixmlElement_getElementsByTagName((IXML_Element *)ext_cont_node,
                                                              U("ext_container"));
            NULL_VALIDATION(ext_cont_list, retval);
            if (retval == true)
            {
                uint32_t i;
                uint32_t len = ixmlNodeList_length(ext_cont_list);

                for (i = 0u; i < len;  i++)
                {
                    IXML_Node *cont_node;
                    const DOMString id;

                    cont_node = ixmlNodeList_item(ext_cont_list, i);
                    id = ixmlElement_getAttribute((IXML_Element *)cont_node, U("id"));
                    NULL_VALIDATION(id,retval);

                    if (retval == true)
                    {
                        if (strcmp((const char *)id, (const char *)container_id_str) == 0)
                        {
                            const DOMString update_id_str;

                            update_id_str = ixmlElement_getAttribute((IXML_Element *)cont_node, U("update_id"));

                            /* if no update id has been specified then default to 1 */
                            if (update_id_str == NULL)
                            {
                                *update_id = 1u;
                            }
                            else
                            {
                                *update_id = strtoul((char *)update_id_str, NULL, 10);
                            }
                            ret_status = UMS_CDS_CB_STATUS_OK;
                        }
                    }
                }

                ixmlNodeList_free(ext_cont_list);
            }
        }
        ixmlNodeList_free(ext_containers);
    }

    return ret_status;
}

static SYSTEM_STATUS test_get_updated_ext_conts_cb(
                       const struct UMS_CDS_ExtContainerUpdate **cont_updates,
                       uint32_t *number_of_updates)
{
    *cont_updates = f_ext_cont_updates;
    *number_of_updates = f_ext_cont_num_updates;

    if (f_ext_cont_num_updates != 0u)
    {
        /* keep track of the external container update allocations */
        f_get_ext_cont_updates_count++;
    }

    return f_ext_cont_updates_cb_status;
}

static SYSTEM_STATUS test_free_updated_ext_conts_cb(
                       const struct UMS_CDS_ExtContainerUpdate *cont_updates)
{
    if (f_get_ext_cont_updates_count > 0u)
    {
        f_get_ext_cont_updates_count--;
    }
    else
    {
        CU_FAIL("Execessive calls to free ext container updates");
    }

    return UMS_CDS_CB_STATUS_OK;
}

void TH_GetContainerCallbacks(struct UMS_CDS_ContainerCbs *callbacks)
{

    if (NULL != callbacks)
    {
        callbacks->browse_start_cb = test_browse_start;
        callbacks->browse_end_cb = test_browse_end;
        callbacks->search_start_cb = test_search_start;
        callbacks->search_end_cb = test_search_end;
        callbacks->update_obj_start_cb = test_update_object_start;
        callbacks->update_obj_commit_cb = test_update_commit_start;
        callbacks->is_db_avail_cb = test_is_db_avail;
        callbacks->sort_criteria_to_sort_order_cb = test_sort_cri_to_order;
        callbacks->free_sort_order_cb = test_free_sort_order;
        callbacks->update_cds_filter_cb = f_update_cds_filter_cb;
        callbacks->get_list_cb = test_get_list;
        callbacks->free_list_cb = test_free_list;
        callbacks->get_num_list_obj_cb = test_get_num_list_obj;
        callbacks->get_list_object_cb = test_get_list_obj;
        callbacks->free_object_cb = test_free_obj;
        callbacks->get_located_object_cb = test_get_located_obj;
        callbacks->get_item_ref_id = test_get_item_ref_id;
        callbacks->get_item_restricted_cb = test_get_item_restricted;
        callbacks->get_item_locator_cb = test_get_item_locator;
        callbacks->get_ext_container_obj = test_get_ext_container_obj;
        callbacks->get_ext_container_info = test_get_ext_container_info;
        callbacks->free_ext_container_info = test_free_ext_container_info;
        callbacks->get_ext_cont_update_id_cb = test_get_ext_cont_update_id_cb;
        callbacks->get_updated_ext_conts_cb = test_get_updated_ext_conts_cb;
        callbacks->free_updated_ext_conts_cb = test_free_updated_ext_conts_cb;
        callbacks->destroy_obj_cb = test_destroy_obj;
        callbacks->get_num_obj_props_cb = test_get_num_obj_props;
        callbacks->get_obj_prop_cb = test_get_obj_prop;
        callbacks->get_default_obj_filter_cb = test_get_def_obj_filter;
        callbacks->get_obj_filter_cb = test_create_obj_filter;
        callbacks->free_obj_filter_cb = test_free_obj_filter;
    }
    else
    {
        DBG(("\nTH_GetContainerCallbacks NULL Input !!\n"));
    }
    return;
}

void TH_GetItemCallbacks(struct UMS_CDS_ItemCbs *callbacks)
{
    if (callbacks != NULL)
    {
        callbacks->handle_cds_id_cb = test_handle_cds_id;
    }
    else
    {
        DBG(("\nTH_GetItemCallbacks NULL Input !!\n"));
    }
}

void TH_GetPropertyCbs(struct UMS_CDS_PropertyCbs *prop_cb)
{
    if (NULL != prop_cb)
    {
        prop_cb->num_prop_inst_cb = test_num_item_inst;
        prop_cb->read_prop_cb = test_read_item_prop;
        prop_cb->write_prop_cb = test_write_item_prop;
        prop_cb->delete_prop_val = test_delete_item_prop;
    }
    return;
}

void TH_GetStVariableCbs(struct th_st_var_cb_list *cb_list)
{
    if (NULL != cb_list)
    {
        cb_list->get_cb = test_get_st_var;
        cb_list->update_cb = test_update_st_var;
        cb_list->free_cb = test_free_st_var;
    }
    return;
}

void TH_GetVendorActionCb(UMS_CDS_VendorAction *action_cb)
{
    if (NULL != action_cb)
    {
        *action_cb = test_vendor_ac_cb;
    }
    return;
}

int TH_PrepareUmsCDSDb(const char *test_database_file)
{
    int retval = 1;

    InitTestDbInfo();

    if (NULL != test_database_file)
    {
        f_test_db_info.database_doc = ixmlLoadDocument(test_database_file);
        if (f_test_db_info.database_doc == NULL)
        {
            DBG(("Failed to load the database doc\n"));
        }
        else
        {
            if (TH_ConfigExternalContainers(f_test_db_info.database_doc) == true)
            {
                retval = 0;
            }
        }
    }

    return retval;
}

int TH_CleanupUmsCDSDb(void)
{
    int rc = 1;

    if (f_test_db_info.database_doc != NULL)
    {
        ixmlDocument_free(f_test_db_info.database_doc);
    }

    if (IsMemoryFreed() == true)
    {
        rc = 0;
    }

    InitTestDbInfo();

    return rc;
}

void TH_Set_TestCase_id(uint32_t testcase_id)
{
    f_test_db_info.testcase_id = testcase_id;
}

void TH_SetSearchFilterCb(Test_Search_filter_Cb cb)
{
    f_test_search_criteria_cb = cb;
}

void TH_SetSortCriteriaCb(Test_Sort_criteria_Cb cb)
{
    f_test_sort_criteria_cb = cb;
}

void TH_SetUpdateCdsFilterCb(UMS_CDS_UpdateCDSFilter cb)
{
    f_update_cds_filter_cb = cb;
}

void TH_SetHandleCdsIdParams(const UMS_String obj_id,
                             uint32_t item_type,
                             void *payload,
                             void *priv)
{
    f_handle_cds_id_params.obj_id = obj_id;
    f_handle_cds_id_params.item_type = item_type;
    f_handle_cds_id_params.payload = payload;
    f_handle_cds_id_params.priv = priv;
}

void TH_SetUpdateCommitResult(bool result)
{
    f_update_commit_exp_res = result;
}

void TH_SetWriteProperties(uint32_t num_writes, const struct th_write_prop *writes)
{
    if (num_writes > MAX_PROP_UPDATES)
    {
        DBG(("Max num prop updates is %u\n", MAX_PROP_UPDATES));
        CU_FAIL("Max num prop updates exceeded");
    }
    else
    {
        uint32_t i;

        f_num_exp_write_prop = num_writes;
        f_curr_write_idx = 0u;

        for (i = 0u; i < num_writes; i++)
        {
            /* convert prop to equivalent client prop id */
            f_exp_write_prop[i].property = TH_GetRegisteredClientPropId(writes[i].property);
            f_exp_write_prop[i].value = writes[i].value;
        }
    }
}

void TH_SetDeleteProperties(uint32_t num_deletes, const char * const delete_props[])
{
    if (num_deletes > MAX_PROP_UPDATES)
    {
        DBG(("Max num prop updates is %u\n", MAX_PROP_UPDATES));
        CU_FAIL("Max num prop updates exceeded");
    }
    else
    {
        uint32_t i;

        f_num_exp_delete_prop = num_deletes;
        f_curr_delete_idx = 0u;

        for (i = 0u; i < num_deletes; i++)
        {
            /* convert prop to equivalent client prop id */
            f_exp_delete_prop[i] = TH_GetRegisteredClientPropId(delete_props[i]);
        }
    }
}

void TH_SetStVarValues(uint32_t cont_id, void *st_var_priv)
{
    f_st_var_info.cont_id = cont_id;
    f_st_var_info.st_var_priv = st_var_priv;
}

char *TH_GetStVarValue(void)
{
    return (f_st_var_info.st_var_str);
}

const struct th_browse_search_cb_status *TH_GetBrowseSearchCbStatus(void)
{
    return &f_browse_search_cb_status;
}

void TH_ClearBrowseSearchCbStatus(void)
{
    f_browse_search_cb_status.start_browse_cb_called = false;
    f_browse_search_cb_status.end_browse_cb_called = false;
    f_browse_search_cb_status.start_search_cb_called = false;
    f_browse_search_cb_status.end_search_cb_called = false;
}

void TH_SetVendorActionParams(SYSTEMUTIL_XML_Node_t action_request)
{
    f_vendor_action_params.action_request = action_request;
}

UMS_CDS_LIST_HANDLE TH_CreateList(IXML_NodeList *node_list,
                                  const char *cont_name)
{
    UMS_CDS_LIST_HANDLE list = UMS_CDS_NULL_LIST_HANDLE;
    struct Test_get_list_info *list_handle;
    void *cont_priv;

    if (TH_IsExternalContainer(cont_name) == true)
    {
        cont_priv = TH_GetExternalContPriv(cont_name);
    }
    else
    {
        cont_priv = TH_GetRegisteredContPriv(cont_name);
    }

    if (cont_priv != NULL)
    {

        list_handle = GetListHandle();

        if (list_handle != NULL)
        {
            list_handle->list = node_list;
            list_handle->start_index = 0u;
            list_handle->req_num_items = ixmlNodeList_length(node_list);
            list_handle->req_priv = cont_priv;

            ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
            list = (UMS_CDS_LIST_HANDLE)list_handle;
        }
    }
    else
    {
        DBG(("Unrecognised container %s", cont_name));
    }

    return list;
}

void TH_SetExtContUpdateParams(const struct UMS_CDS_ExtContainerUpdate *ext_cont_updates,
                               uint32_t ext_cont_num_updates,
                               SYSTEM_STATUS ext_cont_updates_cb_status)
{
    f_ext_cont_updates = ext_cont_updates;
    f_ext_cont_num_updates = ext_cont_num_updates;
    f_ext_cont_updates_cb_status = ext_cont_updates_cb_status;
}

void TH_SetDestroyUpdateObjExpSecureKey(const uint8_t *secure_key_buffer,
                                        uint32_t secure_key_buffer_len)
{
    f_exp_secure_key_buffer = secure_key_buffer;
    f_exp_secure_key_buffer_len = secure_key_buffer_len;
}

