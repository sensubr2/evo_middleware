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

/* Compile with:
 * gcc -Wall -pedantic --std=c99 -DBUILD_EXE -I <IXML_INC>
 *   xmldiff.c <IXML_LIB> -o xmldiff
 *
 * Where:
 *   <IXML_INC> is the path to the IXML include directory.
 *
 *   <IXML_LIB> is the path to libixml.a
 *
 * If you don't define BUILD_EXE, then you don't get main. This allows
 * you to link the compare functionality into another executable.
 *
 * You can also define XMLDIFF_DEBUG to be extra verbose in the compares.
 */

#ifdef BUILD_EXE
#include <stdio.h>
#include <stdlib.h>
#endif

#include <stddef.h>
#include <stdbool.h>
#include <string.h>

#include "ixml.h"
#include "xmldiff.h"

#ifdef XMLDIFF_DEBUG
#define DBG(x) printf x
#else
#define DBG(x)
#endif

static const char **esc_nodes = NULL;
static int n_esc_nodes = 0;

/** Identify whether we should be comparing a text node as escaped XML.
 *
 * The text node should be treated as XML if the parent element node
 * name matches one of the names in our list.
 *
 * @param[in] n Node to check
 *
 * @retval 1 Escaped XML expected
 * @retval 0 Plain text expected
 */
static int escaped_xml_expected(IXML_Node *n)
{
    IXML_Node *parent_node;
    const DOMString parent_name;
    int xml = 0;

    parent_node = ixmlNode_getParentNode(n);
    if (parent_node)
    {
        parent_name = ixmlNode_getNodeName(parent_node);
        if (parent_name)
        {
            int i;

            for (i = 0; i < n_esc_nodes; i++)
            {
                if (strcmp(parent_name, esc_nodes[i]) == 0)
                {
                    xml = 1;
                    break;
                }
            }
        }
    }
    return xml;
}

/* Check the attributes associated with a node are the same
 *
 * == 0 Attributes match
 * < 0 Node a has attributes missing in node b
 * > 0 Node b has more attributes than node a
 */
static int compareNodeAttributes(IXML_Node *a, IXML_Node *b)
{
    IXML_NamedNodeMap *attributes_a, *attributes_b;
    int rc;

    attributes_a = ixmlNode_getAttributes(a);
    attributes_b = ixmlNode_getAttributes(b);

    if (!attributes_a && !attributes_b)
    {
        /* no attributes to check */
        rc = 0;
    }
    else if (attributes_a && !attributes_b)
    {
        ixmlNamedNodeMap_free(attributes_a);
        rc = 1;
    }
    else if (!attributes_a && attributes_b)
    {
        ixmlNamedNodeMap_free(attributes_b);
        rc = -1;
    }
    else
    {
        unsigned long n_attr_a, n_attr_b;

        n_attr_a = ixmlNamedNodeMap_getLength(attributes_a);
        n_attr_b = ixmlNamedNodeMap_getLength(attributes_b);

        if (n_attr_a != n_attr_b)
        {
            rc = (n_attr_a > n_attr_b) ? 1 : -1;
        }
        else
        {
            unsigned long i;

            rc = 0;
            for (i = 0u; i < n_attr_a; i++)
            {
                IXML_Node *attr_a, *attr_b;
                const DOMString attrname_a;
                const DOMString attrval_a;
                const DOMString attrval_b;

                /* Get an attribute */
                attr_a = ixmlNamedNodeMap_item(attributes_a, i);
                attrname_a = ixmlNode_getNodeName(attr_a);

                /* Get the matching attribute */
                attr_b = ixmlNamedNodeMap_getNamedItem(attributes_b,
                                                       attrname_a);

                if (!attr_b)
                {
                    rc = 1;
                    break;
                }

                attrval_a = ixmlNode_getNodeValue(attr_a);
                attrval_b = ixmlNode_getNodeValue(attr_b);

                rc = strcmp(attrval_a, attrval_b);
                if (rc != 0)
                {
                    break;
                }
            }
        }

        ixmlNamedNodeMap_free(attributes_a);
        ixmlNamedNodeMap_free(attributes_b);
    }

    return rc;
}

/* Ensures node a and node b have the same child nodes and the same value.
 *
 * Recursive function.
 *
 * Warning: Modifies node b.
 *
 * == 0 Nodes are the same
 * > 0 Node a is 'greater' than node b
 * < 0 Node b is 'greater' than node a
 */
static int _compareNodes(IXML_Node *a, IXML_Node *b)
{
    IXML_Node *child_of_a, *child_of_b;
    const DOMString node_name_a;
    const DOMString node_name_b;
    const DOMString node_value_a;
    const DOMString node_value_b;
    unsigned short node_type_a, node_type_b;
    int signif_node_count;
    int rc;

    DBG(("Comparing nodes "));

    node_type_a = ixmlNode_getNodeType(a);
    node_type_b = ixmlNode_getNodeType(b);

    if (node_type_a != node_type_b)
    {
        DBG(("Type mismatch\n"));
        rc = (node_type_a > node_type_b) ? 1 : -1;
        return rc;
    }

    /* Do we need to check namespace separately from local type? */
    node_name_a = ixmlNode_getNodeName(a);
    node_name_b = ixmlNode_getNodeName(b);

    DBG(("%s, %s ... ", node_name_a, node_name_b));

    rc = strcmp(node_name_a, node_name_b);
    if (rc != 0)
    {
        DBG(("Name mismatch\n"));
        return rc;
    }

    /* If the node can have a value, check it */
    switch (node_type_a)
    {
    case eTEXT_NODE:
        /* If the parent node is an element matching certain criteria,
         * then treat the text node content as escaped XML */
        if (escaped_xml_expected(a))
        {
            IXML_Document *xml_a;
            IXML_Document *xml_b = NULL;

            node_value_a = ixmlNode_getNodeValue(a);
            node_value_b = ixmlNode_getNodeValue(b);

            xml_a = ixmlParseBuffer(node_value_a);
            if (xml_a)
            {
                xml_b = ixmlParseBuffer(node_value_b);
                if (!xml_b)
                {
                    ixmlDocument_free(xml_a);
                    xml_a = NULL;
                }
            }

            if (xml_a && xml_b)
            {
                rc = _compareNodes((IXML_Node *) xml_a, (IXML_Node *)xml_b);

                ixmlDocument_free(xml_a);
                ixmlDocument_free(xml_b);
                if (rc != 0)
                {
                    DBG(("Escaped XML mismatch\n"));
                    return rc;
                }
                break;
            }
            /* else can't compare as XML, so just do the text compare */
        }

        /*lint -fallthrough Otherwise treat the text node normally. */
    case eATTRIBUTE_NODE:
    case eCDATA_SECTION_NODE:
        node_value_a = ixmlNode_getNodeValue(a);
        node_value_b = ixmlNode_getNodeValue(b);

        rc = strcmp(node_value_a, node_value_b);
        if (rc != 0)
        {
            DBG(("Value mismatch\n"));
            return rc;
        }
        break;

    default:
        break;
    }

    /* Check attributes */
    switch (node_type_a)
    {
    case eELEMENT_NODE:
        rc = compareNodeAttributes(a, b);
        if (rc != 0)
        {
            DBG(("Attribute mismatch\n"));
            return rc;
        }
        break;

    default:
        break;
    }

    /* If the node can have children, do recursive compares */
    switch (node_type_a)
    {
    case eELEMENT_NODE:
    case eDOCUMENT_NODE:
        DBG(("Checking children\n"));
        child_of_a = ixmlNode_getFirstChild(a);

        while (child_of_a)
        {
            bool cofa_is_empty_text_node = false;
            bool b_has_text_node = false;
            unsigned short typeof_a = ixmlNode_getNodeType(child_of_a);
            const DOMString valueof_a = ixmlNode_getNodeValue(child_of_a);

            if ((IXML_NODE_TYPE)typeof_a == eTEXT_NODE)
            {
                if (NULL != valueof_a)
                {
                    if (strlen(valueof_a) == 0u)
                    {
                        cofa_is_empty_text_node = true;
                    }
                }
                else
                {
                    cofa_is_empty_text_node = true;
                }
            }

            child_of_b = ixmlNode_getFirstChild(b);

            while (child_of_b)
            {
                if (ixmlNode_getNodeType(child_of_b) == (unsigned short)eTEXT_NODE)
                {
                    b_has_text_node = true;
                }

                rc = _compareNodes(child_of_a, child_of_b);

                /* Found a match. */
                if (rc == 0)
                {
                    break;
                }

                child_of_b = ixmlNode_getNextSibling(child_of_b);
            }

            if (!child_of_b)
            {
                /* An empty text node is equivalent to no text node. */
                if (!cofa_is_empty_text_node || b_has_text_node)
                {
                    /* None of the b's children matched. Therefore a and b
                     * are different. */
                    DBG(("Mismatch in children\n"));

                    return 1;
                }
            }
            else if (rc == 0)
            {
                IXML_Node *temp;

                /* Delete the node from b, so we avoid matching
                 * again. This also improves search time. */
                (void)ixmlNode_removeChild(b, child_of_b, &temp);
                ixmlNode_free(temp);
            }
            else
            {
                /* Haven't matched child_of_a yet, and still have children of b.
                   Continue checking */
            }

            child_of_a = ixmlNode_getNextSibling(child_of_a);
        }

        /* All child nodes in b should have been removed (with the
         * exception of an empty text node, and processing nodes that
         * we ignore. If they have not, then b has nodes not present
         * in a. */
        signif_node_count = 0;
        child_of_b = ixmlNode_getFirstChild(b);
        while (child_of_b)
        {
            unsigned short typeof_b = ixmlNode_getNodeType(child_of_b);
            const DOMString valueof_b = ixmlNode_getNodeValue(child_of_b);

            switch (typeof_b)
            {
            case eTEXT_NODE:
                if (NULL != valueof_b)
                {
                    /* Empty text nodes are not significant */
                    if (strlen(valueof_b) == 0u)
                    {
                        break;
                    }
                }
                else
                {
                    break;
                }
            /*lint -fallthrough */
            case eELEMENT_NODE:
            case eATTRIBUTE_NODE:
            case eCDATA_SECTION_NODE:
                signif_node_count++;
                break;

            /* Don't care about other node types */
            default:
                break;
            }

            child_of_b = ixmlNode_getNextSibling(child_of_b);
        }

        if (signif_node_count > 0)
        {
            DBG(("Mismatch in children\n"));
            return -1;
        }

        break;

    default:
        break;
    }

    DBG(("Nodes match\n"));
    return 0;
}

/* Ensures node a and node b have the same child nodes and the same value.
 *
 * == 0 Nodes are the same
 * > 0 Node a is 'greater' than node b
 * < 0 Node b is 'greater' than node a
 */
int compareNodes(IXML_Node *a, IXML_Node *b)
{
    /* Clone node B before comparing */
    IXML_Node *clone;
    int result;

    clone = ixmlNode_cloneNode(b, TRUE);
    if (clone)
    {
        result = _compareNodes(a, clone);
        ixmlNode_free(clone);
    }
    else
    {
        fprintf(stderr, "Failed to clone node b, can't compare without "
                "modifying that node.\n");
        result = -10;
    }

    return result;
}

void setEscapedElements(const char **map, size_t n_map)
{
    esc_nodes = map;
    n_esc_nodes = (int)n_map;
}

#ifdef BUILD_EXE
static const char*
get_ixml_error_string(IXML_ERRORCODE code)
{
#define CASE(CODE) case IXML_ ## CODE: return #CODE

    switch (code)
    {
        CASE(INDEX_SIZE_ERR);
        CASE(DOMSTRING_SIZE_ERR);
        CASE(HIERARCHY_REQUEST_ERR);
        CASE(WRONG_DOCUMENT_ERR);
        CASE(INVALID_CHARACTER_ERR);
        CASE(NO_DATA_ALLOWED_ERR);
        CASE(NO_MODIFICATION_ALLOWED_ERR);
        CASE(NOT_FOUND_ERR);
        CASE(NOT_SUPPORTED_ERR);
        CASE(INUSE_ATTRIBUTE_ERR);
        CASE(INVALID_STATE_ERR);
        CASE(SYNTAX_ERR);
        CASE(INVALID_MODIFICATION_ERR);
        CASE(NAMESPACE_ERR);
        CASE(INVALID_ACCESS_ERR);
        CASE(SUCCESS);
        CASE(NO_SUCH_FILE);
        CASE(INSUFFICIENT_MEMORY);
        CASE(FILE_DONE);
        CASE(INVALID_PARAMETER);
        CASE(FAILED);
        CASE(INVALID_ITEM_NUMBER);
    }
    return "** UNKNOWN ERROR CODE !! **";

#undef CASE
}

/* Loads the specified XML file
 *
 * exits on failure
 */
static IXML_Document *load_document(const char *file)
{
    IXML_Document *doc = NULL;
    int rc;

    rc = ixmlLoadDocumentEx(file, &doc);
    if (rc != IXML_SUCCESS)
    {
        fprintf(stderr,
                "** error : can't load document %s : "
                "error %d (%s)\n",
                file, rc, get_ixml_error_string(rc));
        exit(EXIT_FAILURE);
    }

    return doc;
}

int main(int argc, char **argv)
{
    IXML_Document *doc_a = NULL;
    IXML_Document *doc_b = NULL;
    int rc;

    if (argc < 3)
    {
        fprintf(stderr, "Usage: %s file_a file_b <esc_node>\n",
                argv[0]);
        exit(EXIT_FAILURE);
    }

    doc_a = load_document(argv[1]);
    doc_b = load_document(argv[2]);

    if (argc > 3)
    {
        /* Casting (char **) to (const char **) is generally bad.
         * However in this case, the const version is only there to
         * prevent the rest of the module modifying the array.
         */
        char **esc = &argv[3];

        setEscapedElements((const char **) esc, (size_t)(argc - 3));
    }

    rc = compareNodes((IXML_Node *) doc_a, (IXML_Node *) doc_b);

    if (rc == 0)
    {
        printf("Documents are the same\n");
    }
    else
    {
        printf("Documents are different\n");
    }

    ixmlDocument_free(doc_a);
    ixmlDocument_free(doc_b);

    return rc;
}
#endif /* BUILD_EXE */
