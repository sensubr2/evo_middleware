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

#ifndef UMS_SCP_TREE_H_
#define UMS_SCP_TREE_H_


#include <stdbool.h>
#include "system_common.h"

/** @defgroup UMS_SCP_TREE Parse Tree Structure
 * @ingroup UMS_SCP
 *
 * This interface defines the internal representation of the parse
 * tree and provides a function that can be used to compare parse trees
 * with a template parse tree.
 */

#ifdef __cplusplus
extern "C" {
#endif

/** @addtogroup UMS_SCP_TREE
 * @{
 */

/* Forward declaration of node */
struct UMS_SCP_Node;

#define UMS_SCP_OP_UNDEF 0
#define UMS_SCP_OP_EQ    1 /**< Objects with matching values */
#define UMS_SCP_OP_NEQ   2 /**< Objects with value mismatch */
#define UMS_SCP_OP_LT    3 /**< Objects with property less than specified */
#define UMS_SCP_OP_GT    4 /**< Objects with property greater than specified */
#define UMS_SCP_OP_LTE   5 /**< Objects with property less than (or equal to)
                            * specified */

#define UMS_SCP_OP_GTE   6 /**< Objects with property greater than (or equal
                             * to) specified */
#define UMS_SCP_OP_CONTAINS 7 /**< Objects with string property containing a
                                * particular substring */
#define UMS_SCP_OP_NCONTAINS 8 /**< Objects with string property that does
                                 * not contain a particular substring */
#define UMS_SCP_OP_EXISTS 9 /**< Objects which have this property. */
#define UMS_SCP_OP_DERIVED_FROM 10 /**< Object is of class derived from named
                                     * class.*/
#define UMS_SCP_OP_OR 11 /**< Objects which satisfy either condition in an
                            * expression contained in Binary Node  */
#define UMS_SCP_OP_AND 12 /**< Objects which satisfy both conditions in an
                            * expression contained in Binary Node */

/** Represents a simple search term.
 *
 * For example 'dc:title contains "Friends"'
 */
struct UMS_SCP_BasicTerm
{
    /** UMS property identifier associated with property. */
    uint32_t ums_prop_id;

    /** Integer identifier associated with operation.
     *
     * One of = != < > <= >= contains doesNotContain exists derivedFrom
     */
    int cds_op;

    /** Value as character array */
    char *value;
};

/** Represents a unary operation on an expression.
 *
 * The only operation that is valid (though it is not actually an
 * operation) is parenthesis.
 */
struct UMS_SCP_UnaryOp
{
    /** Expression */
    struct UMS_SCP_Node *expr;
    /** Integer identifier associated with operation.
     *
     * Only valid op is parenthesis
     */
    int cds_op;
};

/** Represents a binary combination of expressions.
 *
 * Only 'and' and 'or' can be used to combine expressions.
 */
struct UMS_SCP_BinaryOp
{
    /** Left expression */
    struct UMS_SCP_Node *lNode;
    /** Right expression */
    struct UMS_SCP_Node *rNode;
    /** Integer identifier associated with operation.
     *
     * Either 'and' or 'or'
     */
    int cds_op;
};

/** Union to hold an arbitrary expression */
union UMS_SCP_ParseExpr
{
    struct UMS_SCP_UnaryOp unaryOp;
    struct UMS_SCP_BinaryOp binaryOp;
    struct UMS_SCP_BasicTerm relOp;
};

/** What type of expression? */
enum UMS_SCP_ExprType
{
    UMS_SCP_UNARY, /**< Unary expression of type UMS_SCP_UnaryOp */
    UMS_SCP_BINARY, /**< Binary expression of type UMS_SCP_BinaryOp */
    UMS_SCP_BASIC, /**< Basic term of type UMS_SCP_BasicTerm */
};

/** Node holding an arbitrary expression, with an identifier so you
 * know which it is */
struct UMS_SCP_Node
{
    /** Value of the node which allows sorting of the parse tree
     *  as expected by the SCP .
     *  The sort value for the node is assigned by the UMS client according
     *  to the sort criteria they expect from SCP.
     *  It is added in to the node because the sort value of a top node can
     *  depend on the below nodes in that case the value need not be cached by
     *  the client else where.
     *  For the use of #UMS_SCP_SortNodes Function. */
    unsigned int sort_value;
    /** The type of expression contained by this node */
    enum UMS_SCP_ExprType opType;
    /** Flag used when trying to match expressions */
    bool matched;
    /** The expression */
    union UMS_SCP_ParseExpr operation;
};

/** The parse tree */
struct UMS_SCP_Tree
{
    struct UMS_SCP_Node *pNode;

    /* Maybe other data to track things like tree depth */
};

/** UMS client specific function comparing two nodes
 *
 * See #UMS_SCP_SortNodes.
 */
typedef int32_t (*UMS_SCP_CompareFn)(struct UMS_SCP_Node *a,
                                      struct UMS_SCP_Node *b);


/** @brief The function compares search criteria represented as a parse tree
 * with a predefined template.
 * The template should have simpler structure of array,
 * where elements are ordered according to the order
 * in which nodes will be visited in the parse tree.
 *
 * Node order matters, so the nodes should have been normalised
 * already.
 *
 * @param[in] root - the root of subtree to be compared.
 *            It should have a tree structure
 *
 * @param[in] templt - predefined template to compare with it.
 *            Template is an array
 *
 * @param[in] templateSize - size of the template array
 *
 * @param[in] ignore_vals - Do we consider values in the comparison?
 *
 * @param[out] result - Will have true if the tree and template are same.
 *                      else will contain false.
 *                      result is valid only if interface returns UMS_SCP_STATUS_OK
 *
 * @return UMS_SCP_STATUS_OK - If successfully carried out the comparision.
 * @return UMS_SCP_STATUS_FAILED - If failed to carry out the comparision.
 * @return UMS_SCP_STATUS_INVALID_PARAMETER - If an invalid parameter is passed.
 *
 */
SYSTEM_STATUS UMS_SCP_Compare(struct UMS_SCP_Node *root,
                              struct UMS_SCP_Node *templt,
                              int templateSize,
                              bool ignore_vals,
                              bool *result);

/** @brief The function removes the extra parenthesis according to the below
    rules
 UMS_SCP_PARENS Parenthesis removal rules
  *
  *   Parenthesis are extra if the following conditions are true:
  * - current node is parenthesis (opType == UMS_SCP_UNARY)
  *   with the child binary AND operator (opType == UMS_SCP_BINARY && cds_op == UMS_SCP_AND)
  * - current node is parenthesis (opType == UMS_SCP_UNARY)
  *   with the child basic operation (opType == UMS_SCP_BASIC)
  * - current node is binary OR operator (opType == UMS_SCP_BINARY && cds_op == UMS_SCP_OR)
  *   having a child (one or both) parenthesis (opType == UMS_SCP_UNARY)
  *
  * Examples.
  * The following trees

   1a.  a1               2a.    a1          3a.    o
       / \                     /  \               / \
      b1  p                   b1  p              p1  p2
          |                       |              |   |
          a2                      b2             b1  b2
         / \
        b2  b3

   will have the following structure appropriately

   1b.  a1               2b.    a1          3b.    o
       / \                     /  \               / \
      b1  a2                   b1 b2             b1  b2
         / \
        b2 b3
 *
 * Where:
 * a1,a2 - and (high precedence)
 * o - or  (low precedence)
 * b - basic expression
 * b1,b2,b3 - basic expressions with different types of properties
 * p,p1,p2 - parenthesis
 * @param[out] pTree - The output tree will have the above mentioned parenthesis
 *                     removal rules applied to it.
 *
 * @return UMS_SCP_STATUS_OK - If successfully carried out the removal operation.
 * @return UMS_SCP_STATUS_FAILED - If failed to carry out the removal operation.
 * @return UMS_SCP_STATUS_INVALID_PARAMETER - If an invalid parameter is passed.
 *
 */

SYSTEM_STATUS UMS_SCP_RemoveAllExtraParenthesis(struct UMS_SCP_Tree *pTree);

/** Inclines parse tree to the left. The meaning of the criteria
 * will not change. Nodes reordering is possible on homogeneous subtrees only.
 * After calling the function the tree
 * @verbatim
 *      a1
 *     / \
 *    b1  a2
 *       / \
 *      b2 a3
 *        / \
 *       b3 b4
 * @endverbatim
 *
 * will look as
 *
 * @verbatim
 *       a1
 *      / \
 *     a2  b1
 *    / \
 *   a3 b2
 *  / \
 * b3 b4
 * @endverbatim
 *
 * and the tree
 * @verbatim
 *           a1
 *          / \
 *         a2  b1
 *        /  \
 *       a3   \
 *      / \    \
 *     b3 b4   a4
 *            /  \
 *          ( )  b5
 *           |
 *           o1
 *          / \
 *         b6 b7
 * @endverbatim
 *
 * will look as
 *
 * @verbatim
 *           a1
 *          / \
 *         a2  b1
 *        /  \
 *       a4   \
 *      / \    \
 *     a3  b5 ( )
 *    / \      |
 *   b3 b4     o1
 *            / \
 *           b6 b7
 * @endverbatim
 *  a1, a2, a3, a4 - binary and nodes
 *  b1, b2, b3, b4, b5, b6, b7 - basic nodes
 *  ( ) - parenthesis
 *
 * @param[in] tree - parse tree to incline.
 *
 * @retval #UMS_SCP_STATUS_OK
 * @retval #UMS_SCP_STATUS_FAILED
 */
SYSTEM_STATUS UMS_SCP_LeftIncline(const struct UMS_SCP_Tree *tree);

/** Sorts the tree according to generic rules of operator precedence and
 * custom node comparison rules. It works on the left inclined tree,
 * therefore #UMS_SCP_LeftIncline function should be called before.
 *
 * Sorts the nodes in a parse tree so that properties and operators
 * appear in a standard order. This allows comparison to be made on
 * tree structure to match templates.
 *
 * @param[in] tree - parse tree to sort.
 *
 * @param[in] compare - compare function handler implementing
 *                      custom rules of nodes' comparison.
 *
 * @retval #UMS_SCP_STATUS_OK
 * @retval #UMS_SCP_STATUS_FAILED
 */
SYSTEM_STATUS UMS_SCP_SortNodes(const struct UMS_SCP_Tree *tree,
                                UMS_SCP_CompareFn compare);

/** @} */

#ifdef __cplusplus
};
#endif

#endif /* UMS_SCP_TREE_H_ */
