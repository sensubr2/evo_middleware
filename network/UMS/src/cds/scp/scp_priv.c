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

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemutil_xml_private.h"

#include "scp_priv.h"

#if defined(SCP_TEST)
#include "scp_util.h"
#endif

#if !defined(SCP_TEST)
#include "ums_mem.h"
#include "systemutil_xml.h"
#include "ums_prop_conv.h"
#include "ums_scp_tree_stack.h"
#include "ustring.h"
#include "ums_common.h"
#include "ums_scp_tree.h"
#include "cds_scp.h"
#include "scp.tab.h"
#include "scp_tab_lex.h"

static UMS_CDSS_SCP_PropConvCB f_cds_scp_prop_conv_cb = NULL;

/**********************/
/* Local functions */
/**********************/

/** Gets the property conversion call back registered by CDS during Init
 *
 *
 * @return - UMS_CDSS_SCP_PropConvCB - Callback function
 */
static UMS_CDSS_SCP_PropConvCB UMS_CDSS_SCP_GetPropConv_CB(void)
{
    return f_cds_scp_prop_conv_cb;
}

/** Converts operator from parser's token to
 * UMS equivalent
 *
 * @param[in] op - token passed by parser
 *
 * @retval int
 */
static int parserOpToUMSScOp(int op)
{
    int umsScOp;

    UMS_DECLARE_FN();

    switch (op)
    {
        case UMS_SCP_GTE:
            umsScOp = UMS_SCP_OP_GTE;
            break;
        case UMS_SCP_GT:
            umsScOp = UMS_SCP_OP_GT;
            break;
        case UMS_SCP_LTE:
            umsScOp = UMS_SCP_OP_LTE;
            break;
        case UMS_SCP_LT:
            umsScOp = UMS_SCP_OP_LT;
            break;
        case UMS_SCP_NE:
            umsScOp = UMS_SCP_OP_NEQ;
            break;
        case UMS_SCP_EQ:
            umsScOp = UMS_SCP_OP_EQ;
            break;
        case UMS_SCP_EXISTS:
            umsScOp = UMS_SCP_OP_EXISTS;
            break;
        case UMS_SCP_DERIVEDFROM:
            umsScOp = UMS_SCP_OP_DERIVED_FROM;
            break;
        case UMS_SCP_DOESNOTCONTAIN:
            umsScOp = UMS_SCP_OP_NCONTAINS;
            break;
        case UMS_SCP_CONTAINS:
            umsScOp = UMS_SCP_OP_CONTAINS;
            break;
        case UMS_SCP_OR:
            umsScOp = UMS_SCP_OP_OR;
            break;
        case UMS_SCP_AND:
            umsScOp = UMS_SCP_OP_AND;
            break;
        default:
            UMS_LOG_ERROR(("Invalid Parser Option passed !!!"));
            umsScOp = UMS_SCP_OP_UNDEF;
            break;
    }

    return umsScOp;
}

/** Converts property from string to UMS property id equivalent.
 *
 *
 * @param[in] property - UPNP property passed by parser
 * @param[in] cds_op - CDS operator
 *
 * @retval UMS property id
 */
static uint32_t parserPropToUmsProp(const UMS_String property,
                                    int cds_op)
{
    uint32_t ums_prop_id = UMS_PROP_UNDEFINED_ID;
    UMS_CDSS_SCP_PropConvCB prop_conv_cb;

    prop_conv_cb = UMS_CDSS_SCP_GetPropConv_CB();

    if (NULL != prop_conv_cb)
    {
        ums_prop_id = (*prop_conv_cb)(property);
    }
    return ums_prop_id;
}

/**********************/
/* Exported functions */
/**********************/

struct UMS_SCP_Node *UMS_SCP_addBasicTerm(const char *property,
                                          int op,
                                          const char *value)
{
    struct UMS_SCP_Node *pNewNode = NULL;
    struct UMS_SCP_BasicTerm *pNewBasicTerm;
    char *pDupValue;
    size_t val_length;
    size_t val_index = 0U;
    bool retval = false;

    UMS_DECLARE_FN();

    UMS_LOG_INFO(("UPNP property[%s] operation[%d] value[%s]\n",
                  property, op, value));

    pNewNode = UMS_SV_alloc(sizeof(*pNewNode));

    if (pNewNode != NULL)
    {
        UMS_LOG_INFO(("pNewNode[0x%x]", pNewNode));

        pNewNode->opType = UMS_SCP_BASIC;
        pNewNode->matched = false;
        pNewNode->sort_value = 0u;
        pNewBasicTerm = &(pNewNode->operation.relOp);
        pNewBasicTerm->cds_op = parserOpToUMSScOp(op);
        pNewBasicTerm->ums_prop_id =
                      parserPropToUmsProp((const UMS_String)property,
                                         pNewBasicTerm->cds_op);

        if (pNewBasicTerm->ums_prop_id != UMS_PROP_UNDEFINED_ID)
        {

            /* copy the value without quotes */
            val_length = strlen(value);
            if (value[0] == '"') /* This condition is required
                                as true and false don't have quotes*/
            {
                val_length -= 2U;
                val_index = 1U;
            }

            pDupValue = UMS_SV_alloc(val_length + 1U);
            if (pDupValue != NULL)
            {
                strncpy(pDupValue, &value[val_index], val_length);
                pDupValue[val_length] = '\0';

                pNewBasicTerm->value = pDupValue;

                UMS_LOG_INFO(("cds_op[%d] value[%s]\n",
                             pNewBasicTerm->cds_op,
                             pNewBasicTerm->value));
                retval = true;
            }
        }
        else
        {
            UMS_LOG_ERROR(("failed to convert prop %s to client prop",
                           property));
        }

        if (retval == false)
        {
            (void)UMS_SV_free(pNewNode);
            pNewNode = NULL;
        }
    }

    return pNewNode;
}

struct UMS_SCP_Node *UMS_SCP_addBinaryOp(struct UMS_SCP_Node *lhs, int op,
                                       struct UMS_SCP_Node *rhs)
{
    struct UMS_SCP_Node *pNewNode = NULL;

    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Left child node[0x%x] operation[%d] Right child node[0x%x]",
                  lhs, op, rhs));

    pNewNode = UMS_SV_alloc(sizeof(*pNewNode));

    if (pNewNode != NULL)
    {
        UMS_LOG_INFO(("pNewNode[0x%x]", pNewNode));

        pNewNode->opType = UMS_SCP_BINARY;
        pNewNode->matched = false;
        pNewNode->operation.binaryOp.lNode = lhs;
        pNewNode->operation.binaryOp.rNode = rhs;
        pNewNode->operation.binaryOp.cds_op = parserOpToUMSScOp(op);
    }
    return pNewNode;
}

struct UMS_SCP_Node *UMS_SCP_addUnaryOp(struct UMS_SCP_Node *expr, int op)
{
    struct UMS_SCP_Node *pNewNode = NULL;

    UMS_DECLARE_FN();

    UMS_LOG_INFO(("child node[0x%x] operation[%d]", expr, op));

    pNewNode = UMS_SV_alloc(sizeof(*pNewNode));

    if (pNewNode != NULL)
    {
        UMS_LOG_INFO(("pNewNode[0x%x]", pNewNode));

        pNewNode->opType = UMS_SCP_UNARY;
        pNewNode->matched = false;
        pNewNode->operation.unaryOp.cds_op = UMS_SCP_RPAREN;
        pNewNode->operation.unaryOp.expr = expr;
    }

    return pNewNode;
}

void UMS_SCP_nodeFree(struct UMS_SCP_Node *node)
{
    UMS_DECLARE_FN();

    if (node != NULL)
    {
        if ((node->opType == UMS_SCP_BASIC) &&
           (node->operation.relOp.value != NULL))
        {
            UMS_LOG_INFO(("Deleting string value first"));
            (void)UMS_SV_free(node->operation.relOp.value);
        }

        UMS_LOG_INFO(("Deleting the node"));
        (void)UMS_SV_free(node);
    }
}

void UMS_CDSS_SCP_SetPropConv_CB(UMS_CDSS_SCP_PropConvCB callback)
{
    f_cds_scp_prop_conv_cb = callback;
}

#else /* defined SCP_TEST */

struct UMS_SCP_Node *UMS_SCP_addBasicTerm(int object_type,
                                           const char *property,
                                           int op,
                                           const char *value)
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("%d %s %d %s\n", object_type, property, op, value));

    return 0;
}

struct UMS_SCP_Node *UMS_SCP_addBinaryOp(struct UMS_SCP_Node *lhs, int op,
                                       struct UMS_SCP_Node *rhs)
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("0x%x %d 0x%x", lhs, op, rhs));

    return 0;
}

struct UMS_SCP_Node *UMS_SCP_addUnaryOp(struct UMS_SCP_Node *expr, int op)
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("0x%x %d", expr, op));

    return 0;
}

void UMS_SCP_nodeFree(struct UMS_SCP_Node *node)
{
    UMS_DECLARE_FN();
}

#endif
