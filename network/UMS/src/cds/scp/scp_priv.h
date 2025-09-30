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

#ifndef SCP_PRIV_H
#define SCP_PRIV_H


/** @defgroup UMS_SCP_PRIV Internal parser
 * @ingroup UMS_SCP
 *
 * This interface defines the internal representation of the parse
 * tree, provides functions to be called by bison, and functions that
 * can be called by the UMS client to match nodes.
 *
 * We do our best to hide UMS structure from bison, and bison
 * structure from UMS.
 *
 * The interface may need tweaking so bison parameters can be passed
 * correctly. In particular this may need to cope with how bison
 * represents abstract expressions.
 *
 * @{
 */


#include <stdbool.h>
#include <stdint.h>

#include "ums_scp_tree.h"
#include "cds_scp.h"


/** Allocates a node for a basic term.
 *
 * Called by bison on matching rel_expr
 *
 * For examples 'dc:title = "Friends"'.
 *
 * @param[in] pg_id - Property group id of the property
 *
 * @param[in] property - the UPnP property as a character array.
 *
 * @param[in] op - the operator (flex identifier)
 *
 * @param[in] value - the value as a character array.
 *
 * @return the allocated node
 */
struct UMS_SCP_Node *UMS_SCP_addBasicTerm(const char *property, int op,
                                          const char *value);

/** Allocates a node for a binary expression.
 *
 * Called by bison on matching expr in the 'expr AND expr' or 'expr OR
 * expr' case.
 *
 * For example this node would represent the expression 'dc:title =
 * "Friends" and upnp:channelNr = "101"', pointing to LHS basic term
 * for 'dc:title = "Friends" and a RHS basic term for 'upnp:channelNr
 * = "101"'.
 *
 * @param[in] lhs - pointer to LHS expression.
 *
 * @param[in] op - the operator (flex identifier)
 *
 * @param[in] rhs - pointer to RHS expression.
 *
 * @return the allocated node
 */
struct UMS_SCP_Node *UMS_SCP_addBinaryOp(struct UMS_SCP_Node *lhs, int op,
                                         struct UMS_SCP_Node *rhs);

/** Allocates a node for a unary expression.
 *
 * Called by bison on matching expr in the 'LPAREN expr RPAREN'.
 *
 * For example a single one of these nodes would represent any
 * parenthesised expression like '(dc:title = "Friends")', in this
 * case pointing to a basic term for 'dc:title = "Friends"'.
 *
 * @param[in] expr - pointer to LHS expression.
 *
 * @param[in] op - the operator (flex identifier)
 *
 * @return the allocated node
 */
struct UMS_SCP_Node *UMS_SCP_addUnaryOp(struct UMS_SCP_Node *expr, int op);

/** Free a node we removed from a parse tree
 *
 * @param[in] node - node to free
 */
void UMS_SCP_nodeFree(struct UMS_SCP_Node *node);

/** Set the property conversion callback to be used by SCP
 *  This callback will be set by CDS and is used to convert PG property to the
 *  client equivalent.
 *  It also checks whether the property is searchable or not and conversion
 *  will be done only if it is searchable.
 *
 * @retval UMS_CDSS_SCP_PropConvCB - The callback function which was registered
 */

void UMS_CDSS_SCP_SetPropConv_CB(UMS_CDSS_SCP_PropConvCB callback);


/** @} */

#endif /* SCP_PRIV_H */
