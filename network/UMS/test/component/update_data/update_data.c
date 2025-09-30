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


#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <semaphore.h>
#include <sys/stat.h>
#include <limits.h>
#include <time.h>

#include "CUnit.h"

#include "profile_cfg.h"
#include "ums_c_mock.h"
#include "ums_c_test_callbacks.h"
#include "ums_test.h"
#include "ssm_upnp_mock.h"
#include "timeutils.h"
#include "xmldiff.h"
#include "xml_utils.h"
#include "compare_utils.h"




#define RES(x) RESOURCE_ROOT "update_data/" x

#define STATEVAR_VALUE_SIZE   (64u)
#define MAX_NUM_UPDATED_PROPS (10u)

/* UPnP errors */
#define SSM_UPNP_SOAP_E_INVALID_ACTION 401
#define SSM_UPNP_SOAP_E_INVALID_ARGS   402
#define SSM_UPNP_SOAP_E_ACTION_FAILED  501

/* update asynchronous request structure. sem is posted when X_NDS_UpdateDataAvailable
 * is updated and value contains the updated value. */
struct upd_async_req
{
    sem_t sem;
    char value[STATEVAR_VALUE_SIZE];
};

/* details of update to a property */
struct prop
{
    char *prop_name;
    char *prop_value;
};

/* details of an update (insert, delete, modify) and details of any properties
 * updated. For a bound container set item_type to NULL as the item type will
 * be derived from the container. For an unbound container, set item_type to the
 * appropriate type. */
struct update
{
    const char* locator;
    const char* item_type;
    uint32_t num_props_updated;
    struct prop props[MAX_NUM_UPDATED_PROPS];
};

typedef SYSTEM_STATUS (*UPDATE_FUNC)(const struct UMS_CDS_Update *update,
                                     UMS_CDS_LIST_HANDLE list);

static const long f_standard_timeout_nsec = 220 * MSEC;

IXML_Document *f_doc = NULL;

static const char *f_esc_map[] = { "Result" };

/* Initialises the test suite */
static int init_update_tests(void)
{
    DBG_START_SUITE();

    return set_profile(DEFAULT_CFG);
}

/* Initialises UMS ready for a test */
static int init_ums(void)
{
    int rc;

    rc = TH_PrepareUmsCDSConfig(RES("update_data_config.xml"), NULL);

    if (rc == 0)
    {
        rc = TH_PrepareUmsCDSDb(RES("update_data_db.xml"));

        if (rc == 1)
        {
            TH_CleanupUmsCDSConfig();
        }
    }

    return rc;
}

/* Terminates UMS at the end of a test */
static int term_ums(void)
{
    int rc = 0;

    if (TH_CleanupUmsCDSDb() != 0)
    {
        rc = 1;
    }

    TH_CleanupUmsCDSConfig();

    return rc;
}

/* Callback invoked by SSM mock when X_NDS_UpdateDataAvailable state variable changes */
static void uda_statevar_change_cb(const char *var_val, void *handle)
{
    struct upd_async_req *req = (struct upd_async_req *) handle;
    sem_t *sem = &(req->sem);

    strncpy(req->value, var_val, STATEVAR_VALUE_SIZE);

    (void)sem_post(sem);
}

/* Prepares for a test run by registering for X_NDS_UpdateDataAvailable updates
 * and starting the CDS service. */
static bool prepare_update_test(struct upd_async_req *uda_req)
{
    struct timespec abstime = {0};
    bool ret = true;

    DBG_START_TEST();

    if (init_ums() == 0)
    {
        f_doc = ixmlDocument_createDocument();


        strncpy(uda_req->value, "not-initialised", STATEVAR_VALUE_SIZE);

        setEscapedElements(f_esc_map, ARRAY_SIZE(f_esc_map));

        (void)sem_init(&uda_req->sem, 0, 0u);

        if (mock_SSM_registerStateVarListener("X_NDS_UpdateDataAvailable",
                                              uda_statevar_change_cb,
                                              (void *)uda_req) != 0)
        {
            ret = false;
        }

        if (ret)
        {
            /* Start CDS service then wait for initial update to X_NDS_UpdateDataAvailable */
            if (UMS_CDS_StartService() == UMS_CDS_STATUS_OK)
            {
                (void)timespec_getrel(&abstime, 1, 0);

                if (sem_timedwait(&uda_req->sem, &abstime) != 0)
                {
                    (void)mock_SSM_unregisterStateVarListener("X_NDS_UpdateDataAvailable");
                    (void)sem_destroy(&uda_req->sem);

                    CU_FAIL("Timeout waiting for X_NDS_UpdateDataAvailable");
                    ret = false;
                }
            }
            else
            {
                CU_FAIL("UMS_CDS_StartService failed");
                ret = false;
            }
        }

        if (ret)
        {
            if (strlen(uda_req->value) != 0u)
            {
                (void)mock_SSM_unregisterStateVarListener("X_NDS_UpdateDataAvailable");
                (void)sem_destroy(&uda_req->sem);

                CU_FAIL("State variable not initialised to empty string");
                ret = false;
            }
        }
    }
    else
    {
        CU_FAIL("init_ums failed");
        ret = false;
    }

    return ret;
}

/* Cleans up after test run */
static bool cleanup_update_test(struct upd_async_req *uda_req)
{
    bool ret = true;

    /* In many of the tests, as soon as we see the state variable updated the
     * test completes and we shutdown UMS. This leads to a race condition between
     * the shutdown and the freeing of the state variable update memory, leading
     * to a memory leek. So wait 0.2s before shutting down UMS to allow the memory
     * to be freed. */
    struct timespec sleep_duration = {0, 200000000};
    (void)nanosleep(&sleep_duration, NULL);

    if (UMS_CDS_StopService() != UMS_CDS_STATUS_OK)
    {
        CU_FAIL("UMS_CDS_StopService failed");
        ret = false;
    }

    (void)mock_SSM_unregisterStateVarListener("X_NDS_UpdateDataAvailable");
    (void)sem_destroy(&uda_req->sem);

    ixmlDocument_free(f_doc);

    if (term_ums() != 0)
    {
        CU_FAIL("term_ums failed");
        ret = false;
    }

    return ret;
}

/* Constructs a UMS client list (UMS_CDS_LIST_HANDLE) containing a list of updates */
static UMS_CDS_LIST_HANDLE construct_update_list(const char *cont_name,
                                                 const struct update updates[],
                                                 uint32_t num_updates)
{
    uint32_t i;
    IXML_Element *root;
    UMS_CDS_LIST_HANDLE list = UMS_CDS_NULL_LIST_HANDLE;

    /* add root element <update_list> */
    root = ixmlDocument_createElement(f_doc, (const DOMString)"update_list");

    if (root != NULL)
    {
        if (ixmlNode_appendChild((IXML_Node *)f_doc, (IXML_Node *)root) !=
                (int)IXML_SUCCESS)
        {
            ixmlNode_free((IXML_Node *)root);
        }
        else
        {
            IXML_Element *upd_ele;
            bool fail = false;

            for (i = 0u; (i < num_updates) && (fail == false); i++)
            {
                /* add <item locator=xxx type=yyy > element.
                 * type attribute is not added for bound containers */
                upd_ele = ixmlDocument_createElement(f_doc, (const DOMString)"item");

                if (upd_ele == NULL)
                {
                    fail = true;
                }
                else if (ixmlElement_setAttribute(upd_ele,
                                                  (const DOMString)"locator",
                                                  (const DOMString)updates[i].locator)
                                                  != (int)IXML_SUCCESS)
                {
                    ixmlNode_free((IXML_Node *)upd_ele);
                    fail = true;
                }
                else
                {
                    /* For unbound containers we need to add the type */
                    if (updates[i].item_type != NULL)
                    {
                        if (ixmlElement_setAttribute(upd_ele,
                                                          (const DOMString)"type",
                                                          (const DOMString)updates[i].item_type)
                                                          != (int)IXML_SUCCESS)
                        {
                            ixmlNode_free((IXML_Node *)upd_ele);
                            fail = true;
                        }
                    }

                    if (fail == false)
                    {
                        if (ixmlNode_appendChild((IXML_Node *)root,
                                                 (IXML_Node *)upd_ele)
                                                 != (int)IXML_SUCCESS)
                        {
                            ixmlNode_free((IXML_Node *)upd_ele);
                            fail = true;
                        }
                    }
                }

                /* add any properties */
                if ((fail == false) && (updates[i].num_props_updated != 0u))
                {
                    uint32_t j;

                    for (j = 0u; j < updates[i].num_props_updated; j++)
                    {
                        if (TH_XML_AppendChildElementAndTextNode(
                                    (IXML_Node *)upd_ele,
                                    updates[i].props[j].prop_name,
                                    updates[i].props[j].prop_value) == false)
                        {
                            fail = true;
                            break;
                        }
                    }
                }
            }

            if (fail == false)
            {
                IXML_NodeList *node_list;

                node_list = ixmlElement_getElementsByTagName(root,
                                                             (const DOMString)"item");

                if (node_list != NULL)
                {
                    list = TH_CreateList(node_list, cont_name);
                }
            }
        }
    }

    return list;
}

/* Called to trigger an update. Type of update is specified via update_fn. */
static bool trigger_update(bool unbound_cont_update,
                           const UMS_String ext_cont_id_str,
                           uint32_t ext_cont_update_id,
                           struct upd_async_req *uda_req,
                           const struct update updates[],
                           uint32_t num_updates,
                           UPDATE_FUNC update_fn,
                           long update_timeout,
                           const char *exp_result)
{
    UMS_CDS_LIST_HANDLE update_list = UMS_CDS_NULL_LIST_HANDLE;
    uint32_t cont_id;
    bool timeout = false;

    if (ext_cont_id_str != NULL)
    {
        update_list = construct_update_list((const char *)ext_cont_id_str,
                                            updates,
                                            num_updates);
    }
    else if (unbound_cont_update == false)
    {
        if (TH_GetContainerid("PVR", &cont_id) == true)
        {
            update_list = construct_update_list("PVR", updates, num_updates);
        }
        else
        {
            CU_FAIL("Failed to get container id");
        }
    }
    else
    {
        /* "PVR2" is defined as an unbound container in the config file. */
        if (TH_GetContainerid("PVR2", &cont_id) == true)
        {
            update_list = construct_update_list("PVR2", updates, num_updates);
        }
        else
        {
            CU_FAIL("Failed to get container id");
        }
    }

    if (update_list != UMS_CDS_NULL_LIST_HANDLE)
    {
        SYSTEM_STATUS status;
        struct timespec abstime = {0};
        struct UMS_CDS_Update update_cont_id;

        strncpy(uda_req->value, "", STATEVAR_VALUE_SIZE);

        /* is this an external container? */
        if (ext_cont_id_str == NULL)
        {
            update_cont_id.is_reg_container = true;
            update_cont_id.u.reg_container_id = cont_id;
        }
        else
        {
            update_cont_id.is_reg_container = false;
            update_cont_id.u.ext_cont_details.ext_cont_id_str = ext_cont_id_str;
            update_cont_id.u.ext_cont_details.container_type =
                TH_GetContainerType("ALBUM_CONT");
            update_cont_id.u.ext_cont_details.priv =
                TH_GetExternalContPriv((const char *)ext_cont_id_str);
            update_cont_id.u.ext_cont_details.update_id = ext_cont_update_id;
        }

        status = update_fn(&update_cont_id, update_list);
        CU_ASSERT_EQUAL(status, UMS_CDS_STATUS_OK);

        (void)timespec_getrel(&abstime, 0, update_timeout);

        if (sem_timedwait(&uda_req->sem, &abstime) != 0)
        {
            timeout = true;
            DBG(("Timeout waiting for X_NDS_UpdateDataAvailable.\n"));
        }
        else
        {
            CU_ASSERT(strcmp(uda_req->value, exp_result) == 0);
        }
    }
    else
    {
        CU_FAIL("Failed to create update list");
    }

    return timeout;
}

static int setParam(IXML_Document *doc,
                    const char *param_name,
                    const char *value)
{
    int status = 1;
    IXML_NodeList *nl = ixmlDocument_getElementsByTagName(doc,
                                                          (const DOMString) param_name);

    if (nl != NULL)
    {
        IXML_Node *node = ixmlNodeList_item(nl, 0u);

        if (TH_XML_AppendNewTextNode((IXML_Element *)node, value) == true)
        {
            status = 0;
        }

        ixmlNodeList_free(nl);
    }

    return status;
}

static const DOMString getParamText(IXML_Document *doc,
                                    const char *param_name)
{
    const DOMString text = NULL;
    IXML_NodeList *nl = ixmlDocument_getElementsByTagName(doc, (const DOMString)param_name);

    if (nl != NULL)
    {
        IXML_Node *elem_node;
        IXML_Node *text_node = NULL;

        elem_node = ixmlNodeList_item(nl, 0u);

        if (elem_node != NULL)
        {
            text_node = ixmlNode_getFirstChild(elem_node);
        }

        if (text_node != NULL)
        {
            if (ixmlNode_getNodeType(text_node) == (unsigned short)eTEXT_NODE)
            {
                text = ixmlNode_getNodeValue(text_node);
            }
        }

        ixmlNodeList_free(nl);
    }

    return text;
}

static int getUintParam(IXML_Document *doc,
                        const char *param_name,
                        uint32_t *val)
{
    int status = 1;
    const DOMString text = getParamText(doc, param_name);

    if (text != NULL)
    {
        uint32_t temp;

        if (sscanf((const char *)text, "%u", &temp) == 1)
        {
            *val = temp;
            status = 0;
        }
    }

    return status;
}

/* Creates a X_NDS_GetUpdateData request */
static IXML_Document *createRequest(const char *container_id,
                                    const char *req_upd_id)
{
    IXML_Document *req = NULL;
    const char *base =
            "<u:X_NDS_GetUpdateData xmlns:u=\"urn:schemas-upnp-org:service:ContentDirectory:2\""
            "   xmlns:vx=\"urn:schemas-nds-com:metadata-1-0\""
            "   xmlns:upnp=\"urn:schemas-upnp-org:metadata-1-0/upnp/\""
            "   xmlns:dc=\"http://purl.org/dc/elements/1.1/\">"
            "  <ContainerID/>"
            "  <ReqUpdateID/>"
            "  <StartingIndex>0</StartingIndex>"
            "  <RequestedCount>0</RequestedCount>"
            "</u:X_NDS_GetUpdateData>";

    req = ixmlParseBuffer(base);

    if (req == NULL)
    {
        DBG(("ixmlParseBuffer() failed.\n"));
    }
    else
    {
        int status = 0;

        if (setParam(req, "ContainerID", container_id) != 0)
        {
            DBG(("setParam() on ContainerID failed.\n"));
            status = 1;
        }

        if (setParam(req, "ReqUpdateID", req_upd_id) != 0)
        {
            DBG(("setParam() on ReqUpdateID failed.\n"));
            status = 1;
        }

        if (status != 0)
        {
            ixmlDocument_free(req);
            req = NULL;
        }
    }

    return req;
}

/* Executes a X_NDS_GetUpdateData action and parses the result */
static int getUpdateData(const char *container_id,
                         const char *req_upd_id,
                         int32_t *upnp_err,
                         IXML_Document **result_doc,
                         uint32_t *num_returned,
                         uint32_t *total_matches)
{
    int status = 1;

    IXML_Document *doc = createRequest(container_id, req_upd_id);

    if (doc == NULL)
    {
        DBG(("createRequest() failed.\n"));
    }
    else
    {
        IXML_Node *req_node = ixmlNode_getFirstChild((IXML_Node *)doc);
        IXML_Document *resp_doc = NULL;
        SYSTEM_STATUS sys_status;

        /* The actual test */
        sys_status = mock_UMS_AsyncAction("X_NDS_GetUpdateData",
                                          req_node, &resp_doc, upnp_err);

        if ((SYSTEM_STATUS_IS_OK(sys_status)) &&
            (*upnp_err == 0))
        {
            const DOMString result = NULL;

            /* assume failure */
            status = 1;

            if (getUintParam(resp_doc, "NumberReturned", num_returned)
                    != 0)
            {
                DBG(("getUintParam() on <NumberReturned> failed.\n"));
            }
            else if (getUintParam(resp_doc, "TotalMatches", total_matches)
                    != 0)
            {
                DBG(("getUintParam() on <TotalMatches> failed.\n"));
            }
            else
            {
                result = getParamText(resp_doc, "Result");
            }

            if (result != NULL)
            {
                IXML_Document *temp = ixmlParseBuffer((const char *)result);

                if (temp != NULL)
                {
                    *result_doc = temp;
                    status = 0;
                }
            }
            else
            {
                DBG(("getParamText() on <Result> failed.\n"));
            }

            ixmlDocument_free(resp_doc);
        }
        else
        {
            status = 1;
        }

        ixmlDocument_free(doc);
    }

    return status;
}

/* Returns the total number of updates */
static uint32_t getNumUpdateNodes(IXML_Document *doc)
{
    IXML_NodeList *nl;

    uint32_t numUpdateNodes = 0u;

    nl = ixmlDocument_getElementsByTagName(doc, (const DOMString)"vx:objUpdate");
    if (nl != NULL)
    {
        numUpdateNodes += ixmlNodeList_length(nl);
        ixmlNodeList_free(nl);
    }

    nl = ixmlDocument_getElementsByTagName(doc, (const DOMString)"vx:objAdd");
    if (nl != NULL)
    {
        numUpdateNodes += ixmlNodeList_length(nl);
        ixmlNodeList_free(nl);
    }

    nl = ixmlDocument_getElementsByTagName(doc, (const DOMString)"vx:objDelete");
    if (nl != NULL)
    {
        numUpdateNodes += ixmlNodeList_length(nl);
        ixmlNodeList_free(nl);
    }
    return numUpdateNodes;
}

/* Runs a X_NDS_GetUpdateData test */
static int run_gud_test(const char *cont_id_str,
                        uint32_t req_upd_id,
                        const char *update_name)
{
    int status = 1;
    char ums_exp[_POSIX_PATH_MAX] = RESOURCE_ROOT;
    char req_upd_id_text[STR_FORMATTED_UINT_STORAGE];
    IXML_Document *ums_out_doc = NULL;
    IXML_Document *ums_exp_doc = NULL;

    (void)snprintf(ums_exp, sizeof(ums_exp), RESOURCE_ROOT "update_data/%s.xml",
                   update_name);

    (void)snprintf(req_upd_id_text, sizeof(req_upd_id_text), "%u", req_upd_id);

    ums_exp_doc = ixmlLoadDocument(ums_exp);

    CU_ASSERT(ums_exp_doc != NULL);

    if (ums_exp_doc != NULL)
    {
        uint32_t num_updates = getNumUpdateNodes(ums_exp_doc);
        uint32_t num_returned;
        uint32_t total_matches;

        int32_t upnp_err;

        status = getUpdateData(cont_id_str,
                               req_upd_id_text,
                               &upnp_err,
                               &ums_out_doc,
                               &num_returned,
                               &total_matches);

        CU_ASSERT(status == 0);
        CU_ASSERT(num_returned == num_updates);
        CU_ASSERT(total_matches == num_updates);
        CU_ASSERT(ums_out_doc != NULL);

        if ((status == 0) &&
            (ums_out_doc != NULL))
        {
            int node_compare = compareNodes_debug("update_data", update_name,
                                                  (IXML_Node *)ums_out_doc,
                                                  (IXML_Node *)ums_exp_doc);

            CU_ASSERT(node_compare == 0);

            if (node_compare != 0)
            {
                status = 1;
            }
        }
        else
        {
            status = 1;
        }
    }

    return status;
}

/* Invokes a X_NDS_GetUpdateData action and verifies that this fails */
static int run_failure_test(IXML_Document *doc, int32_t exp_upnp_err)
{
    int result = 1;
    IXML_Node *req_node = ixmlNode_getFirstChild((IXML_Node *)doc);
    IXML_Document *resp_doc = NULL;
    SYSTEM_STATUS status;
    int32_t upnp_err;

    status = mock_UMS_AsyncAction("X_NDS_GetUpdateData",
                                  req_node, &resp_doc, &upnp_err);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        CU_FAIL("mock_UMS_AsyncAction() failed");
    }
    else if (upnp_err == 0)
    {
        CU_FAIL("UPNP OK returned");
    }
    else if (upnp_err != exp_upnp_err)
    {
        CU_FAIL("UPNP error mismatch");
    }
    else
    {
        result = 0; /* test passed */
    }

    if (resp_doc != NULL)
    {
        ixmlDocument_free(resp_doc);
    }

    return result;
}

/* Invokes a X_NDS_GetUpdateData action and verifies that this fails */
static int run_gud_failure_test(const char *container_id,
                                const char *update_id,
                                int32_t exp_upnp_err)
{
    int result = 1;
    IXML_Document *doc = createRequest(container_id, update_id);

    if (doc == NULL)
    {
        CU_FAIL("createRequest() failed");
    }
    else
    {
        result = run_failure_test(doc, exp_upnp_err);
        ixmlDocument_free(doc);
    }

    return result;
}

/* Invokes a X_NDS_GetUpdateData action with an invalid CDS version number */
static int run_gud_invalid_cds_version_test(int32_t exp_upnp_err)
{
    int result = 1;
    IXML_Document *req = NULL;
    const char *invalid_version =
            "<u:X_NDS_GetUpdateData xmlns:u=\"urn:schemas-upnp-org:service:ContentDirectory:3\""
            "</u:X_NDS_GetUpdateData>";

    req = ixmlParseBuffer(invalid_version);

    if (req == NULL)
    {
        DBG(("ixmlParseBuffer() failed.\n"));
    }
    else
    {
        result = run_failure_test(req, exp_upnp_err);
        ixmlDocument_free(req);
    }

    return result;
}

/* Tests get update data fails with invalid action name */
static int run_gud_invalid_local_name_test(int32_t exp_upnp_err)
{
    int result = 1;
    IXML_Document *req = NULL;
    const char *invalid_local_name =
            "<u:NDS_GetUpdateData xmlns:u=\"urn:schemas-upnp-org:service:ContentDirectory:2\""
            "</u:NDS_GetUpdateData>";

    req = ixmlParseBuffer(invalid_local_name);

    if (req == NULL)
    {
        DBG(("ixmlParseBuffer() failed.\n"));
    }
    else
    {
        result = run_failure_test(req, exp_upnp_err);
        ixmlDocument_free(req);
    }

    return result;
}

/*************
 *   TESTS   *
 *************/

static void test_ud_insert(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL, 0u},
                               {"3:5:8", NULL, 0u},
                               {"4:6:7", NULL, 0u}};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_InsertObjNotify,
                             f_standard_timeout_nsec,
                             "2,1");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_ud_delete(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL, 0u},
                               {"3:5:8", NULL,  0u},
                               {"4:6:7", NULL, 0u}};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_DeleteObjNotify,
                             f_standard_timeout_nsec,
                             "2,1");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_ud_update(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL,
                                2u,
                                {
                                    {"dc:title", "Weather"},
                                    {"dc:description", "Today's weather"}
                                }
                              }};

    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_UpdateObjNotify,
                             f_standard_timeout_nsec,
                             "2,1");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_ud_gtudperiod(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL, 0u},
                               {"3:5:8", NULL, 0u},
                               {"4:6:7", NULL, 0u}};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_InsertObjNotify,
                             f_standard_timeout_nsec,
                             "2,1");
    CU_ASSERT_EQUAL(timeout, false);

    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_DeleteObjNotify,
                             f_standard_timeout_nsec,
                             "2,2,2,1");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_ud_ltudperiod(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL, 0u},
                               {"3:5:8", NULL, 0u},
                               {"4:6:7", NULL, 0u}};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    /* Only wait for 100ms, we don't expect an update */
    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_InsertObjNotify,
                             100 * MSEC,
                             "");
    CU_ASSERT_EQUAL(timeout, true);

    /* Wait another 100ms (+overshoot), we should get an update this time */
    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_DeleteObjNotify,
                             120 * MSEC,
                             "2,2,2,1");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_gud_insert(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL, 0u},
                               {"3:5:8", NULL, 0u},
                               {"4:6:7", NULL, 0u}};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_InsertObjNotify,
                             f_standard_timeout_nsec,
                             "2,1");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(run_gud_test("2", 1u, "gud_ins") == 0);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_gud_delete(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL, 0u},
                               {"3:5:8", NULL, 0u},
                               {"4:6:7", NULL, 0u}};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_DeleteObjNotify,
                             f_standard_timeout_nsec,
                             "2,1");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(run_gud_test("2", 1u, "gud_del") == 0);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_gud_delete_unbound(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", "PVR_OBJ", 0u},
                               {"3:5:8", "PVR_OBJ", 0u},
                               {"4:6:7", "PVR_OBJ", 0u}};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(true,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_DeleteObjNotify,
                             f_standard_timeout_nsec,
                             "\\PVR2,1");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(run_gud_test("\\PVR2", 1u, "gud_del_unbound") == 0);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_gud_update(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL,
                                2u,
                                {
                                    {"dc:title", "Weather"},
                                    {"dc:description", "Today's weather"}
                                }
                              }};

    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_UpdateObjNotify,
                             f_standard_timeout_nsec,
                             "2,1");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(run_gud_test("2", 1u, "gud_upd") == 0);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_gud_gtudperiod(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL, 0u},
                               {"3:5:8", NULL, 0u},
                               {"4:6:7", NULL, 0u}};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_InsertObjNotify,
                             f_standard_timeout_nsec,
                             "2,1");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(run_gud_test("2", 1u, "gud_ins") == 0);

    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_DeleteObjNotify,
                             f_standard_timeout_nsec,
                             "2,2,2,1");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(run_gud_test("2", 1u, "gud_ins") == 0);
    CU_ASSERT(run_gud_test("2", 2u, "gud_del2") == 0);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_gud_ltudperiod(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL, 0u},
                               {"3:5:8", NULL, 0u},
                               {"4:6:7", NULL, 0u}};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    /* Only wait for 100ms, we don't expect an update */
    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_InsertObjNotify,
                             100 * MSEC,
                             "");
    CU_ASSERT_EQUAL(timeout, true);

    /* Wait another 100ms (+overshoot), we should get an update this time */
    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_DeleteObjNotify,
                             120 * MSEC,
                             "2,2,2,1");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(run_gud_test("2", 1u, "gud_ins") == 0);
    CU_ASSERT(run_gud_test("2", 2u, "gud_del2") == 0);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_gud_expire_list_len_exceeded(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL, 0u},
                               {"3:5:8", NULL, 0u},
                               {"4:6:7", NULL, 0u}};
    bool timeout;

    /* Load UD short list profile for this test */
    if (set_profile(UD_SHORT_LIST_CFG) == 0)
    {
        CU_ASSERT_FATAL(prepare_update_test(&uda_req));

        /* first update */
        timeout = trigger_update(false,
                                 NULL,
                                 0u,
                                 &uda_req,
                                 updates,
                                 ARRAY_SIZE(updates),
                                 UMS_CDS_InsertObjNotify,
                                 f_standard_timeout_nsec,
                                 "2,1");
        CU_ASSERT_EQUAL(timeout, false);

        /* enough space for second update */
        timeout = trigger_update(false,
                                 NULL,
                                 0u,
                                 &uda_req,
                                 updates,
                                 ARRAY_SIZE(updates),
                                 UMS_CDS_DeleteObjNotify,
                                 f_standard_timeout_nsec,
                                 "2,2,2,1");
        CU_ASSERT_EQUAL(timeout, false);

        /* not enough space for third update, first should expire */
        timeout = trigger_update(false,
                                 NULL,
                                 0u,
                                 &uda_req,
                                 updates,
                                 ARRAY_SIZE(updates),
                                 UMS_CDS_InsertObjNotify,
                                 f_standard_timeout_nsec,
                                 "2,3,2,2");
        CU_ASSERT_EQUAL(timeout, false);

        /* double check that the update really has expired. */
        CU_ASSERT(run_gud_failure_test("2", "1",
                                                   SSM_UPNP_SOAP_E_ACTION_FAILED) == 0);

        CU_ASSERT(cleanup_update_test(&uda_req));
    }
    else
    {
        CU_FAIL("Failed to load alternate HN profile");
    }

    /* Set back to default profile for next test */
    CU_ASSERT(set_profile(DEFAULT_CFG) == 0);
}

static void test_gud_invalid_container(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL, 0u},
                               {"4:6:7", NULL, 0u}};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_InsertObjNotify,
                             f_standard_timeout_nsec,
                             "2,1");
    CU_ASSERT_EQUAL(timeout, false);

    /* Container "10" is invalid, expect failure */
    CU_ASSERT(run_gud_failure_test("10", "1",
                                               SSM_UPNP_SOAP_E_ACTION_FAILED) == 0);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_gud_invalid_id(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL, 0u},
                               {"4:6:7", NULL, 0u}};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_InsertObjNotify,
                             f_standard_timeout_nsec,
                             "2,1");
    CU_ASSERT_EQUAL(timeout, false);

    /* Update id 99 is invalid, expect failure */
    CU_ASSERT(run_gud_failure_test("2", "99", SSM_UPNP_SOAP_E_ACTION_FAILED) == 0);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_gud_unparseable_id(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL, 0u},
                               {"4:6:7", NULL, 0u}};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(false,
                             NULL,
                             0u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_InsertObjNotify,
                             f_standard_timeout_nsec,
                             "2,1");
    CU_ASSERT_EQUAL(timeout, false);

    /* Container "10" is invalid, expect failure */
    CU_ASSERT(run_gud_failure_test("2", "INVALID",
                                               SSM_UPNP_SOAP_E_INVALID_ARGS) == 0);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_gud_invalid_cds_version(void)
{
    struct upd_async_req uda_req;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    CU_ASSERT(run_gud_invalid_cds_version_test(SSM_UPNP_SOAP_E_INVALID_ACTION) == 0);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_gud_invalid_local_name(void)
{
    struct upd_async_req uda_req;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    CU_ASSERT(run_gud_invalid_local_name_test(SSM_UPNP_SOAP_E_INVALID_ACTION) == 0);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_gud_expire(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"2:4:5", NULL, 0u},
                               {"3:5:8", NULL, 0u},
                               {"4:6:7", NULL, 0u}};
    bool timeout;

    /* Load UD low memory profile for this test */
    if (set_profile(UD_LOW_MEM_CFG) == 0)
    {
        if (prepare_update_test(&uda_req))
        {
            timeout = trigger_update(false,
                                     NULL,
                                     0u,
                                     &uda_req,
                                     updates,
                                     ARRAY_SIZE(updates),
                                     UMS_CDS_InsertObjNotify,
                                     f_standard_timeout_nsec,
                                     "2,1");
            CU_ASSERT_EQUAL(timeout, false);
            CU_ASSERT(run_gud_test("2", 1u, "gud_ins") == 0);

            /* Not enough space for both updates, so 1st update should expire */
            timeout = trigger_update(false,
                                     NULL,
                                     0u,
                                     &uda_req,
                                     updates,
                                     ARRAY_SIZE(updates),
                                     UMS_CDS_DeleteObjNotify,
                                     f_standard_timeout_nsec,
                                     "2,2");
            CU_ASSERT_EQUAL(timeout, false);

            CU_ASSERT(run_gud_failure_test("2", "1",
                                           SSM_UPNP_SOAP_E_ACTION_FAILED) == 0);

            CU_ASSERT(run_gud_test("2", 2u, "gud_del2") == 0);

            CU_ASSERT(cleanup_update_test(&uda_req));
        }
        else
        {
            CU_FAIL("Test preparation failed");
        }
    }
    else
    {
        CU_FAIL("Failed to load alternate HN profile");
    }

    CU_ASSERT(set_profile(DEFAULT_CFG) == 0); /* Set back to normal HN profile */
}

static void test_ud_ext_cont_insert(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"Post", "AUDIO_OBJ", 0u},
                               {"Homogenic", "AUDIO_OBJ", 0u},
                               {"Supernature", "AUDIO_OBJ", 0u}};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(false,
                             U("\\Home\\Albums"),
                             5u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_InsertObjNotify,
                             f_standard_timeout_nsec,
                             "\\Home\\Albums,5");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(run_gud_test("\\Home\\Albums", 5u, "gud_ext_ins") == 0);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_ud_ext_cont_delete(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"Post", "AUDIO_OBJ", 0u},
                               {"Homogenic", "AUDIO_OBJ", 0u}};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(false,
                             U("\\Home\\Albums"),
                             6u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_DeleteObjNotify,
                             f_standard_timeout_nsec,
                             "\\Home\\Albums,6");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(run_gud_test("\\Home\\Albums", 6u, "gud_ext_del") == 0);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

static void test_ud_ext_cont_update(void)
{
    struct upd_async_req uda_req;
    struct update updates[] = {{"Supernature", "AUDIO_OBJ", 2u,
                                {
                                    {"upnp:artist", "Bjork"},
                                    {"upnp:album", "Vespertine"}
                                }
                              }};
    bool timeout;

    CU_ASSERT_FATAL(prepare_update_test(&uda_req));

    timeout = trigger_update(false,
                             U("\\Home\\Albums"),
                             7u,
                             &uda_req,
                             updates,
                             ARRAY_SIZE(updates),
                             UMS_CDS_UpdateObjNotify,
                             f_standard_timeout_nsec,
                             "\\Home\\Albums,7");
    CU_ASSERT_EQUAL(timeout, false);

    CU_ASSERT(run_gud_test("\\Home\\Albums", 7u, "gud_ext_upd") == 0);

    CU_ASSERT(cleanup_update_test(&uda_req));
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_update_data_tests[] =
{
    /* X_NDS_UpdateDataAvailable tests */
    { "UpdateDataAvailable, insert", test_ud_insert},
    { "UpdateDataAvailable, delete", test_ud_delete},
    { "UpdateDataAvailable, update", test_ud_update},
    { "UpdateDataAvailable, 2 updates with gap greater than update period", test_ud_gtudperiod },
    { "UpdateDataAvailable, 2 updates within an update period", test_ud_ltudperiod },

    /* X_NDS_GetUpdateData tests */
    { "GetUpdateData, insert", test_gud_insert },
    { "GetUpdateData, delete", test_gud_delete },
    { "GetUpdateData, modify", test_gud_update },
    { "GetUpdateData, 2 updates with gap greater than update period", test_gud_gtudperiod },
    { "GetUpdateData, 2 updates within an update period", test_gud_ltudperiod },
    { "GetUpdateData, list length expiry test (max 2, 3 updates)", test_gud_expire_list_len_exceeded },
    { "GetUpdateData, delete on unbound container", test_gud_delete_unbound },

    /* X_NDS_GetUpdateData failure tests */
    { "GetUpdateData, invalid container", test_gud_invalid_container },
    { "GetUpdateData, invalid update ID", test_gud_invalid_id },
    { "GetUpdateData, unparseable update ID", test_gud_unparseable_id },
    { "GetUpdateData, invalid CDS version", test_gud_invalid_cds_version },
    { "GetUpdateData, invalid local name", test_gud_invalid_local_name },

    /* Expiry test */
    { "Two updates, 2nd doesn't fit", test_gud_expire },

    /* External container tests for X_NDS_UpdateDataAvailable and  X_NDS_GetUpdateData */
    { "UpdateDataAvailable and Get, insert - ext container", test_ud_ext_cont_insert},
    { "UpdateDataAvailable and Get, delete - ext container", test_ud_ext_cont_delete},
    { "UpdateDataAvailable and Get, update - ext container", test_ud_ext_cont_update},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo update_data =
{
    "X_NDS_GetUpdateData tests",
    init_update_tests,
    NULL,
    f_update_data_tests
};

