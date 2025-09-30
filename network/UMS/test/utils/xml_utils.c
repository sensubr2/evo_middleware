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
 *  action_utils.c : This file contains XML formatting utilities.
 *
 */

#include <stdbool.h>

#include "ixml.h"
#include "xml_utils.h"

bool TH_XML_AppendNewTextNode(IXML_Element *parent_node,
                              const char *text)
{
    IXML_Node *text_node;
    IXML_Document *owner_document =
        ixmlNode_getOwnerDocument((IXML_Node *)parent_node);
    bool retval = false;

    text_node = ixmlDocument_createTextNode(owner_document, text);

    if (text_node != NULL)
    {
        if (ixmlNode_appendChild((IXML_Node *)parent_node, text_node) ==
                (int)IXML_SUCCESS)
        {
            retval = true;
        }
        else
        {
            ixmlNode_free(text_node);
        }
    }

    return retval;
}

IXML_Element *TH_XML_AppendNewChildElement(IXML_Node *parent_node,
                                           const char *element_name)
{
    IXML_Element *new_element;
    IXML_Document *owner_document =
        ixmlNode_getOwnerDocument((IXML_Node *)parent_node);

    new_element = ixmlDocument_createElement(owner_document, element_name);

    if (new_element != NULL)
    {
        if (ixmlNode_appendChild(parent_node, (IXML_Node *)new_element) !=
                (int)IXML_SUCCESS)
        {
            ixmlNode_free((IXML_Node *)new_element);
            new_element = NULL;
        }
    }

    return new_element;
}

IXML_Element *TH_XML_AppendNewChildElementNS(IXML_Node *parent_node,
                                             const char *element_name,
                                             const char *attr_ns_node_name,
                                             const char *attr_ns_value)
{
    IXML_Element *new_element;
    IXML_Document *owner_document =
        ixmlNode_getOwnerDocument((IXML_Node *)parent_node);
    int retval;

    new_element = ixmlDocument_createElementNS(owner_document,
                                               attr_ns_value,
                                               element_name);

    if (new_element != NULL)
    {

        retval = ixmlElement_setAttribute(new_element,
                                          attr_ns_node_name,
                                          attr_ns_value);

        if (retval == (int)IXML_SUCCESS)
        {
            retval = ixmlNode_appendChild(parent_node, (IXML_Node *)new_element);
        }

        if (retval != (int)IXML_SUCCESS)
        {
            ixmlNode_free((IXML_Node *)new_element);
            new_element = NULL;
        }
    }

    return new_element;
}

bool TH_XML_AppendChildElementAndTextNode(IXML_Node *parent_node,
                                          const char *element_name,
                                          const char *text)
{
    IXML_Element *new_element_node;
    bool retval = true;

    new_element_node = TH_XML_AppendNewChildElement(parent_node, element_name);

    if (new_element_node != NULL)
    {
        if (text != NULL)
        {
            if (TH_XML_AppendNewTextNode(new_element_node, text) == false)
            {
                ixmlElement_free(new_element_node);
                retval = false;
            }
        }
    }
    else
    {
        retval = false;
    }

    return retval;
}

IXML_Node *TH_XML_NodeGetChildNode(IXML_Node * nodeptr,
                                   const char *localname)
{
    IXML_Node *test_node;

    test_node = ixmlNode_getFirstChild(nodeptr);

    while (test_node != NULL)
    {
        const char *test_name = ixmlNode_getNodeName(test_node);

        if (test_name != NULL)
        {
            if (strcmp(test_name, localname) == 0)
            {
                break;
            }
        }

        test_node = ixmlNode_getNextSibling(test_node);
    }

    return test_node;
}

const char *TH_XML_GetChildTextNodeValue(IXML_Element * parent)
{
    IXML_Node * node = ixmlNode_getFirstChild((IXML_Node *)parent);
    const char *string = NULL;

    if (node != NULL)
    {
        if (ixmlNode_getNodeType(node) == eTEXT_NODE)
        {
            string = ixmlNode_getNodeValue(node);
        }
    }

    return string;
}

const char *TH_XML_NodeGetChildElementValue(IXML_Node *nodeptr,
                                            const char *name)
{
    IXML_Node * node;
    const char *value;

    value = NULL;
    node = TH_XML_NodeGetChildNode(nodeptr, name);

    if (node != NULL)
    {
        if (ixmlNode_getNodeType(node) == eELEMENT_NODE)
        {
            value = TH_XML_GetChildTextNodeValue((IXML_Element *)node);
        }
    }

    return value;
}


