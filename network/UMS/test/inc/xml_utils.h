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
 * File :        ums_c_mock.h
 * Description : UMS client mock interfaces
 *
 * This file provides the interfaces to prepare and start the UMS mock client
 */

#ifndef XML_UTILS_H_
#define XML_UTILS_H_

#include <stdbool.h>

#include "ixml.h"


bool TH_XML_AppendNewTextNode(IXML_Element *parent_node,
                              const char *text);

IXML_Element *TH_XML_AppendNewChildElement(IXML_Node *parent_node,
                                           const char *element_name);

IXML_Element *TH_XML_AppendNewChildElementNS(IXML_Node *parent_node,
                                             const char *element_name,
                                             const char *attr_ns_node_name,
                                             const char *attr_ns_value);

bool TH_XML_AppendChildElementAndTextNode(IXML_Node *parent_node,
                                          const char *element_name,
                                          const char *text);

IXML_Node *TH_XML_NodeGetChildNode(IXML_Node * nodeptr,
                                   const char *localname);

const char *TH_XML_GetChildTextNodeValue(IXML_Element * parent);

const char *TH_XML_NodeGetChildElementValue(IXML_Node *nodeptr,
                                            const char *name);

#endif /* XML_UTILS_H_ */

