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

#ifndef UMS_SCP_H_
#define UMS_SCP_H_

#include "ums_scp_tree.h"

/** @defgroup UMS_SCP Search Criteria Parser Interface
 * @ingroup UMS_CDS
 *
 * The parser is designed to parse generic search criteria.
 * It is responsible for ensuring that any valid syntax can be parsed.
 * If the syntax is valid, then a parse tree is passed to #UMS_SCP_CdsGetObjectFilter
 * callback function.
 *
 * To use SCP, UMS must be built with UMS_PRJ_USE_SCP defined at the source code
 * and build environment levels.
 *
 * The #UMS_SCP_CdsGetObjectFilter callback function is responsible for
 * determining if a given search criteria is valid (dependent on the underlying
 * database where the search will be executed) and for returning an equivalent
 * UMS client filter object. UMS will then use the returned filter object when
 * it requests the list of objects to be returned in the action response.
 * The #UMS_SCP_CdsGetObjectFilter callback function is supplied on a per container
 * basis via UMS_CDS_RegisterContainer().
 *
 * The callback functions know how to navigate the generated parse tree,
 * but do not have any knowledge of the implementation of the parsing.
 *
 * The parse tree structure is defined here:
 *
 * @ref UMS_SCP_TREE
 *
 * The UMS SCP interface provides the following interface that allows an UMS
 * client to navigate the parse tree.
 *
 * @ref UMS_SCP_TREE_STACK
 *
 * For example, the following search criteria:
 *
 * (upnp:channelID = "1:2:45") and ((upnp:scheduledEndTime > "2010-10-29T15:44:32.345Z"
 * and upnp:scheduledStartTime < "2010-10-29T15:44:37.000Z")
 *
 * would result in the following parse tree being passed to the UMS Client
 *
 * @verbatim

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
 @endverbatim
 */

#ifdef __cplusplus
extern "C" {
#endif

/** @addtogroup UMS_SCP
 * @{
 */

/** @brief Macro for constructing return status. */
#define UMS_SCP_STATUS(status, severity)                     \
    SYSTEM_MAKE_COMPONENT_STATUS(UMS_COMP_ID, UMS_MAKE_IF_ID(UMS_SCP_IF_ID), \
                                 (severity), (status))

/** @brief Generic success */
#define UMS_SCP_STATUS_OK UMS_SCP_STATUS(0u, SEVERITY_NONE)

/** @brief Generic failure, unknown reason. */
#define UMS_SCP_STATUS_FAILED UMS_SCP_STATUS(1u, SEVERITY_SEVERE)

/** @brief Invalid input parameter */
#define UMS_SCP_STATUS_INVALID_PARAMETER UMS_SCP_STATUS(2u, SEVERITY_SEVERE)


/** @brief Initialises UMS SCP interface.
 *  @retval #UMS_SCP_STATUS_OK
 *  @retval #UMS_SCP_STATUS_FAILED
 */
SYSTEM_STATUS UMS_SCP_Init(void);

/** @brief Terminates the UMS SCP interface.
 *  @retval #UMS_SCP_STATUS_OK
 *  @retval #UMS_SCP_STATUS_FAILED
 */
SYSTEM_STATUS UMS_SCP_Term(void);

/** @brief Parse a search string, returning the equivalent parse tree.
 *  @param[in] string - string to parse
 *  @param[out] tree - equivalent parse tree.
 *  @retval #UMS_SCP_STATUS_OK
 *  @retval #UMS_SCP_STATUS_INVALID_PARAMETER
 *  @retval #UMS_SCP_STATUS_FAILED
 *
 * The structure of a parse tree depends on the structure of the search criteria.
 * If the precedence of the operators in the search criteria is from left to right,
 * its parse tree will be inclined to the left, in other words it will grow
 * from the left side.
 * For example, search criteria "b1 and b2 and b3 and b4" will be parsed
 * to produce the following tree:
 * @verbatim
 *           a3
 *          /  \
 *         a2  b4
 *        /  \
 *       a1  b3
 *      /  \
 *     b1  b2
 * @endverbatim
 *
 * If the precedence of the operators in the search criteria is from right to left,
 * its parse tree will be inclined to the right.
 * If we take a radical example,
 * search criteria "((b1) and ((b2) and ((b3) and (b4))))" will have the
 * following tree representation:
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
 * The position of a basic expression in the tree e.g. b3 and b4 above, is always
 * from left to right according to their position in the search criteria.
 *
 * @note When the client has finished processing the tree, UMS_SCP_FreeParseTree()
 * must be called.
 */
SYSTEM_STATUS UMS_SCP_Parse(const char *string,
                            struct UMS_SCP_Tree **tree);

/** Free parse tree
 *
 * @param[in] tree - parse tree to delete
 *
 * @retval #UMS_SCP_STATUS_OK
 * @retval #UMS_SCP_STATUS_INVALID_PARAMETER
 */
SYSTEM_STATUS UMS_SCP_FreeParseTree(struct UMS_SCP_Tree *tree);

/** @} */

#ifdef __cplusplus
};
#endif

#endif /* UMS_SCP_H_ */

