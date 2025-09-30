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

#include <stdio.h>

#include "ixml.h"

#define DBG(x) printf x

#define ARRAY_SIZE(x) ((sizeof(x) / sizeof((x)[0])))

static const char *node_types[] =
{
    "Unknown",
    "Invalid",
    "Element",
    "Attribute",
    "Text",
    "CDATA",
    "Entity ref",
    "Entity",
    "Processing instruction",
    "Comment",
    "Document",
    "Document type",
    "Document fragment",
    "Notation"
};

static const char spaces[] = "                       ";

static const char *nodeType(IXML_Node *node)
{
    IXML_NODE_TYPE type;

    type = ixmlNode_getNodeType(node);

    if ((type < 0) || (type >= ARRAY_SIZE(node_types)))
    {
        type = 0;
    }

    return node_types[type];
}

/* This function is recursive */
void dump(IXML_Node *node, int depth)
{
    const char *pfx;
    const DOMString name;
    const DOMString val;
    const DOMString lname;
    const DOMString prefix;
    const DOMString namespace;
    IXML_Node *child;
    int offset;

    if (depth < sizeof(spaces))
    {
        offset = sizeof(spaces) - depth - 1;
    }
    else
    {
        offset = 0;
    }
    pfx = &spaces[offset];

    name = ixmlNode_getNodeName(node);
    val = ixmlNode_getNodeValue(node);
    lname = ixmlNode_getLocalName(node);
    prefix = ixmlNode_getPrefix(node);
    namespace = ixmlNode_getNamespaceURI(node);

    DBG(("%s---\n", pfx));
    DBG(("%sNode type %s\n", pfx, nodeType(node)));
    if (name)
    {
        DBG(("%sFully qualified node name %s\n", pfx, name));
    }
    if (prefix)
    {
        DBG(("%sPrefix %s\n", pfx, prefix));
    }
    if (lname)
    {
        DBG(("%sLocal node name %s\n", pfx, lname));
    }
    if (namespace)
    {
        DBG(("%sNamespace is %s\n", pfx, namespace));
    }
    if (val)
    {
        DBG(("%sValue %s\n", pfx, val));
    }

    if (ixmlNode_getNodeType(node) == eELEMENT_NODE)
    {
        IXML_NamedNodeMap *map;

        /* Dump attributes separately */
        map = ixmlNode_getAttributes(node);

        if (map)
        {
            unsigned long n;

            for (n = 0ul; n < ixmlNamedNodeMap_getLength(map); n++)
            {
                IXML_Node *attr;

                attr = ixmlNamedNodeMap_item(map, n);
                if (attr)
                {
                    dump(attr, depth + 1);
                }
            }

            ixmlNamedNodeMap_free(map);
        }
    }

    child = ixmlNode_getFirstChild(node);
    while (child)
    {
        dump(child, depth + 1);
        child = ixmlNode_getNextSibling(child);
    }
}

#ifdef BUILD_EXE
int main(int argc, char **argv)
{
    int arg;

    /* Skip argument 0 == program name */
    for (arg = 1; arg < argc; arg++)
    {
        IXML_Document *doc;
        char *file = argv[arg];

        DBG(("Dumping %s\n", file));
        doc = ixmlLoadDocument(file);
        if (!doc)
        {
            DBG(("Failed to load.\n"));
        }
        else
        {
            dump((IXML_Node *) doc, 1);
        }
    }
}
#endif /* BUILD_EXE */
