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
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef UMS_MEMWATCH
#include "memwatch.h"
#endif

#include "system_common.h"
#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_scp.h"
#include "ums_cds.h"

#include "cds_scp.h"
#include "cds_containers.h"
#include "cds_items.h"
#include "CUnit.h"
#include "TestDB.h"
#include "ums_test.h"
#include "profile_cfg.h"
#include "test_scp_tree_nav.h"
#include "ums_c_mock.h"
#include "ums_c_test_callbacks.h"
#include "ums_scp_tree.h"
#include "ums_scp_tree_stack.h"
#include "scp.tab.h"


#define RES(x) RESOURCE_ROOT "cdss_scp/" x

struct scp_tree_template
{
    struct UMS_SCP_Node *pNodeTemplate;
    int size;
    bool ignore_vals;
};

enum prop_id
{
    BOOKING_TYPE = 0u,
    PROGRAM_ID,
    CHANNEL_ID,
    GENRE,
    TITLE,
    DESC,
    CLASS,
    SCHED_START_TIME,
    SCHED_END_TIME,
    INVALID_PROP_ID /* Add any new property above this */
};

struct ums_prop_table
{
    enum prop_id property_id;
    char *property_string;
    uint32_t ums_prop_id;

};

static struct scp_tree_template f_filter = {NULL, 0, true};

struct ums_prop_table prop_table_list[]
                = {{BOOKING_TYPE, "vx:X_bookingType", UMS_CDS_UNDEFINED_PROP_ID},
                  {PROGRAM_ID, "upnp:programID", UMS_CDS_UNDEFINED_PROP_ID},
                  {CHANNEL_ID, "upnp:channelID", UMS_CDS_UNDEFINED_PROP_ID},
                  {GENRE, "upnp:genre", UMS_CDS_UNDEFINED_PROP_ID},
                  {TITLE, "dc:title", UMS_CDS_UNDEFINED_PROP_ID},
                  {DESC, "dc:description", UMS_CDS_UNDEFINED_PROP_ID},
                  {CLASS, "upnp:class", UMS_CDS_UNDEFINED_PROP_ID},
                  {SCHED_START_TIME, "upnp:scheduledStartTime", UMS_CDS_UNDEFINED_PROP_ID},
                  {SCHED_END_TIME, "upnp:scheduledEndTime", UMS_CDS_UNDEFINED_PROP_ID},
                  {INVALID_PROP_ID, NULL, UMS_CDS_UNDEFINED_PROP_ID}/* Add any new property above this */};

static void CreateTemplate_1(void)
{
    struct UMS_SCP_Node *pNewTemplate = NULL;
    size_t size;
    /* Creates a template for the search criteria as below
    const char *pSearchCriteria = "(vx:X_bookingType = \"2\") and "
                                  "(upnp:programID = \"0\") and "
                                  "((upnp:channelID = \"3\") or "
                                  "(upnp:channelID = \"4\")) or "
                                  "(upnp:channelID = \"5\")";
    */

    size = sizeof(*pNewTemplate) * 10u;

    pNewTemplate = (struct UMS_SCP_Node *)malloc(size);

    CU_ASSERT_NOT_EQUAL(pNewTemplate, NULL);

    if (pNewTemplate != NULL)
    {
        memset(pNewTemplate, 0, size);

        pNewTemplate[0].opType = UMS_SCP_BINARY;
        pNewTemplate[0].operation.binaryOp.cds_op = UMS_SCP_OP_AND;
        pNewTemplate[0].operation.binaryOp.lNode = &pNewTemplate[9];
        pNewTemplate[0].operation.binaryOp.rNode = &pNewTemplate[8];

        pNewTemplate[1].opType = UMS_SCP_UNARY;
        pNewTemplate[1].operation.unaryOp.cds_op = UMS_SCP_RPAREN;

        pNewTemplate[2].opType = UMS_SCP_BINARY;
        pNewTemplate[2].operation.binaryOp.cds_op = UMS_SCP_OP_OR;
        pNewTemplate[2].operation.binaryOp.lNode = &pNewTemplate[6];
        pNewTemplate[2].operation.binaryOp.rNode = &pNewTemplate[5];

        pNewTemplate[3].opType = UMS_SCP_BASIC;
        pNewTemplate[3].operation.relOp.ums_prop_id =
                             prop_table_list[CHANNEL_ID].ums_prop_id;
        pNewTemplate[3].operation.relOp.cds_op = UMS_SCP_OP_EQ;
        pNewTemplate[3].operation.relOp.value = "5";

        pNewTemplate[4].opType = UMS_SCP_BINARY;
        pNewTemplate[4].operation.binaryOp.cds_op = UMS_SCP_OP_OR;
        pNewTemplate[4].operation.binaryOp.lNode = &pNewTemplate[0];
        pNewTemplate[4].operation.binaryOp.rNode = &pNewTemplate[3];

        pNewTemplate[5].opType = UMS_SCP_BASIC;
        pNewTemplate[5].operation.relOp.ums_prop_id =
                             prop_table_list[CHANNEL_ID].ums_prop_id;
        pNewTemplate[5].operation.relOp.cds_op = UMS_SCP_OP_EQ;
        pNewTemplate[5].operation.relOp.value = "4";

        pNewTemplate[6].opType = UMS_SCP_BASIC;
        pNewTemplate[6].operation.relOp.ums_prop_id =
                              prop_table_list[CHANNEL_ID].ums_prop_id;
        pNewTemplate[6].operation.relOp.cds_op = UMS_SCP_OP_EQ;
        pNewTemplate[6].operation.relOp.value = "3";

        pNewTemplate[7].opType = UMS_SCP_BINARY;
        pNewTemplate[7].operation.binaryOp.cds_op = UMS_SCP_OP_AND;

        pNewTemplate[8].opType = UMS_SCP_BASIC;
        pNewTemplate[8].operation.relOp.ums_prop_id
                            = prop_table_list[PROGRAM_ID].ums_prop_id;
        pNewTemplate[8].operation.relOp.cds_op = UMS_SCP_OP_EQ;
        pNewTemplate[8].operation.relOp.value = "0";

        pNewTemplate[9].opType = UMS_SCP_BASIC;
        pNewTemplate[9].operation.relOp.ums_prop_id
                            = prop_table_list[BOOKING_TYPE].ums_prop_id;
        pNewTemplate[9].operation.relOp.cds_op = UMS_SCP_OP_EQ;
        pNewTemplate[9].operation.relOp.value = "2";

        f_filter.pNodeTemplate = pNewTemplate;
        f_filter.size = 10;
        f_filter.ignore_vals = false;
    }
}

static void CreateTemplate_2(void)
{
    /* Creates a template for the search criteria as below
        (upnp:channelID = "1:2:45") and ((upnp:scheduledEndTime > "2010-10-29T15:44:32.345Z"
         * and upnp:scheduledStartTime < "2010-10-29T15:44:37.000Z")

                                   AND
                                  /   \
                                 /     \
                                ()     ()
                               /         \
                              /           \
       upnp:channelID = "1:2:45"          \
                                            \
                                           AND
                                          /   \
                                         /     \
                                        ()     ()
                                       /         \
                                      /           \
                  upnp:scheduledEndTime >       upnp:scheduledStartTime <
                  "2010-10-29T15:44:32.345Z "   "2010-10-29T15:44:37.000Z"
    */

    struct UMS_SCP_Node *pNewTemplate;
    size_t size;

    size = sizeof(*pNewTemplate) * 5u;

    pNewTemplate = malloc(size);

    if (pNewTemplate != NULL)
    {
        memset(pNewTemplate, 0, size);

        pNewTemplate[0].opType = UMS_SCP_BINARY;
        pNewTemplate[0].operation.binaryOp.cds_op = UMS_SCP_OP_AND;
        pNewTemplate[0].operation.binaryOp.lNode = &pNewTemplate[4];
        pNewTemplate[0].operation.binaryOp.rNode = &pNewTemplate[1];

        pNewTemplate[1].opType = UMS_SCP_BINARY;
        pNewTemplate[1].operation.binaryOp.cds_op = UMS_SCP_OP_AND;
        pNewTemplate[1].operation.binaryOp.lNode = &pNewTemplate[3];
        pNewTemplate[1].operation.binaryOp.rNode = &pNewTemplate[2];

        pNewTemplate[2].opType = UMS_SCP_BASIC;
        pNewTemplate[2].operation.relOp.ums_prop_id =
                               prop_table_list[SCHED_START_TIME].ums_prop_id;
        pNewTemplate[2].operation.relOp.cds_op = UMS_SCP_OP_LT;
        pNewTemplate[2].operation.relOp.value = "2010-10-29T15:44:37.000Z";

        pNewTemplate[3].opType = UMS_SCP_BASIC;
        pNewTemplate[3].operation.relOp.ums_prop_id =
                                prop_table_list[SCHED_END_TIME].ums_prop_id;
        pNewTemplate[3].operation.relOp.cds_op = (int)UMS_SCP_OP_GT;
        pNewTemplate[3].operation.relOp.value = "2010-10-29T15:44:32.345Z";

        pNewTemplate[4].opType = UMS_SCP_BASIC;
        pNewTemplate[4].operation.relOp.ums_prop_id =
                                prop_table_list[CHANNEL_ID].ums_prop_id;
        pNewTemplate[4].operation.relOp.cds_op = (int)UMS_SCP_OP_EQ;
        pNewTemplate[4].operation.relOp.value = "1:2:45";

        f_filter.pNodeTemplate = pNewTemplate;
        f_filter.size = 5;
        f_filter.ignore_vals = true;
    }
}

static void CreateTemplate_LeftIncline(void)
{
    struct UMS_SCP_Node *pNewTemplate = NULL;
    size_t size;
    /* Creates a template for the search criteria as below
    const char *sSearchCriteriaList = "(upnp:channelID = \"3\") and "
                                      "(dc:title = \"abc\") and
                                      "(vx:X_bookingType = \"2\") and "
                                      "(upnp:programID = \"0\")";

    */

    size = sizeof(*pNewTemplate) * 7u;

    pNewTemplate = (struct UMS_SCP_Node *)malloc(size);

    CU_ASSERT_NOT_EQUAL(pNewTemplate, NULL);

    if (pNewTemplate != NULL)
    {
        memset(pNewTemplate, 0, size);

        pNewTemplate[0].opType = UMS_SCP_BINARY;
        pNewTemplate[0].operation.binaryOp.cds_op = UMS_SCP_OP_AND;
        pNewTemplate[0].operation.binaryOp.lNode = &pNewTemplate[2];
        pNewTemplate[0].operation.binaryOp.rNode = &pNewTemplate[1];

        pNewTemplate[1].opType = UMS_SCP_BASIC;
        pNewTemplate[1].operation.relOp.ums_prop_id
                              = prop_table_list[TITLE].ums_prop_id;
        pNewTemplate[1].operation.relOp.cds_op = UMS_SCP_OP_EQ;
        pNewTemplate[1].operation.relOp.value = "abc";

        pNewTemplate[2].opType = UMS_SCP_BINARY;
        pNewTemplate[2].operation.binaryOp.cds_op = UMS_SCP_OP_AND;
        pNewTemplate[2].operation.binaryOp.lNode = &pNewTemplate[4];
        pNewTemplate[2].operation.binaryOp.rNode = &pNewTemplate[3];

        pNewTemplate[3].opType = UMS_SCP_BASIC;
        pNewTemplate[3].operation.relOp.ums_prop_id
                             = prop_table_list[CHANNEL_ID].ums_prop_id;
        pNewTemplate[3].operation.relOp.cds_op = UMS_SCP_OP_EQ;
        pNewTemplate[3].operation.relOp.value = "3";

        pNewTemplate[4].opType = UMS_SCP_BINARY;
        pNewTemplate[4].operation.binaryOp.cds_op = UMS_SCP_OP_AND;
        pNewTemplate[4].operation.binaryOp.lNode = &pNewTemplate[6];
        pNewTemplate[4].operation.binaryOp.rNode = &pNewTemplate[5];


        pNewTemplate[5].opType = UMS_SCP_BASIC;
        pNewTemplate[5].operation.relOp.ums_prop_id =
                              prop_table_list[PROGRAM_ID].ums_prop_id;
        pNewTemplate[5].operation.relOp.cds_op = UMS_SCP_OP_EQ;
        pNewTemplate[5].operation.relOp.value = "0";

        pNewTemplate[6].opType = UMS_SCP_BASIC;
        pNewTemplate[6].operation.relOp.ums_prop_id =
                             prop_table_list[BOOKING_TYPE].ums_prop_id;
        pNewTemplate[6].operation.relOp.cds_op = UMS_SCP_OP_EQ;
        pNewTemplate[6].operation.relOp.value = "2";


        f_filter.pNodeTemplate = pNewTemplate;
        f_filter.size = 7;
        f_filter.ignore_vals = false;
    }
}

static void CreateTemplate_SortNodes(void)
{
    struct UMS_SCP_Node *pNewTemplate = NULL;
    size_t size;

    size = sizeof(*pNewTemplate) * 10u;

    pNewTemplate = (struct UMS_SCP_Node *)malloc(size);

    CU_ASSERT_NOT_EQUAL(pNewTemplate, NULL);

    if (pNewTemplate != NULL)
    {
        memset(pNewTemplate, 0, size);

        pNewTemplate[0].opType = UMS_SCP_BINARY;
        pNewTemplate[0].operation.binaryOp.cds_op = UMS_SCP_OP_AND;
        pNewTemplate[0].operation.binaryOp.lNode = &pNewTemplate[2];
        pNewTemplate[0].operation.binaryOp.rNode = &pNewTemplate[1];

        pNewTemplate[1].opType = UMS_SCP_BASIC;
        pNewTemplate[1].operation.relOp.ums_prop_id
                            = prop_table_list[BOOKING_TYPE].ums_prop_id;
        pNewTemplate[1].operation.relOp.cds_op = UMS_SCP_OP_EQ;
        pNewTemplate[1].operation.relOp.value = "2";

        pNewTemplate[2].opType = UMS_SCP_BASIC;
        pNewTemplate[2].operation.relOp.ums_prop_id
                            = prop_table_list[PROGRAM_ID].ums_prop_id;
        pNewTemplate[2].operation.relOp.cds_op = UMS_SCP_OP_EQ;
        pNewTemplate[2].operation.relOp.value = "0";

        f_filter.pNodeTemplate = pNewTemplate;
        f_filter.size = 3;
        f_filter.ignore_vals = false;
    }
}

static void DestroyTemplate(void)
{
    if (NULL != f_filter.pNodeTemplate)
    {
        free(f_filter.pNodeTemplate);
        f_filter.pNodeTemplate = NULL;
    }
    f_filter.size = 0;
    f_filter.ignore_vals = true;
}

/* Populate the prop_table_list with the UMS property ids for the properties that
*  were registered with UMS by the mock client .
*  The same UMS prop id is later used in tests while creating a Template.
*/
static void BuildUmsPropTable(void)
{
    enum prop_id prop_indx;
    uint32_t ums_prop_id;

    for (prop_indx = BOOKING_TYPE; prop_indx < INVALID_PROP_ID; prop_indx++)
    {
        ums_prop_id = TH_GetRegUmsPropIdByPropName(
                                      prop_table_list[prop_indx].property_string,
                                      "");
        if (ums_prop_id == UMS_CDS_UNDEFINED_PROP_ID)
        {
            DBG(("Failed to retreive the ums property id for %s",
                  prop_table_list[prop_indx].property_string));
        }

        prop_table_list[prop_indx].ums_prop_id = ums_prop_id;
    }
}

/** Calculates sort value of the node.
 * The value includes sort value of the property + relational operator value
 *
 * @param[in] ums_prop_id - the client property id
 * @param[in] op - relational operator
 *
 * @retval unique sort value of the basic node.
 */
static uint32_t getBasicNodeSortValue(uint32_t ums_prop_id, int op)
{
    uint32_t i;
    size_t size;
    uint32_t node_sort_value = 0u;

    size = ARRAY_SIZE(prop_table_list);


    for (i = 0u; i < size; i++)
    {
        if (prop_table_list[i].ums_prop_id == ums_prop_id)
        {
            node_sort_value = i;
            break;
        }
    }
    return node_sort_value;
}

/** Calculates sort value of the subtree.
 * The value includes sum of all child nodes.
 *
 * @param[in] pRoot - root node of the subtree.
 *
 * @retval #uint32_t sort value of the subtree node.
 */
static uint32_t getSubtreeSortValue(struct UMS_SCP_Node *pRoot)
{
    uint32_t subtree_sortval = 0u;

    UMS_SCP_TsHandle stackHandle = 0u;
    struct UMS_SCP_Node *pNode;

    stackHandle = UMS_SCP_TsCreate();

    pNode = pRoot;
    UMS_SCP_TsPush(stackHandle, pNode);

    while (!UMS_SCP_TsIsEmpty(stackHandle))
    {
        pNode = UMS_SCP_TsPeek(stackHandle);
        if ((UMS_SCP_TsIsBranchVisited(stackHandle, UMS_SCP_TS_LEFT_BRANCH) == false) &&
            (pNode->opType == UMS_SCP_BINARY) &&
            (pNode->operation.binaryOp.lNode != NULL))
        {
            UMS_SCP_TsSetBranchVisited(stackHandle, UMS_SCP_TS_LEFT_BRANCH, true);
            UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.lNode);
        }
        else if ((UMS_SCP_TsIsBranchVisited(stackHandle, UMS_SCP_TS_RIGHT_BRANCH) == false) &&
                (pNode->opType == UMS_SCP_BINARY) &&
                (pNode->operation.binaryOp.rNode != NULL))
        {
            UMS_SCP_TsSetBranchVisited(stackHandle, UMS_SCP_TS_RIGHT_BRANCH, true);
            UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.rNode);
        }
        else if ((UMS_SCP_TsIsBranchVisited(stackHandle, UMS_SCP_TS_RIGHT_BRANCH) == false) &&
                (pNode->opType == UMS_SCP_UNARY) &&
                (pNode->operation.unaryOp.expr != NULL))
        {
            UMS_SCP_TsSetBranchVisited(stackHandle, UMS_SCP_TS_RIGHT_BRANCH, true);
            UMS_SCP_TsPush(stackHandle, pNode->operation.unaryOp.expr);
        }
        else
        {
            struct UMS_SCP_Node *lNode = NULL;
            struct UMS_SCP_Node *rNode = NULL;

            pNode = UMS_SCP_TsPop(stackHandle);

            if (pNode->opType == UMS_SCP_BASIC)
            {
                /* Add sort value of the basic node */
                pNode->sort_value = getBasicNodeSortValue(
                                        pNode->operation.relOp.ums_prop_id,
                                        pNode->operation.relOp.cds_op);
                subtree_sortval += pNode->sort_value;
            }
            else if ((pNode->opType == UMS_SCP_BINARY) &&
                     (pNode->operation.binaryOp.cds_op == UMS_SCP_OP_AND))
            {
                lNode = pNode->operation.binaryOp.lNode;
                rNode = pNode->operation.binaryOp.rNode;

                if ((lNode != NULL) && (rNode != NULL))
                {
                    /* AND node equals the sum of its children
                     * with shifting a nibble. */
                    pNode->sort_value =
                                (lNode->sort_value + rNode->sort_value) * 16u;
                    subtree_sortval += pNode->sort_value;
                }
            }
            else if ((pNode->opType == UMS_SCP_BINARY) &&
                     (pNode->operation.binaryOp.cds_op == UMS_SCP_OP_OR))
            {
                lNode = pNode->operation.binaryOp.lNode;
                rNode = pNode->operation.binaryOp.rNode;

                if ((lNode != NULL) && (rNode != NULL))
                {
                    /* OR node equals the sum of its children. */
                    pNode->sort_value =
                                    (lNode->sort_value + rNode->sort_value);
                    subtree_sortval   += pNode->sort_value;
                }
            }
            else
            {

            }
        }
    }

    UMS_SCP_TsDelete(stackHandle);

    return subtree_sortval;
}

/** Compares two nodes by their sort values.
 * It calculates sort values if they were not calculated before.
 *
 * @param[in] a - 1st node to compare
 * @param[in] b - 2nd node to compare
 *
 * @retval #int32_t positive - a > b
 *                             or default value if comparison is impossible
 *                  negative - a < b
 *                         0 - a equals b
 *
 */
static int32_t compareNodesCb(struct UMS_SCP_Node *a,
                              struct UMS_SCP_Node *b)
{
    int32_t ret = 0;

    if ((a != NULL) && (b != NULL))
    {
        if (a->opType == UMS_SCP_BASIC)
        {
            /* This is the 1st time we are calculating
             sort value. Since property value
             of the node is not changed, we don't
             need to recalculate its sort value. */
            if (a->sort_value == 0u)
            {
                a->sort_value = getBasicNodeSortValue(
                                    a->operation.relOp.ums_prop_id,
                                    a->operation.relOp.cds_op);
            }
        }
        else
        {
            a->sort_value = getSubtreeSortValue(a);
        }

        if (b->opType == UMS_SCP_BASIC)
        {
            if (b->sort_value == 0u)
            {
                b->sort_value = getBasicNodeSortValue(
                                    b->operation.relOp.ums_prop_id,
                                    b->operation.relOp.cds_op);
            }
        }
        else
        {
            b->sort_value = getSubtreeSortValue(b);
        }

        ret = (int32_t)a->sort_value - (int32_t)b->sort_value;

        /* Compare values of the basic nodes
         * if they contain the same property. */
        if ((ret == 0) && (a->opType == UMS_SCP_BASIC) &&
            (b->opType == UMS_SCP_BASIC))
        {
                ret = ustrncmp(a->operation.relOp.value,
                               b->operation.relOp.value,
                               strlen(a->operation.relOp.value) + 1u);
        }

    }

    return ret;
}

static int test_cdss_scp_init(void)
{
    const char *test_config_file = RES("cds_scp_config.xml");
    const char *test_db_file = RES("cds_scp_db.xml");

    int retval = 1;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if (TH_PrepareUmsCDSConfig(test_config_file, NULL) == 0)
        {
            if (TH_PrepareUmsCDSDb(test_db_file) == 0)
            {
                if (UMS_CDS_StartService() == UMS_CDS_STATUS_OK)
                {
                    uint32_t cont_id;
                    const struct cdss_container *cont_details;

                    BuildUmsPropTable();

                    if (TH_GetContainerid("PVR", &cont_id) == true)
                    {
                        if (UMS_CDSS_CONT_getDetails(cont_id,
                                                     &cont_details)
                                                     == UMS_STATUS_OK)
                        {
                            retval = 0;
                        }
                    }
                }
                else
                {
                    (void)TH_CleanupUmsCDSDb();
                    TH_CleanupUmsCDSConfig();
                }
            }
            else
            {
                TH_CleanupUmsCDSConfig();
            }
        }
    }

    return retval;
}

static int test_cdss_scp_term(void)
{
    int retval = 0;

    if (UMS_CDS_StopService() != UMS_CDS_STATUS_OK)
    {
        retval = 1;
    }

    if (TH_CleanupUmsCDSDb() != 0)
    {
        retval = 1;
    }

    TH_CleanupUmsCDSConfig();

    return retval;
}

/* Test of successful parsing of valid search criteria */
static void test_SCP_CriteriaParseSuccess(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    struct UMS_SCP_Tree *pParseTree = NULL;
    const char *sSearchCriteria = "((upnp:programID = \"0\" or "
                                   "upnp:programID = \"1\") and "
                                   "vx:X_flags@hd = \"true\")";

    status = UMS_SCP_Parse(sSearchCriteria, &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_FreeParseTree(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

}

/* Test of successful parsing of search criteria
 * containing '!=' operator */
static void test_SCP_CriteriaParseNE(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    struct UMS_SCP_Tree *pParseTree = NULL;
    const char *sSearchCriteria = "vx:X_serviceType != \"1\"";

    status = UMS_SCP_Parse(sSearchCriteria, &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_FreeParseTree(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);
}

/* Test of successful parsing of search criteria
 * containing string operators: contains, doesNotContain, derivedfrom */
static void test_SCP_CriteriaParseStringOp(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    struct UMS_SCP_Tree *pParseTree = NULL;
    const char *sSearchCriteria = "(dc:title contains \"bbc1\") and "
                                  "(dc:title doesNotContain \"sky\") and "
                                  "(dc:description exists false) and "
                                  "(upnp:class derivedfrom \"object.item\")";

    status = UMS_SCP_Parse(sSearchCriteria, &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_FreeParseTree(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);
}

/* Test of successful parsing of search criteria
 * containing '*' */
static void test_SCP_CriteriaParseAsterisk(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    struct UMS_SCP_Tree *pParseTree = NULL;
    const char *sSearchCriteria = "*";

    status = UMS_SCP_Parse(sSearchCriteria, &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_FreeParseTree(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);
}

/* Test of successful synchronous parsing of two valid search criteria */
static void test_SCP_TwoCriteriaParseSuccess(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    struct UMS_SCP_Tree *pParseTree = NULL;
    const char *sSearchCriteriaList[] = { "((vx:X_bookingType = \"0\" or "
                                   "vx:X_bookingType = \"1\") and "
                                   "vx:X_isTemporary = \"false\") and "
                                   "(upnp:scheduledStartTime > \"14:00\") and "
                                   "(upnp:scheduledStartTime < \"16:00\") and "
                                   "(upnp:scheduledEndTime > \"14:30\")",
                                   "(upnp:programID = \"12CF5\" or "
                                   "upnp:programID = \"82C15\" or "
                                   "upnp:programID = \"55578\") and "
                                   "upnp:genre = \"1\""};

    status = UMS_SCP_Parse(sSearchCriteriaList[0], &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_FreeParseTree(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_Parse(sSearchCriteriaList[1], &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_FreeParseTree(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

}

/* Test the utility which returns the Parse Tree which is Left Inclined */
static void test_SCP_LeftInclined(void)
{

    SYSTEM_STATUS status = UMS_STATUS_OK;
    struct UMS_SCP_Tree *pParseTree = NULL;
    bool result;
    const char *sSearchCriteria = "((vx:X_bookingType = \"2\") and "
                                  "(upnp:programID = \"0\")) and "
                                  "(upnp:channelID = \"3\") and "
                                  "(dc:title = \"abc\")";

    status = UMS_SCP_Parse(sSearchCriteria, &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_RemoveAllExtraParenthesis(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_LeftIncline((const struct UMS_SCP_Tree *)pParseTree);
    CU_ASSERT_EQUAL(status, UMS_SCP_STATUS_OK);

    CreateTemplate_LeftIncline();

    status = UMS_SCP_Compare(pParseTree->pNode, f_filter.pNodeTemplate,
                             f_filter.size, f_filter.ignore_vals,
                             &result);

    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);
    CU_ASSERT_EQUAL_FATAL(result, true);

    status = UMS_SCP_FreeParseTree(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    DestroyTemplate();

}

/* Test the utility which sorts the nodes of the Parse Tree */
static void test_SCP_SortNodes(void)
{

    SYSTEM_STATUS status = UMS_STATUS_OK;
    struct UMS_SCP_Tree *pParseTree = NULL;
    bool result;
    const char *sSearchCriteria = "(vx:X_bookingType = \"2\") and "
                                  "(upnp:programID = \"0\")";

    status = UMS_SCP_Parse(sSearchCriteria, &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_RemoveAllExtraParenthesis(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_LeftIncline((const struct UMS_SCP_Tree *)pParseTree);
    CU_ASSERT_EQUAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_SortNodes((const struct UMS_SCP_Tree *)pParseTree,
                                compareNodesCb);
    CU_ASSERT_EQUAL(status, UMS_SCP_STATUS_OK);

    CreateTemplate_SortNodes();

    status = UMS_SCP_Compare(pParseTree->pNode, f_filter.pNodeTemplate,
                             f_filter.size, f_filter.ignore_vals,
                             &result);

    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);
    CU_ASSERT_EQUAL_FATAL(result, true);

    status = UMS_SCP_FreeParseTree(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    DestroyTemplate();

}


/* Test of failed parsing of invalid search criteria */
static void test_SCP_CriteriaParseFailure(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    struct UMS_SCP_Tree *pParseTree = NULL;
    const char *sSearchCriteria[] = { "((vx:X_bookingType = \"0\" or "
                                   "(upnp:scheduledStartTime < \"16:00\") and "
                                   "(upnp:scheduledEndTime > \"14:30\")",
                                   "((vx:X_bookingType op \"0\" or "
                                   "vx:X_bookingType = \"1\") and "
                                   "vx:X_isTemporary = \"false\") and "
                                   "(upnp:scheduledStartTime > \"14:00\") and "
                                   "(upnp:scheduledStartTime < \"16:00\") and "
                                   "(upnp:scheduledEndTime > \"14:30\")",
                                   "((vx:X_bookingType = \"0\" or "
                                   "vx:X_bookingType = \"1\") = "
                                   "vx:X_isTemporary = \"false\") and "
                                   "(upnp:scheduledStartTime > \"14:00\") and "
                                   "(upnp:scheduledStartTime < \"16:00\") and "
                                   "(upnp:scheduledEndTime > \"14:30\")",
                                   "vx:X_bookingType = \"0\" or",
                                   "\"0\"", /* checking UMS_SCP_QUOTED_TEXT
                                            destructor defined in scp.y */
                                   "true", /* checking UMS_SCP_TRUE
                                            destructor defined in scp.y */
                                   "false",  /* checking UMS_SCP_FALSE
                                            destructor defined in scp.y */
                                   "upnp:scheduledEndTime exists yes",
                                   "upnp:scheduledStartTime = upnp:scheduledEndTime",
                                   "upnp:scheduledEndTime = true",
                                   "upnp:scheduledEndTime exists \"true\"",
                                   };
    size_t arraySize = ARRAY_SIZE(sSearchCriteria);
    uint32_t i;

    for (i = 0u; i < arraySize; i++)
    {
        status = UMS_SCP_Parse(sSearchCriteria[i], &pParseTree);
        CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_FAILED);
        /* Tree pointer should remain NULL after failed parsing */
        CU_ASSERT_EQUAL_FATAL(pParseTree, NULL);
    }
}

/* Tests invalid arguments handling */
static void test_SCP_InvalidArgs(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    bool retval = false;
    struct UMS_SCP_Tree ptree = {NULL};

    status = UMS_SCP_Parse(NULL, NULL);
    CU_ASSERT(status == UMS_SCP_STATUS_INVALID_PARAMETER);

    status = UMS_SCP_FreeParseTree(NULL);
    CU_ASSERT(status == UMS_SCP_STATUS_INVALID_PARAMETER);

    status = UMS_SCP_Compare(NULL, f_filter.pNodeTemplate,
                             10, true, &retval);
    CU_ASSERT(status == UMS_SCP_STATUS_INVALID_PARAMETER);

    status = UMS_SCP_Compare(f_filter.pNodeTemplate, NULL,
                             10, true, &retval);
    CU_ASSERT(status == UMS_SCP_STATUS_INVALID_PARAMETER);

    status = UMS_SCP_Compare(f_filter.pNodeTemplate, f_filter.pNodeTemplate,
                             10, true, NULL);
    CU_ASSERT(status == UMS_SCP_STATUS_INVALID_PARAMETER);

    status = UMS_SCP_RemoveAllExtraParenthesis(NULL);
    CU_ASSERT(status == UMS_SCP_STATUS_INVALID_PARAMETER);

    status = UMS_SCP_LeftIncline(NULL);
    CU_ASSERT(status == UMS_SCP_STATUS_INVALID_PARAMETER);

    status = UMS_SCP_SortNodes(NULL, compareNodesCb);
    CU_ASSERT(status == UMS_SCP_STATUS_INVALID_PARAMETER);

    status = UMS_SCP_SortNodes(&ptree, NULL);
    CU_ASSERT(status == UMS_SCP_STATUS_INVALID_PARAMETER);

}

/* Keeping two open parsers with successful result */
static void test_SCP_TwoOpenParsersSuccess(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    struct UMS_SCP_Tree *pParseTreeList[] = { NULL, NULL};
    const char *sSearchCriteriaList[] = { "((vx:X_bookingType = \"0\" or "
                                   "vx:X_bookingType = \"1\") and "
                                   "vx:X_isTemporary = \"false\") and "
                                   "(upnp:scheduledStartTime > \"14:00\") and "
                                   "(upnp:scheduledStartTime < \"16:00\") and "
                                   "(upnp:scheduledEndTime > \"14:30\")",
                                   "(upnp:channelID = \"12CF5\" or "
                                   "upnp:channelID = \"82C15\" or "
                                   "upnp:channelID = \"55578\") and "
                                   "upnp:genre = \"1\""};

    status = UMS_SCP_Parse(sSearchCriteriaList[0], &pParseTreeList[0]);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_Parse(sSearchCriteriaList[1], &pParseTreeList[1]);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_FreeParseTree(pParseTreeList[0]);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_FreeParseTree(pParseTreeList[1]);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

}

/* This test causes re-allocating initial shifted tokens stack and
 * brings it to its maximal size(100). The search criteria
 * is long enough and has a structure causing the parser shifting without
 * reducing tokens from the stack.
 */
static void test_SCP_realloc(void)
{
    SYSTEM_STATUS status;
    struct UMS_SCP_Tree *pParseTree = NULL;
    const char *sSearchCriteria = "(upnp:genre = \"1\" or "
                                  "(vx:X_bookingType = \"1\" or "
                                  "(vx:X_bookingType = \"2\" or "
                                  "(vx:X_bookingType = \"3\" or "
                                  "(vx:X_bookingType = \"4\" or "
                                  "(vx:X_bookingType = \"5\" or "
                                  "(vx:X_bookingType = \"6\" or "
                                  "(vx:X_bookingType = \"7\" or "
                                  "(vx:X_bookingType = \"8\" or "
                                  "(vx:X_bookingType = \"9\" or "
                                  "(vx:X_bookingType = \"10\" or "
                                  "(vx:X_bookingType = \"11\" or "
                                  "(vx:X_bookingType = \"12\" or "
                                  "(vx:X_bookingType = \"13\" or "
                                  "(vx:X_bookingType = \"1\" or "
                                  "(vx:X_bookingType = \"2\" or "
                                  "(vx:X_bookingType = \"3\" or "
                                  "(vx:X_bookingType = \"4\" or "
                                  "(vx:X_bookingType = \"5\" or "
                                  "(vx:X_bookingType = \"6\" or "
                                  "(vx:X_bookingType = \"7\" or "
                                  "(vx:X_bookingType = \"8\" or "
                                  "(vx:X_bookingType = \"9\" or "
                                  "(vx:X_bookingType = \"10\" or "
                                  "(vx:X_bookingType = \"11\" or "
                                  "(vx:X_bookingType = \"12\" or "
                                  "(vx:X_bookingType = \"13\" or "
                                  "(vx:X_bookingType = \"1\" or "
                                  "(vx:X_bookingType = \"2\" or "
                                  "(vx:X_bookingType = \"3\" or "
                                  "(vx:X_bookingType = \"4\" or "
                                  "(vx:X_bookingType = \"5\" or "
                                  "(vx:X_bookingType = \"6\" or "
                                  "(vx:X_bookingType = \"7\" or "
                                  "(vx:X_bookingType = \"8\" or "
                                  "(vx:X_bookingType = \"9\" or "
                                  "(vx:X_bookingType = \"10\" or "
                                  "(vx:X_bookingType = \"11\" or "
                                  "(vx:X_bookingType = \"12\" or "
                                  "(vx:X_bookingType = \"13\" or "
                                  "(vx:X_bookingType = \"1\" or "
                                  "(vx:X_bookingType = \"2\" or "
                                  "(vx:X_bookingType = \"3\" or "
                                  "(vx:X_bookingType = \"4\" or "
                                  "(vx:X_bookingType = \"5\" or "
                                  "(vx:X_bookingType = \"6\" or "
                                  "(vx:X_bookingType = \"7\" or "
                                  "(vx:X_bookingType = \"8\" or "
                                  "vx:X_bookingType = \"9\" or "
                                  "vx:X_bookingType = \"10\" or "
                                  "vx:X_bookingType = \"11\" or "
                                  "vx:X_bookingType = \"12\" or "
                                  "vx:X_bookingType = \"13\" or "
                                  "vx:X_bookingType = \"1\" or "
                                  "vx:X_bookingType = \"2\" or "
                                  "vx:X_bookingType = \"3\" or "
                                  "vx:X_bookingType = \"4\" or "
                                  "vx:X_bookingType = \"5\" or "
                                  "vx:X_bookingType = \"6\" or "
                                  "vx:X_bookingType = \"7\" or "
                                  "vx:X_bookingType = \"8\" or "
                                  "vx:X_bookingType = \"9\" or "
                                  "vx:X_bookingType = \"10\" or "
                                  "vx:X_bookingType = \"11\" or "
                                  "vx:X_bookingType = \"12\" or "
                                  "vx:X_bookingType = \"13\" or "
                                  "vx:X_bookingType = \"1\" or "
                                  "vx:X_bookingType = \"2\" or "
                                  "vx:X_bookingType = \"3\" or "
                                  "vx:X_bookingType = \"4\" or "
                                  "vx:X_bookingType = \"5\" or "
                                  "vx:X_bookingType = \"6\" or "
                                  "vx:X_bookingType = \"7\" or "
                                  "vx:X_bookingType = \"8\" or "
                                  "vx:X_bookingType = \"9\" or "
                                  "vx:X_bookingType = \"10\" or "
                                  "vx:X_bookingType = \"11\" or "
                                  "vx:X_bookingType = \"12\" or "
                                  "vx:X_bookingType = \"13\" or "
                                  "vx:X_bookingType = \"1\" or "
                                  "vx:X_bookingType = \"2\" or "
                                  "vx:X_bookingType = \"3\" or "
                                  "vx:X_bookingType = \"4\" or "
                                  "vx:X_bookingType = \"5\" or "
                                  "vx:X_bookingType = \"6\" or "
                                  "vx:X_bookingType = \"7\" or "
                                  "vx:X_bookingType = \"8\" or "
                                  "vx:X_bookingType = \"9\" or "
                                  "vx:X_bookingType = \"10\" or "
                                  "vx:X_bookingType = \"11\" or "
                                  "vx:X_bookingType = \"12\" or "
                                  "vx:X_bookingType = \"13\" or "
                                  "vx:X_bookingType = \"1\" or "
                                  "vx:X_bookingType = \"2\" or "
                                  "vx:X_bookingType = \"3\" or "
                                  "vx:X_bookingType = \"4\" or "
                                  "vx:X_bookingType = \"5\" or "
                                  "vx:X_bookingType = \"6\" or "
                                  "vx:X_bookingType = \"7\" or "
                                  "vx:X_bookingType = \"8\" or "
                                  "vx:X_bookingType = \"9\" or "
                                  "vx:X_bookingType = \"10\" or "
                                  "vx:X_bookingType = \"11\" or "
                                  "vx:X_bookingType = \"12\" or "
                                  "vx:X_bookingType = \"13\" or "
                                  "vx:X_bookingType = \"10\" or "
                                  "vx:X_bookingType = \"11\" or "
                                  "vx:X_bookingType = \"12\" or "
                                  "vx:X_bookingType = \"13\" or "
                                  "vx:X_bookingType = \"14\" and "
                                  "upnp:channelID = \"82C15\"))))))))))))))))))))))))))))))))))))))))))))))))";

    status = UMS_SCP_Parse(sSearchCriteria, &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_FAILED);

}

/* Test to create a parse tree and validate it with a predefined template
 *
 */
static void test_SCP_ValidateParseTree(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    struct UMS_SCP_Tree *pParseTree = NULL;
    const char *sSearchCriteria_1 = "(vx:X_bookingType = \"2\") and "
                                    "(upnp:programID = \"0\") and "
                                    "((upnp:channelID = \"3\") or "
                                    "(upnp:channelID = \"4\") or "
                                    "(upnp:channelID = \"5\"))";


    const char *sSearchCriteria_2 = "(upnp:channelID = \"1:2:45\") and "
                                    "((upnp:scheduledEndTime > \"2010-10-29T15:44:32.345Z\") and "
                                    " (upnp:scheduledStartTime < \"2010-10-29T15:44:37.000Z\"))";

    bool result;

    CreateTemplate_1();

    status = UMS_SCP_Parse(sSearchCriteria_1, &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_RemoveAllExtraParenthesis(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_Compare(pParseTree->pNode, f_filter.pNodeTemplate,
                             f_filter.size, f_filter.ignore_vals,
                             &result);

    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);
    CU_ASSERT_EQUAL_FATAL(result, true);

    status = UMS_SCP_FreeParseTree(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    DestroyTemplate();

    CreateTemplate_2();

    status = UMS_SCP_Parse(sSearchCriteria_2, &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_RemoveAllExtraParenthesis(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_Compare(pParseTree->pNode, f_filter.pNodeTemplate,
                              f_filter.size, f_filter.ignore_vals,
                              &result);

    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);
    CU_ASSERT_EQUAL_FATAL(result, true);

    status = UMS_SCP_FreeParseTree(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    DestroyTemplate();

}

/* Test to create a parse tree and compare it with a invalid template
 *
 */
static void test_SCP_InvalidTemplate(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    struct UMS_SCP_Tree *pParseTree = NULL;
    const char *sSearchCriteria = "(vx:X_bookingType <= \"2\") and "
                                  "((upnp:programID = \"0\") and "
                                  "(upnp:channelID = \"5\"))";


    bool result;

    CreateTemplate_1();

    status = UMS_SCP_Parse(sSearchCriteria, &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_RemoveAllExtraParenthesis(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_Compare(pParseTree->pNode, f_filter.pNodeTemplate,
                             f_filter.size, f_filter.ignore_vals,
                             &result);

    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);
    CU_ASSERT_EQUAL_FATAL(result, false);

    status = UMS_SCP_FreeParseTree(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    DestroyTemplate();
}

/* Test to compare a single basic node in the parse tree and template
 *
 */
static void test_SCP_CompareBasicNode(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    struct UMS_SCP_Tree *pParseTree = NULL;
    const char *sSearchCriteria = "(vx:X_bookingType = \"2\")";
    struct UMS_SCP_Node *pNewTemplate = NULL;
    size_t size;
    bool result;

    size = sizeof(*pNewTemplate);

    pNewTemplate = (struct UMS_SCP_Node *)malloc(size);

    CU_ASSERT_NOT_EQUAL(pNewTemplate, NULL);

    if (pNewTemplate != NULL)
    {
        memset(pNewTemplate, 0, size);

        pNewTemplate[0].opType = UMS_SCP_BASIC;
        pNewTemplate[0].operation.relOp.cds_op = UMS_SCP_OP_EQ;
        pNewTemplate[0].operation.relOp.ums_prop_id
                            = prop_table_list[BOOKING_TYPE].ums_prop_id;
        pNewTemplate[0].operation.relOp.value = "2";
    }

    status = UMS_SCP_Parse(sSearchCriteria, &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_RemoveAllExtraParenthesis(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_Compare(pParseTree->pNode, pNewTemplate,
                             1, true,
                             &result);

    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);
    CU_ASSERT_EQUAL_FATAL(result, true);

    status = UMS_SCP_FreeParseTree(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    free(pNewTemplate);
}

/* Test to compare a single basic with different operator in search criteria and
 *  template
 */
static void test_SCP_CompareBasicNodeInvalidOp(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    struct UMS_SCP_Tree *pParseTree = NULL;
    const char *sSearchCriteria = "(upnp:scheduledStartTime >= \"14:00\")";
    struct UMS_SCP_Node *pNewTemplate = NULL;
    size_t size;
    bool result;

    size = sizeof(*pNewTemplate);

    pNewTemplate = (struct UMS_SCP_Node *)malloc(size);

    CU_ASSERT_NOT_EQUAL(pNewTemplate, NULL);

    if (pNewTemplate != NULL)
    {
        memset(pNewTemplate, 0, size);

        pNewTemplate[0].opType = UMS_SCP_BASIC;
        pNewTemplate[0].operation.relOp.cds_op = UMS_SCP_OP_EQ;
        pNewTemplate[0].operation.relOp.ums_prop_id
                            = prop_table_list[SCHED_START_TIME].ums_prop_id;
        pNewTemplate[0].operation.relOp.value = "14:00";
    }

    status = UMS_SCP_Parse(sSearchCriteria, &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_RemoveAllExtraParenthesis(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    status = UMS_SCP_Compare(pParseTree->pNode, pNewTemplate,
                             1, true,
                             &result);

    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);
    CU_ASSERT_EQUAL_FATAL(result, false);

    status = UMS_SCP_FreeParseTree(pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_OK);

    free(pNewTemplate);
}

/* Test of parsing search criteria with a non searchable property */
static void test_SCP_CriteriaNonSearchableProp(void)
{
    SYSTEM_STATUS status;
    struct UMS_SCP_Tree *pParseTree = NULL;
    const char *sSearchCriteria = "upnp:seriesID = \"0\"";

    status = UMS_SCP_Parse(sSearchCriteria, &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_FAILED);

}

/* Test of parsing search criteria with a property not part of the container */
static void test_SCP_CriteriaNonExistingProp(void)
{
    SYSTEM_STATUS status;
    struct UMS_SCP_Tree *pParseTree = NULL;
    const char *sSearchCriteria = "dc:creator = \"SKY\"";

    status = UMS_SCP_Parse(sSearchCriteria, &pParseTree);
    CU_ASSERT_EQUAL_FATAL(status, UMS_SCP_STATUS_FAILED);

}

struct CU_TestInfo cdss_scp_tests[] =
{
    /* Generic SCP tests */
    { "Successful search criteria syntax validation",
    test_SCP_CriteriaParseSuccess },
    { "Successful search criteria syntax validation: '!=' operator",
    test_SCP_CriteriaParseNE },
    { "Successful search criteria syntax validation: string operators",
    test_SCP_CriteriaParseStringOp },
    { "Successful search criteria syntax validation: '*'",
    test_SCP_CriteriaParseAsterisk },
    { "Successful synchronous syntax validation of two search criteria",
    test_SCP_TwoCriteriaParseSuccess },
    { "Successful Left Incline Parse Tree",
    test_SCP_LeftInclined},
    { "Successful Sort Parse Tree",
    test_SCP_SortNodes},
    { "Test Validate the Search Parse Tree",
    test_SCP_ValidateParseTree},
    { "Test Invalid Search Parse Tree",
    test_SCP_InvalidTemplate},
    { "Test Compare Basic Node Parse Tree",
    test_SCP_CompareBasicNode},
    { "Test Compare Basic Node Invalid Operator in Template",
    test_SCP_CompareBasicNodeInvalidOp},
    { "Failed syntax validation of incorrect search criteria",
    test_SCP_CriteriaParseFailure },
    { "Handling invalid arguments in SCP API",
    test_SCP_InvalidArgs },
    { "Test parse search criteria having a non searchable property ",
    test_SCP_CriteriaNonSearchableProp },
    { "Test parse search criteria having property not part of the container",
    test_SCP_CriteriaNonExistingProp },
    { "Keeping two open parsers with successful syntax validation",
    test_SCP_TwoOpenParsersSuccess },
    { "Navigating through balanced parse tree iteratively",
    test_SCP_TreeIterativeNav_1 },
    { "Navigating through unbalanced parse tree iteratively",
    test_SCP_TreeIterativeNav_2 },
    { "Checking parse tree with invalid arguments",
    test_SCP_TreeFailures },
    { "Test reallocation of the token buffer", test_SCP_realloc},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo cdss_scp =
{
    "Test CDS search criteria parser",
    test_cdss_scp_init,
    test_cdss_scp_term,
    cdss_scp_tests
};

