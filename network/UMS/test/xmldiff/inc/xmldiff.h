/* Copyright (c) NDS Limited 2011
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

#ifndef XMLDIFF_H_
#define XMLDIFF_H_

#include <stddef.h>

#include "ixml.h"

/** Set the names of all the elements which will contain escaped XML.
 *
 * XML can be escaped and inserted into a text node. This allows XML
 * to contain XML without the contained XML corrupting the containing
 * XML. When doing a compare of two XML trees, escaped XML is very
 * likely to compare unequal if treated as text. This function
 * specifies the names of element nodes that contain escaped XML. In
 * the comparison, the text nodes will be unescaped, and compared as
 * XML.
 *
 * @param[in] map array of NULL terminated strings.
 *
 * @param[in] n_map number of NULL terminated strings in \p map.
 */
void setEscapedElements(const char **map, size_t n_map);

/** Compares two XML nodes.
 *
 * @param[in] a First node to compare.
 *
 * @param[in] b Second node to compare.
 *
 * @retval 0 if the nodes compare equal.
 *
 * @retval -ve if a is 'less' than b.
 *
 * @retval +ve is a is 'greater' than b.
 */
int compareNodes(IXML_Node *a, IXML_Node *b);

#endif /* XMLDIFF_H_ */
