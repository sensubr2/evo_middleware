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
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#include "ums_scp_tree.h"
#include "ums_scp_tree_stack.h"
#include "scp_priv.h"
#include "CUnit.h"
#include "ums_test.h"
#include "test_scp_tree_nav.h"
#include "scp.tab.h"
#include "scp_tab_lex.h"

#define SUITE_CDSS_SCP_NUMBER_OF_NODES 10

static void test_SCP_TreeIterativePostorderNav(struct UMS_SCP_Node *pRoot,
                                               int *pPushCounter,
                                               int *pPopCounter)
{
    UMS_SCP_TsHandle stackHandle = 0u;
    struct UMS_SCP_Node *pNode;

    stackHandle = UMS_SCP_TsCreate();

    pNode = pRoot;
    UMS_SCP_TsPush(stackHandle, pNode);
    (*pPushCounter)++;

    while (!UMS_SCP_TsIsEmpty(stackHandle))
    {
        pNode = UMS_SCP_TsPeek(stackHandle);
        if ((UMS_SCP_TsIsBranchVisited(stackHandle, UMS_SCP_TS_LEFT_BRANCH) == false) &&
            (pNode->opType == UMS_SCP_BINARY) &&
            (pNode->operation.binaryOp.lNode != NULL))
        {
            UMS_SCP_TsSetBranchVisited(stackHandle, UMS_SCP_TS_LEFT_BRANCH, true);
            UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.lNode);
            (*pPushCounter)++;
        }
        else if ((UMS_SCP_TsIsBranchVisited(stackHandle, UMS_SCP_TS_RIGHT_BRANCH) == false) &&
                (pNode->opType == UMS_SCP_BINARY) &&
                (pNode->operation.binaryOp.rNode != NULL))
        {
            UMS_SCP_TsSetBranchVisited(stackHandle, UMS_SCP_TS_RIGHT_BRANCH, true);
            UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.rNode);
            (*pPushCounter)++;
        }
        else if ((UMS_SCP_TsIsBranchVisited(stackHandle, UMS_SCP_TS_RIGHT_BRANCH) == false) &&
                (pNode->opType == UMS_SCP_UNARY) &&
                (pNode->operation.unaryOp.expr != NULL))
        {
            UMS_SCP_TsSetBranchVisited(stackHandle, UMS_SCP_TS_RIGHT_BRANCH, true);
            UMS_SCP_TsPush(stackHandle, pNode->operation.unaryOp.expr);
            (*pPushCounter)++;
        }
        else
        {
            (void)UMS_SCP_TsPop(stackHandle);
            (*pPopCounter)++;
        }
    }

    (void)UMS_SCP_TsDelete(stackHandle);

}

static void test_SCP_TreeIterativePreorderNav(struct UMS_SCP_Node *pRoot,
                                               int *pPushCounter,
                                               int *pPopCounter)
{
    UMS_SCP_TsHandle stackHandle = 0u;
    struct UMS_SCP_Node *pNode;

    stackHandle = UMS_SCP_TsCreate();

    pNode = pRoot;
    UMS_SCP_TsPush(stackHandle, pNode);
    (*pPushCounter)++;

    while (!UMS_SCP_TsIsEmpty(stackHandle))
    {
        pNode = UMS_SCP_TsPop(stackHandle);
        (*pPopCounter)++;

        if (pNode == NULL)
        {
            ;
        }
        else if (pNode->opType == UMS_SCP_BINARY)
        {
            if (pNode->operation.binaryOp.lNode != NULL)
            {
                UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.lNode);
                (*pPushCounter)++;
            }

            if (pNode->operation.binaryOp.rNode != NULL)
            {
                UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.rNode);
                (*pPushCounter)++;
            }
        }
        else if ((pNode->opType == UMS_SCP_UNARY) &&
                (pNode->operation.unaryOp.expr != NULL))
        {
            UMS_SCP_TsPush(stackHandle, pNode->operation.unaryOp.expr);
            (*pPushCounter)++;
        }
        else
        {
            ;
        }
    }

    (void)UMS_SCP_TsDelete(stackHandle);

}
/* Iterative navigation through balanced tree
 * using both postorder and preorder algorithms */
void test_SCP_TreeIterativeNav_1(void)
{
    struct UMS_SCP_Node nodeList[SUITE_CDSS_SCP_NUMBER_OF_NODES];
    struct UMS_SCP_Tree tree;
    struct UMS_SCP_Node *pNode;
    int pushCounter = 0;
    int popCounter = 0;
    uint32_t ums_prop_id[] = {1u, 2u, 3u, 4u};

    pNode = &nodeList[0];
    pNode->opType = UMS_SCP_UNARY;
    pNode->operation.unaryOp.cds_op = UMS_SCP_RPAREN;
    pNode->operation.unaryOp.expr = &nodeList[1];

    tree.pNode = pNode;

    pNode = &nodeList[1];
    pNode->opType = UMS_SCP_BINARY;
    pNode->operation.binaryOp.cds_op = UMS_SCP_AND;
    pNode->operation.binaryOp.lNode = &nodeList[2];
    pNode->operation.binaryOp.rNode = &nodeList[3];

    pNode = &nodeList[2];
    pNode->opType = UMS_SCP_UNARY;
    pNode->operation.unaryOp.cds_op = UMS_SCP_RPAREN;
    pNode->operation.unaryOp.expr = &nodeList[4];

    pNode = &nodeList[3];
    pNode->opType = UMS_SCP_UNARY;
    pNode->operation.unaryOp.cds_op = UMS_SCP_RPAREN;
    pNode->operation.unaryOp.expr = &nodeList[5];

    pNode = &nodeList[4];
    pNode->opType = UMS_SCP_BINARY;
    pNode->operation.binaryOp.cds_op = UMS_SCP_AND;
    pNode->operation.binaryOp.lNode = &nodeList[6];
    pNode->operation.binaryOp.rNode = &nodeList[7];

    pNode = &nodeList[5];
    pNode->opType = UMS_SCP_BINARY;
    pNode->operation.binaryOp.cds_op = UMS_SCP_OR;
    pNode->operation.binaryOp.lNode = &nodeList[8];
    pNode->operation.binaryOp.rNode = &nodeList[9];

    pNode = &nodeList[6];
    pNode->opType = UMS_SCP_BASIC;
    pNode->operation.relOp.cds_op = UMS_SCP_OP_EQ;
    pNode->operation.relOp.ums_prop_id = ums_prop_id[0];
    pNode->operation.relOp.value = "a";

    pNode = &nodeList[7];
    pNode->opType = UMS_SCP_BASIC;
    pNode->operation.relOp.cds_op = UMS_SCP_OP_EQ;
    pNode->operation.relOp.ums_prop_id = ums_prop_id[1];
    pNode->operation.relOp.value = "b";

    pNode = &nodeList[8];
    pNode->opType = UMS_SCP_BASIC;
    pNode->operation.relOp.cds_op = UMS_SCP_OP_EQ;
    pNode->operation.relOp.ums_prop_id = ums_prop_id[2];
    pNode->operation.relOp.value = "c";

    pNode = &nodeList[9];
    pNode->opType = UMS_SCP_BASIC;
    pNode->operation.relOp.cds_op = UMS_SCP_OP_EQ;
    pNode->operation.relOp.ums_prop_id = ums_prop_id[3];
    pNode->operation.relOp.value = "d";

    test_SCP_TreeIterativePostorderNav(tree.pNode, &pushCounter, &popCounter);

    CU_ASSERT((pushCounter == popCounter) &&
              (pushCounter == SUITE_CDSS_SCP_NUMBER_OF_NODES));

    pushCounter = 0;
    popCounter = 0;

    test_SCP_TreeIterativePreorderNav(tree.pNode, &pushCounter, &popCounter);

    CU_ASSERT((pushCounter == popCounter) &&
              (pushCounter == SUITE_CDSS_SCP_NUMBER_OF_NODES));
}

/* Iterative navigation through unbalanced tree
 * using both postorder and preorder algorithms */
void test_SCP_TreeIterativeNav_2(void)
{
    struct UMS_SCP_Node nodeList[SUITE_CDSS_SCP_NUMBER_OF_NODES];
    struct UMS_SCP_Tree tree;
    struct UMS_SCP_Node *pNode;
    int pushCounter = 0;
    int popCounter = 0;
    uint32_t ums_prop_id[] = {1u, 3u, 4u};

    pNode = &nodeList[0];
    pNode->opType = UMS_SCP_UNARY;
    pNode->operation.unaryOp.cds_op = UMS_SCP_RPAREN;
    pNode->operation.unaryOp.expr = &nodeList[1];

    tree.pNode = pNode;

    pNode = &nodeList[1];
    pNode->opType = UMS_SCP_BINARY;
    pNode->operation.binaryOp.cds_op = UMS_SCP_AND;
    pNode->operation.binaryOp.lNode = &nodeList[2];
    pNode->operation.binaryOp.rNode = NULL;

    pNode = &nodeList[2];
    pNode->opType = UMS_SCP_BINARY;
    pNode->operation.binaryOp.cds_op = UMS_SCP_OR;
    pNode->operation.binaryOp.lNode = &nodeList[3];
    pNode->operation.binaryOp.rNode = NULL;

    pNode = &nodeList[3];
    pNode->opType = UMS_SCP_UNARY;
    pNode->operation.unaryOp.cds_op = UMS_SCP_RPAREN;
    pNode->operation.unaryOp.expr = &nodeList[4];

    pNode = &nodeList[4];
    pNode->opType = UMS_SCP_BINARY;
    pNode->operation.binaryOp.cds_op = UMS_SCP_AND;
    pNode->operation.binaryOp.lNode = &nodeList[5];
    pNode->operation.binaryOp.rNode = &nodeList[6];

    pNode = &nodeList[5];
    pNode->opType = UMS_SCP_BASIC;
    pNode->operation.relOp.cds_op = UMS_SCP_OP_EQ;
    pNode->operation.relOp.ums_prop_id = ums_prop_id[0];
    pNode->operation.relOp.value = "a";

    pNode = &nodeList[6];
    pNode->opType = UMS_SCP_BINARY;
    pNode->operation.binaryOp.cds_op = UMS_SCP_OR;
    pNode->operation.binaryOp.lNode = &nodeList[7];
    pNode->operation.binaryOp.rNode = &nodeList[8];

    pNode = &nodeList[7];
    pNode->opType = UMS_SCP_BINARY;
    pNode->operation.binaryOp.cds_op = UMS_SCP_OR;
    pNode->operation.binaryOp.lNode = NULL;
    pNode->operation.binaryOp.rNode = &nodeList[9];

    pNode = &nodeList[8];
    pNode->opType = UMS_SCP_BASIC;
    pNode->operation.relOp.cds_op = UMS_SCP_OP_EQ;
    pNode->operation.relOp.ums_prop_id = ums_prop_id[1];
    pNode->operation.relOp.value = "c";

    pNode = &nodeList[9];
    pNode->opType = UMS_SCP_BASIC;
    pNode->operation.relOp.cds_op = UMS_SCP_OP_EQ;
    pNode->operation.relOp.ums_prop_id = ums_prop_id[2];
    pNode->operation.relOp.value = "d";

    test_SCP_TreeIterativePostorderNav(tree.pNode, &pushCounter, &popCounter);

    CU_ASSERT((pushCounter == popCounter) &&
              (pushCounter == SUITE_CDSS_SCP_NUMBER_OF_NODES));

    pushCounter = 0;
    popCounter = 0;

    test_SCP_TreeIterativePreorderNav(tree.pNode, &pushCounter, &popCounter);

    CU_ASSERT((pushCounter == popCounter) &&
              (pushCounter == SUITE_CDSS_SCP_NUMBER_OF_NODES));
}

/* Checks invalid arguments behaviour */
void test_SCP_TreeFailures(void)
{
    UMS_SCP_TsPush(0u, NULL);
    CU_ASSERT(UMS_SCP_TsIsBranchVisited(0u, UMS_SCP_TS_LEFT_BRANCH) == false);
    CU_ASSERT(UMS_SCP_TsIsEmpty(0u) == false);
    CU_ASSERT(UMS_SCP_TsPeek(0u) == NULL);
    CU_ASSERT(UMS_SCP_TsPop(0u) == NULL);
    UMS_SCP_TsPush(0u, NULL);
    UMS_SCP_TsSetBranchVisited(0u, UMS_SCP_TS_LEFT_BRANCH, false);
    (void)UMS_SCP_TsPop(0u);
}
