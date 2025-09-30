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

#ifndef CDS_SCP_H
#define CDS_SCP_H

#if !defined(SCP_TEST)
#include "system_common.h"
#else
typedef int SYSTEM_STATUS;
typedef int UMS_OBJTYPE_E;
#endif

#include "ums_scp_tree.h"
#include "ums_common.h"

/** @defgroup UMS_SCP Search criteria parser core
 * @ingroup UMS_CDS
 * This is the interface used by UMS to parse search criteria. It
 * hides all implementation detail as to how the criteria are parsed.
 *
 * The parse returns an abstract tree which can be passed to UMS client
 * specific functions to match the parse tree to specific criteria.
 *
 * Internally this makes use of flex and bison. The Bison callbacks
 * will call the \ref UMS_SCP_PRIV interface to generate the UMS parse
 * tree.
 */
 /** @section QueryTypes Supported query types
 * Parser is designed to parse generic search criteria.
 * It is responsible for ensuring we can parse any valid
 * syntax. If the syntax is valid, then a parse tree is returned.
 *
 *
 * @subsection UMS_SCP_PARENS Parenthesis removal rules
 * Parenthesis are redundant when the following conditions are true:
 * - current node is parenthesis (opType == UMS_SCP_UNARY)
 *   with the child binary AND operator (opType == UMS_SCP_BINARY && cds_op == AND)
 * - current node is parenthesis (opType == UMS_SCP_UNARY)
 *   with the child basic operation (opType == UMS_SCP_BASIC)
 * - current node is binary OR operator (opType == UMS_SCP_BINARY && cds_op == OR)
 *   having a child (one or both) parenthesis (opType == UMS_SCP_UNARY)
 *
 *  The UMS_SCP_RemoveAllExtraParenthesis() can be used to apply these rules on
 *  a parse tree.
 *
 * @subsection ParenExamples Examples
 * The following trees @verbatim

  1a.  a1               2a.    a1          3a.    o
      / \                     /  \               / \
     b1  p                   b1  p              p1  p2
         |                       |              |   |
         a2                      b2             b1  b2
        / \
       b2  b3 @endverbatim

  will have the following structure appropriately @verbatim

  1b.  a1               2b.    a1          3b.    o
      / \                     /  \               / \
     b1  a2                   b1 b2             b1  b2
        / \
       b2 b3 @endverbatim
 *
 * Where:
 * a1,a2 - and (high precedence)
 * o - or  (low precedence)
 * b - basic expression
 * b1,b2,b3 - basic expressions with different types of properties
 * p,p1,p2 - parenthesis
 *
 *
 *
 */
/** @addtogroup UMS_SCP
 * @{
 */
/** Forward declare the parse tree structure */
struct UMS_SCP_Node;

/** Property conversion callback registed by UMS-CDS with SCP
 *  Used to convert CDS property string to corresponding UMS property id.
 *
 *  @param[in] : property - CDS property string
 *  @return : void * - client prop_id corresponding to the property
 *                of the property group.
 */
typedef uint32_t (*UMS_CDSS_SCP_PropConvCB)(const UMS_String property);


/** Initialise CDSS SCP
 *
 *  @param[in] : UMS_CDSS_SCP_PropConvCB : Property conversion callback function
 *               This callback will be used to convert the PG-id and property string
 *               to its corresponding client property id.
 */
SYSTEM_STATUS UMS_CDSS_SCP_Init(UMS_CDSS_SCP_PropConvCB callback);

/** @} */
#endif /* CDS_S_SCP_H */

