/**
 *
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 */

/******************************************************************************/
/*************************** I N C L U D E S **********************************/
/******************************************************************************/
#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "system_common.h"
#include "systemutil_xml.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "ixml.h"
#include "mock_sysutil.h"

/******************************************************************************/
/********************* C U S T O M   D E F I N E S ****************************/
/******************************************************************************/
#define UNUSED(x)       (void)(x)
#define SETTYPE(type,x) ((type)((void *)(x)))
#define NOT_MODIFIED(x) (*x = *x)

/******************************************************************************/
/*********************** I M P L E M E N T A T I O N **************************/
/******************************************************************************/

/**
 * This function returns the SYSTEM_STATUS code corresponding to the IXML
 * error/status passed to it.
 *
 * @param[in] in_status - is an input parameter which provides status code
 * returned by IXML library API'S.
 *
 * @return SYSTEMUTIL_STATUS
 */
static SYSTEM_STATUS Get_System_Status(int in_status)
{
    SYSTEM_STATUS  l_status;
    IXML_ERRORCODE status = (IXML_ERRORCODE)in_status;

    switch (status)
    {
        case IXML_SUCCESS:
        {
            l_status = SYSTEMUTIL_STATUS_OK;
            break;
        }
        case IXML_HIERARCHY_REQUEST_ERR:
        {
            l_status = SYSTEMUTIL_STATUS_HIERARCHY_REQUEST_ERR;
            break;
        }
        case IXML_WRONG_DOCUMENT_ERR:
        {
            l_status = SYSTEMUTIL_STATUS_INVALID_OBJECT;
            break;
        }
        case IXML_INVALID_CHARACTER_ERR:
        {
            l_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
            break;
        }
        case IXML_NO_MODIFICATION_ALLOWED_ERR:
        {
            l_status = SYSTEMUTIL_STATUS_BUSY;
            break;
        }
        case IXML_NOT_FOUND_ERR:
        {
            l_status = SYSTEMUTIL_STATUS_NOT_FOUND;
            break;
        }
        case IXML_NOT_SUPPORTED_ERR:
        {
            l_status = SYSTEMUTIL_STATUS_NOT_SUPPORTED;
            break;
        }
        case IXML_INUSE_ATTRIBUTE_ERR:
        {
            l_status = SYSTEMUTIL_STATUS_IN_USE;
            break;
        }
        case IXML_NAMESPACE_ERR:
        {
            l_status = SYSTEMUTIL_STATUS_NAMESPACE_ERR;
            break;
        }
        case IXML_INSUFFICIENT_MEMORY:
        {
            l_status = SYSTEMUTIL_STATUS_NO_MEMORY;
            break;
        }
        case IXML_INVALID_PARAMETER:
        {
            l_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
            break;
        }
        case IXML_FAILED:
        {
            l_status = SYSTEMUTIL_STATUS_FAILED;
            break;
        }
        default:
        {
            /* IXML_INDEX_SIZE_ERR
               IXML_DOMSTRING_SIZE_ERR
               IXML_NO_DATA_ALLOWED_ERR
               IXML_INVALID_STATE_ERR
               IXML_SYNTAX_ERR
               IXML_INVALID_MODIFICATION_ERR
               IXML_INVALID_ACCESS_ERR
               IXML_NO_SUCH_FILE
               IXML_FILE_DONE
               IXML_INVALID_ITEM_NUMBER
            */
            l_status = SYSTEMUTIL_STATUS_FAILED;
        }
    }

    return l_status;
}

SYSTEM_STATUS SYSTEMUTIL_XML_Init(void)
{
    /* This function is just a placeholder. */
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_XML_Term(void)
{
    /* This function is just a place holder. */
    return SYSTEMUTIL_STATUS_OK;
}

const DOMString SYSTEMUTIL_XML_Node_getNodeName(SYSTEMUTIL_XML_Node_t nodeptr)
{
    const DOMString l_nodeName;

    l_nodeName = ixmlNode_getNodeName(SETTYPE(IXML_Node *, nodeptr));

    return l_nodeName;
}

const DOMString SYSTEMUTIL_XML_Node_getNodeValue(SYSTEMUTIL_XML_Node_t nodeptr)
{
    const DOMString l_nodeValue;

    l_nodeValue = ixmlNode_getNodeValue(SETTYPE(IXML_Node *, nodeptr));

    return l_nodeValue;
}
SYSTEM_STATUS SYSTEMUTIL_XML_Node_setNodeValue(
                                  SYSTEMUTIL_XML_Node_t    nodeptr,
                                  const uint8_t            *newNodeValue)
{
    int l_status;

    l_status = ixmlNode_setNodeValue(SETTYPE(IXML_Node *, nodeptr),
                                     SETTYPE(const char *, newNodeValue));

    return Get_System_Status(l_status);
}

SYSTEMUTIL_XML_NODE_TYPE SYSTEMUTIL_XML_Node_getNodeType(
                                             SYSTEMUTIL_XML_Node_t nodeptr)
{
    unsigned short l_type;

    l_type = ixmlNode_getNodeType(SETTYPE(IXML_Node *, nodeptr));

    return (SYSTEMUTIL_XML_NODE_TYPE)(l_type);
}

SYSTEMUTIL_XML_Node_t SYSTEMUTIL_XML_Node_getParentNode(
                                          SYSTEMUTIL_XML_Node_t nodeptr)
{
    IXML_Node *l_parentNode;

    l_parentNode = ixmlNode_getParentNode(SETTYPE(IXML_Node *, nodeptr));

    return SETTYPE(SYSTEMUTIL_XML_Node_t, l_parentNode);
}

SYSTEMUTIL_XML_NodeList_t SYSTEMUTIL_XML_Node_getChildNodes(
                                              SYSTEMUTIL_XML_Node_t nodeptr)
{
    IXML_NodeList *l_childNodes;

    l_childNodes = ixmlNode_getChildNodes(SETTYPE(IXML_Node *, nodeptr));

    return SETTYPE(SYSTEMUTIL_XML_NodeList_t, l_childNodes);
}

SYSTEMUTIL_XML_Node_t SYSTEMUTIL_XML_Node_getFirstChild(
                                          SYSTEMUTIL_XML_Node_t nodeptr)
{
    IXML_Node   *l_firstChild;

    l_firstChild = ixmlNode_getFirstChild(SETTYPE(IXML_Node *, nodeptr));

    return SETTYPE(SYSTEMUTIL_XML_Node_t, l_firstChild);
}

SYSTEMUTIL_XML_Node_t SYSTEMUTIL_XML_Node_getLastChild(
                                          SYSTEMUTIL_XML_Node_t nodeptr)
{
    IXML_Node *l_lastChild;

    l_lastChild = ixmlNode_getLastChild(SETTYPE(IXML_Node *, nodeptr));

    return SETTYPE(SYSTEMUTIL_XML_Node_t, l_lastChild);
}

SYSTEMUTIL_XML_Node_t SYSTEMUTIL_XML_Node_getPreviousSibling(
                                          SYSTEMUTIL_XML_Node_t nodeptr)
{
    IXML_Node *l_previousSibling;

    l_previousSibling = ixmlNode_getPreviousSibling(
                                 SETTYPE(IXML_Node *, nodeptr));

    return SETTYPE(SYSTEMUTIL_XML_Node_t, l_previousSibling);
}

SYSTEMUTIL_XML_Node_t SYSTEMUTIL_XML_Node_getNextSibling(
                                          SYSTEMUTIL_XML_Node_t nodeptr)
{
    IXML_Node *l_nextSibling;

    l_nextSibling = ixmlNode_getNextSibling(SETTYPE(IXML_Node *, nodeptr));

    return SETTYPE(SYSTEMUTIL_XML_Node_t, l_nextSibling);
}

SYSTEMUTIL_XML_NamedNodeMap_t SYSTEMUTIL_XML_Node_getAttributes(
                                                  SYSTEMUTIL_XML_Node_t nodeptr)
{
    IXML_NamedNodeMap *l_attributes;

    l_attributes = ixmlNode_getAttributes(SETTYPE(IXML_Node *, nodeptr));

    return SETTYPE(SYSTEMUTIL_XML_NamedNodeMap_t, l_attributes);
}

SYSTEMUTIL_XML_Document_t SYSTEMUTIL_XML_Node_getOwnerDocument(
                                              SYSTEMUTIL_XML_Node_t nodeptr)
{
    IXML_Document *l_document;

    l_document = ixmlNode_getOwnerDocument(SETTYPE(IXML_Node *, nodeptr));

    return SETTYPE(SYSTEMUTIL_XML_Document_t, l_document);
}

const DOMString SYSTEMUTIL_XML_Node_getNamespaceURI(
                                    SYSTEMUTIL_XML_Node_t nodeptr)
{
    const DOMString  l_uri;

    l_uri = ixmlNode_getNamespaceURI(SETTYPE(IXML_Node *, nodeptr));

    return l_uri;
}

const DOMString SYSTEMUTIL_XML_Node_getPrefix(SYSTEMUTIL_XML_Node_t nodeptr)
{
    const DOMString  l_prefix;

    l_prefix = ixmlNode_getPrefix(SETTYPE(IXML_Node *, nodeptr));

    return l_prefix;
}

const DOMString SYSTEMUTIL_XML_Node_getLocalName(SYSTEMUTIL_XML_Node_t nodeptr)
{
    const DOMString  l_localName;

    l_localName = ixmlNode_getLocalName(SETTYPE(IXML_Node *, nodeptr));

    return l_localName;
}

SYSTEM_STATUS SYSTEMUTIL_XML_Node_insertBefore(SYSTEMUTIL_XML_Node_t nodeptr,
                                               SYSTEMUTIL_XML_Node_t newChild,
                                               SYSTEMUTIL_XML_Node_t refChild)
{
    int l_status;

    l_status = ixmlNode_insertBefore(SETTYPE(IXML_Node *, nodeptr),
                                     SETTYPE(IXML_Node *, newChild),
                                     SETTYPE(IXML_Node *, refChild));

    return Get_System_Status(l_status);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Node_replaceChild(
                                  SYSTEMUTIL_XML_Node_t nodeptr,
                                  SYSTEMUTIL_XML_Node_t newChild,
                                  SYSTEMUTIL_XML_Node_t oldChild,
                                  SYSTEMUTIL_XML_Node_t *returnNode)
{
    int l_status;

    l_status = ixmlNode_replaceChild(SETTYPE(IXML_Node *, nodeptr),
                                     SETTYPE(IXML_Node *, newChild),
                                     SETTYPE(IXML_Node *, oldChild),
                                     SETTYPE(IXML_Node **, returnNode));

    return Get_System_Status(l_status);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Node_removeChild(
                                  SYSTEMUTIL_XML_Node_t nodeptr,
                                  SYSTEMUTIL_XML_Node_t oldChild,
                                  SYSTEMUTIL_XML_Node_t *returnNode)
{
    int l_status;

    l_status = ixmlNode_removeChild(SETTYPE(IXML_Node *, nodeptr),
                                    SETTYPE(IXML_Node *, oldChild),
                                    SETTYPE(IXML_Node **, returnNode));

    return Get_System_Status(l_status);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Node_appendChild(SYSTEMUTIL_XML_Node_t nodeptr,
                                              SYSTEMUTIL_XML_Node_t newChild)
{
    int l_status;

    l_status = ixmlNode_appendChild(SETTYPE(IXML_Node *, nodeptr),
                                    SETTYPE(IXML_Node *, newChild));

    return Get_System_Status(l_status);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Node_hasChildNodes(SYSTEMUTIL_XML_Node_t nodeptr,
                                                bool                  *haschild)
{
    SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;

    if (NULL != haschild)
    {
        *haschild = (bool)ixmlNode_hasChildNodes(SETTYPE(IXML_Node *, nodeptr));
        l_status = SYSTEMUTIL_STATUS_OK;
    }

    return l_status;
}

SYSTEMUTIL_XML_Node_t SYSTEMUTIL_XML_Node_cloneNode(
                                          SYSTEMUTIL_XML_Node_t  nodeptr,
                                          bool                   deep,
                                          SYSTEMUTIL_CTX_Context ctx)
{
    IXML_Node *l_nodePtr;

    UNUSED(ctx);
    l_nodePtr = ixmlNode_cloneNode(SETTYPE(IXML_Node *, nodeptr),
                                   (BOOL)deep);

    return SETTYPE(SYSTEMUTIL_XML_Node_t, l_nodePtr);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Node_hasAttributes(
                                  SYSTEMUTIL_XML_Node_t nodeptr,
                                  bool                  *has_attribute)
{

    SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;

    if (NULL != has_attribute)
    {
        *has_attribute = (bool)ixmlNode_hasAttributes(
                                        SETTYPE(IXML_Node *, nodeptr));
        l_status = SYSTEMUTIL_STATUS_OK;
    }

    return l_status;
}

void SYSTEMUTIL_XML_Node_free(SYSTEMUTIL_XML_Node_t nodeptr)
{
    ixmlNode_free(SETTYPE(IXML_Node *, nodeptr));

}

void SYSTEMUTIL_XML_Attr_free(SYSTEMUTIL_XML_Attr_t attrNode)
{
    ixmlAttr_free(SETTYPE(IXML_Attr *, attrNode));

}

void SYSTEMUTIL_XML_CDATASection_init(SYSTEMUTIL_XML_CDATASection_t nodeptr)
{
    ixmlCDATASection_init(SETTYPE(IXML_CDATASection *, nodeptr));

}

void SYSTEMUTIL_XML_CDATASection_free(SYSTEMUTIL_XML_CDATASection_t nodeptr)
{
    ixmlCDATASection_free(SETTYPE(IXML_CDATASection *, nodeptr));

}

void SYSTEMUTIL_XML_Document_init(SYSTEMUTIL_XML_Document_t doc)
{
    ixmlDocument_init(SETTYPE(IXML_Document *, doc));

}

SYSTEM_STATUS SYSTEMUTIL_XML_Document_createDocument(
                                      SYSTEMUTIL_XML_Document_t *doc,
                                      SYSTEMUTIL_CTX_Context    ctx)
{
    int  l_status;

    UNUSED(ctx);
    l_status = ixmlDocument_createDocumentEx(SETTYPE(IXML_Document **, doc));

    return Get_System_Status(l_status);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Document_createElement(
                                      SYSTEMUTIL_XML_Document_t doc,
                                      const DOMString tagName,
                                      SYSTEMUTIL_XML_Element_t *rtElement)
{
    int l_status;

    l_status = ixmlDocument_createElementEx(
                            SETTYPE(IXML_Document *, doc),
                            tagName,
                            SETTYPE(IXML_Element **, rtElement));

    return Get_System_Status(l_status);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Document_createTextNode(
                                      SYSTEMUTIL_XML_Document_t doc,
                                      const DOMString           data,
                                      SYSTEMUTIL_XML_Node_t     *textNode)
{
    int l_status;

    l_status = ixmlDocument_createTextNodeEx(SETTYPE(IXML_Document *, doc),
                                             data,
                                             SETTYPE(IXML_Node **, textNode));

    return Get_System_Status(l_status);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Document_createCDATASection(
                                      SYSTEMUTIL_XML_Document_t     doc,
                                      const DOMString               data,
                                      SYSTEMUTIL_XML_CDATASection_t *cdNode)
{
    int l_status;

    l_status = ixmlDocument_createCDATASectionEx(
                            SETTYPE(IXML_Document *, doc),
                            data,
                            SETTYPE(IXML_CDATASection **, cdNode));

    return Get_System_Status(l_status);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Document_createAttribute(
                                      SYSTEMUTIL_XML_Document_t doc,
                                      const uint8_t             *name,
                                      SYSTEMUTIL_XML_Attr_t     *attrNode)
{
    int l_status;

    l_status = ixmlDocument_createAttributeEx(SETTYPE(IXML_Document *, doc),
                                              SETTYPE(const char *, name),
                                              SETTYPE(IXML_Attr **, attrNode));

    return Get_System_Status(l_status);
}

SYSTEMUTIL_XML_NodeList_t SYSTEMUTIL_XML_Document_getElementsByTagName(
                                         SYSTEMUTIL_XML_Document_t doc,
                                         const DOMString           tagName)
{
    IXML_NodeList *l_elements;

    l_elements = ixmlDocument_getElementsByTagName(
                              SETTYPE(IXML_Document *, doc),
                              tagName);

    return SETTYPE(SYSTEMUTIL_XML_NodeList_t, l_elements);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Document_createElementNS(
                                      SYSTEMUTIL_XML_Document_t doc,
                                      const DOMString           namespaceURI,
                                      const DOMString           qualifiedName,
                                      SYSTEMUTIL_XML_Element_t  *rtElement)
{
    int l_status;

    l_status = ixmlDocument_createElementNSEx(
                            SETTYPE(IXML_Document *, doc),
                            namespaceURI,
                            qualifiedName,
                            SETTYPE(IXML_Element **, rtElement));

    return Get_System_Status(l_status);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Document_createAttributeNS(
                                      SYSTEMUTIL_XML_Document_t doc,
                                      const DOMString           namespaceURI,
                                      const DOMString           qualifiedName,
                                      SYSTEMUTIL_XML_Attr_t     *attrNode)
{
    int l_status;

    l_status = ixmlDocument_createAttributeNSEx(
                            SETTYPE(IXML_Document *, doc),
                            namespaceURI,
                            qualifiedName,
                            SETTYPE(IXML_Attr **, attrNode));

    return Get_System_Status(l_status);
}

SYSTEMUTIL_XML_NodeList_t SYSTEMUTIL_XML_Document_getElementsByTagNameNS(
                                         SYSTEMUTIL_XML_Document_t doc,
                                         const DOMString           namespaceURI,
                                         const DOMString           localName)
{
    IXML_NodeList *l_elements;


    l_elements = ixmlDocument_getElementsByTagNameNS(
                              SETTYPE(IXML_Document *, doc),
                              namespaceURI,
                              localName);

    return SETTYPE(SYSTEMUTIL_XML_NodeList_t, l_elements);
}

SYSTEMUTIL_XML_Element_t SYSTEMUTIL_XML_Document_getElementById(
                                        SYSTEMUTIL_XML_Document_t doc,
                                        const DOMString           tagName)
{
    IXML_Element *l_element;

    l_element = ixmlDocument_getElementById(SETTYPE(IXML_Document *, doc),
                                            tagName);

    return SETTYPE(SYSTEMUTIL_XML_Element_t, l_element);
}

void SYSTEMUTIL_XML_Document_free(SYSTEMUTIL_XML_Document_t doc)
{
    ixmlDocument_free(SETTYPE(IXML_Document *, doc));

}

SYSTEM_STATUS SYSTEMUTIL_XML_Document_importNode(
                                      SYSTEMUTIL_XML_Document_t doc,
                                      SYSTEMUTIL_XML_Node_t     importNode,
                                      bool                      deep,
                                      SYSTEMUTIL_XML_Node_t     *rtNode)
{
    int l_status;

    l_status = ixmlDocument_importNode(SETTYPE(IXML_Document *, doc),
                                       SETTYPE(IXML_Node *, importNode),
                                       (BOOL)deep,
                                       SETTYPE(IXML_Node **, rtNode));

    return Get_System_Status(l_status);
}

void SYSTEMUTIL_XML_Element_init(SYSTEMUTIL_XML_Element_t element)
{
    ixmlElement_init(SETTYPE(IXML_Element *, element));

}

const DOMString SYSTEMUTIL_XML_Element_getTagName(
                                       SYSTEMUTIL_XML_Element_t element)
{
    const DOMString  l_TagName;

    l_TagName = ixmlElement_getTagName(SETTYPE(IXML_Element *, element));

    return l_TagName;
}

const DOMString SYSTEMUTIL_XML_Element_getAttribute(
                                       SYSTEMUTIL_XML_Element_t element,
                                       const DOMString          name)
{
    const DOMString  l_attribute;

    l_attribute = ixmlElement_getAttribute(SETTYPE(IXML_Element *, element),
                                           name);

    return l_attribute;
}

SYSTEM_STATUS SYSTEMUTIL_XML_Element_setAttribute(
                                     SYSTEMUTIL_XML_Element_t element,
                                     const DOMString          name,
                                     const DOMString          value)
{
    int l_status;

    l_status = ixmlElement_setAttribute(SETTYPE(IXML_Element *, element),
                                        name,
                                        value);

    return Get_System_Status(l_status);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Element_removeAttribute(
                                     SYSTEMUTIL_XML_Element_t element,
                                     const DOMString          name)
{
    int  l_status;

    l_status = ixmlElement_removeAttribute(SETTYPE(IXML_Element *, element),
                                           name);

    return Get_System_Status(l_status);
}

SYSTEMUTIL_XML_Attr_t SYSTEMUTIL_XML_Element_getAttributeNode(
                                             SYSTEMUTIL_XML_Element_t element,
                                             const DOMString          name)
{
    IXML_Attr *l_attribute;

    l_attribute = ixmlElement_getAttributeNode(SETTYPE(IXML_Element *, element),
                                               name);

    return SETTYPE(SYSTEMUTIL_XML_Attr_t, l_attribute);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Element_setAttributeNode(
                                     SYSTEMUTIL_XML_Element_t element,
                                     SYSTEMUTIL_XML_Attr_t    newAttr,
                                     SYSTEMUTIL_XML_Attr_t    *rtAttr)
{
    int l_status;

    l_status = ixmlElement_setAttributeNode(
                           SETTYPE(IXML_Element *, element),
                           SETTYPE(IXML_Attr *, newAttr),
                           SETTYPE(IXML_Attr **, rtAttr));

    return Get_System_Status(l_status);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Element_removeAttributeNode(
                                     SYSTEMUTIL_XML_Element_t element,
                                     SYSTEMUTIL_XML_Attr_t    oldAttr,
                                     SYSTEMUTIL_XML_Attr_t    *rtAttr)
{
    int l_status;

    l_status = ixmlElement_removeAttributeNode(
                           SETTYPE(IXML_Element *, element),
                           SETTYPE(IXML_Attr *, oldAttr),
                           SETTYPE(IXML_Attr **, rtAttr));

    return Get_System_Status(l_status);
}

SYSTEMUTIL_XML_NodeList_t SYSTEMUTIL_XML_Element_getElementsByTagName(
                                         SYSTEMUTIL_XML_Element_t element,
                                         const DOMString          tagName)
{
    IXML_NodeList *l_elements;

    l_elements = ixmlElement_getElementsByTagName(
                             SETTYPE(IXML_Element *, element),
                             tagName);

    return SETTYPE(SYSTEMUTIL_XML_NodeList_t, l_elements);
}

const DOMString SYSTEMUTIL_XML_Element_getAttributeNS(
                                       SYSTEMUTIL_XML_Element_t element,
                                       const DOMString          namespaceURI,
                                       const DOMString          localname)
{
    const DOMString l_attribute;

    l_attribute = ixmlElement_getAttributeNS(
                              SETTYPE(IXML_Element *, element),
                              namespaceURI,
                              localname);

    return l_attribute;
}

SYSTEM_STATUS SYSTEMUTIL_XML_Element_setAttributeNS(
                                     SYSTEMUTIL_XML_Element_t element,
                                     const DOMString          namespaceURI,
                                     const DOMString          qualifiedName,
                                     const DOMString          value)
{
    int l_status;

    l_status = ixmlElement_setAttributeNS(
                           SETTYPE(IXML_Element *, element),
                           namespaceURI,
                           qualifiedName,
                           value);

    return Get_System_Status(l_status);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Element_removeAttributeNS(
                                     SYSTEMUTIL_XML_Element_t element,
                                     const DOMString          namespaceURI,
                                     const DOMString          localName)
{
    int l_status;

    l_status = ixmlElement_removeAttributeNS(
                           SETTYPE(IXML_Element *, element),
                           namespaceURI,
                           localName);

    return Get_System_Status(l_status);
}

SYSTEMUTIL_XML_Attr_t SYSTEMUTIL_XML_Element_getAttributeNodeNS(
                                     SYSTEMUTIL_XML_Element_t element,
                                     const DOMString          namespaceURI,
                                     const DOMString          localName)
{
    IXML_Attr *l_attribute;

    l_attribute = ixmlElement_getAttributeNodeNS(
                              SETTYPE(IXML_Element *, element),
                              namespaceURI,
                              localName);

    return SETTYPE(SYSTEMUTIL_XML_Attr_t, l_attribute);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Element_setAttributeNodeNS(
                                     SYSTEMUTIL_XML_Element_t element,
                                     SYSTEMUTIL_XML_Attr_t    newAttr,
                                     SYSTEMUTIL_XML_Attr_t    *rcAttr)
{
    int l_status;
    l_status = ixmlElement_setAttributeNodeNS(
                           SETTYPE(IXML_Element *, element),
                           SETTYPE(IXML_Attr *, newAttr),
                           SETTYPE(IXML_Attr **, rcAttr));

    return Get_System_Status(l_status);
}

SYSTEMUTIL_XML_NodeList_t SYSTEMUTIL_XML_Element_getElementsByTagNameNS(
                                         SYSTEMUTIL_XML_Element_t element,
                                         const DOMString          namespaceURI,
                                         const DOMString          localName)
{
    IXML_NodeList *l_elements;

    l_elements = ixmlElement_getElementsByTagNameNS(
                             SETTYPE(IXML_Element *, element),
                             namespaceURI,
                             localName);

    return SETTYPE(SYSTEMUTIL_XML_NodeList_t, l_elements);
}

SYSTEM_STATUS SYSTEMUTIL_XML_Element_hasAttribute(
                                     SYSTEMUTIL_XML_Element_t element,
                                     const DOMString          name,
                                     bool                     *has_attribute)
{

    SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;

    if (NULL != has_attribute)
    {
        *has_attribute = (bool)ixmlElement_hasAttribute(
                                           SETTYPE(IXML_Element *, element),
                                           name);

        l_status = SYSTEMUTIL_STATUS_OK;
    }

    return l_status;
}

SYSTEM_STATUS SYSTEMUTIL_XML_Element_hasAttributeNS(
                                     SYSTEMUTIL_XML_Element_t element,
                                     const DOMString          namespaceURI,
                                     const DOMString          localName,
                                     bool                     *has_attributeNS)
{

    SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;

    if (NULL != has_attributeNS)
    {
        *has_attributeNS = (bool)ixmlElement_hasAttributeNS(
                                 SETTYPE(IXML_Element *, element),
                                 namespaceURI,
                                 localName);

        l_status = SYSTEMUTIL_STATUS_OK;
    }


    return l_status;
}

void SYSTEMUTIL_XML_Element_free(SYSTEMUTIL_XML_Element_t element)
{
    ixmlElement_free(SETTYPE(IXML_Element *, element));

}

uint32_t SYSTEMUTIL_XML_NamedNodeMap_getLength(
                                     SYSTEMUTIL_XML_NamedNodeMap_t nnMap)
{
    unsigned long l_length;

    l_length = ixmlNamedNodeMap_getLength(SETTYPE(IXML_NamedNodeMap *, nnMap));

    return (uint32_t)l_length;
}

SYSTEMUTIL_XML_Node_t SYSTEMUTIL_XML_NamedNodeMap_getNamedItem(
                                     SYSTEMUTIL_XML_NamedNodeMap_t nnMap,
                                     const DOMString               name)
{
    IXML_Node *l_node;

    l_node = ixmlNamedNodeMap_getNamedItem(SETTYPE(IXML_NamedNodeMap *, nnMap),
                                           name);

    return SETTYPE(SYSTEMUTIL_XML_Node_t, l_node);
}

SYSTEMUTIL_XML_Node_t SYSTEMUTIL_XML_NamedNodeMap_setNamedItem(
                                     SYSTEMUTIL_XML_NamedNodeMap_t nnMap,
                                     SYSTEMUTIL_XML_Node_t         arg)
{
    /* This function is just a placeholder function. */
    NOT_MODIFIED(nnMap);
    NOT_MODIFIED(arg);
    return SETTYPE(SYSTEMUTIL_XML_Node_t, NULL);
}

SYSTEMUTIL_XML_Node_t SYSTEMUTIL_XML_NamedNodeMap_removeNamedItem(
                                     SYSTEMUTIL_XML_NamedNodeMap_t nnMap,
                                     const DOMString               name)
{

    /* This function is just a placeholder function. */
    NOT_MODIFIED(nnMap);
    return SETTYPE(SYSTEMUTIL_XML_Node_t, NULL);
}

SYSTEMUTIL_XML_Node_t SYSTEMUTIL_XML_NamedNodeMap_item(
                                     SYSTEMUTIL_XML_NamedNodeMap_t nnMap,
                                     uint32_t                      idx)
{
    IXML_Node *l_node;

    l_node = ixmlNamedNodeMap_item(SETTYPE(IXML_NamedNodeMap *, nnMap),
                                   idx);

    return SETTYPE(SYSTEMUTIL_XML_Node_t, l_node);
}

SYSTEMUTIL_XML_Node_t SYSTEMUTIL_XML_NamedNodeMap_getNamedItemNS(
                                 SYSTEMUTIL_XML_NamedNodeMap_t nnMap,
                                 const DOMString               * namespaceURI,
                                 const DOMString               localName)
{
    /* This function is just a placeholder function. */
    NOT_MODIFIED(nnMap);
    NOT_MODIFIED(namespaceURI);
    return SETTYPE(SYSTEMUTIL_XML_Node_t, NULL);
}

SYSTEMUTIL_XML_Node_t SYSTEMUTIL_XML_NamedNodeMap_setNamedItemNS(
                                     SYSTEMUTIL_XML_NamedNodeMap_t nnMap,
                                     SYSTEMUTIL_XML_Node_t         arg)
{
    /* This function is just a placeholder function. */
    NOT_MODIFIED(nnMap);
    NOT_MODIFIED(arg);
    return SETTYPE(SYSTEMUTIL_XML_Node_t, NULL);
}

SYSTEMUTIL_XML_Node_t SYSTEMUTIL_XML_NamedNodeMap_removeNamedItemNS(
                                     SYSTEMUTIL_XML_NamedNodeMap_t nnMap,
                                     const DOMString               namespaceURI,
                                     const DOMString               localName)
{
    /* This function is just a placeholder function. */
    NOT_MODIFIED(nnMap);
    return SETTYPE(SYSTEMUTIL_XML_Node_t, NULL);
}

void SYSTEMUTIL_XML_NamedNodeMap_free(SYSTEMUTIL_XML_NamedNodeMap_t nnMap)
{
    ixmlNamedNodeMap_free(SETTYPE(IXML_NamedNodeMap *, nnMap));

}

SYSTEMUTIL_XML_Node_t SYSTEMUTIL_XML_NodeList_item(
                                              SYSTEMUTIL_XML_NodeList_t nList,
                                              uint32_t                  idx)
{
    IXML_Node *l_node;

    l_node = ixmlNodeList_item(SETTYPE(IXML_NodeList *, nList),
                               idx);

    return SETTYPE(SYSTEMUTIL_XML_Node_t, l_node);
}

uint32_t SYSTEMUTIL_XML_NodeList_length(SYSTEMUTIL_XML_NodeList_t nList)
{
    unsigned long l_length;

    l_length = ixmlNodeList_length(SETTYPE(IXML_NodeList *, nList));

    return (uint32_t)l_length;
}

void SYSTEMUTIL_XML_NodeList_free(SYSTEMUTIL_XML_NodeList_t nList)
{
    ixmlNodeList_free(SETTYPE(IXML_NodeList *, nList));

}

DOMString SYSTEMUTIL_XML_PrintDocument(SYSTEMUTIL_XML_Document_t doc)
{
    DOMString l_document;

    l_document = ixmlPrintDocument(SETTYPE(IXML_Document *, doc));

    return l_document;
}

DOMString SYSTEMUTIL_XML_PrintNode(SYSTEMUTIL_XML_Node_t node)
{
    DOMString l_node;

    l_node = ixmlPrintNode(SETTYPE(IXML_Node *, node));

    return l_node;
}

DOMString SYSTEMUTIL_XML_DocumenttoString(SYSTEMUTIL_XML_Document_t doc,
                                          SYSTEMUTIL_CTX_Context    ctx)
{
    DOMString l_doctostring;

    UNUSED(ctx);
    l_doctostring = ixmlDocumenttoString(SETTYPE(IXML_Document *, doc));

    return l_doctostring;
}

SYSTEM_STATUS SYSTEMUTIL_XML_DocumenttoStringInBuffer(
                                            SYSTEMUTIL_XML_Document_t doc,
                                            char* buffer, uint32_t buffer_size)
{
    SYSTEM_STATUS status;
    int ixml_error;

    ixml_error = ixmlDocumentToStringFixedBuffer(SETTYPE(IXML_Document *, doc),
                                                 buffer, (size_t)buffer_size);

    status = Get_System_Status(ixml_error);

    if (status != SYSTEMUTIL_STATUS_OK)
    {
        status = SYSTEMUTIL_STATUS_FAILED;
    }

    return status;
}

DOMString SYSTEMUTIL_XML_NodetoString(SYSTEMUTIL_XML_Node_t  doc,
                                      SYSTEMUTIL_CTX_Context ctx)
{
    DOMString l_nodetoString;

    UNUSED(ctx);
    l_nodetoString = ixmlNodetoString(SETTYPE(IXML_Node *, doc));

    return l_nodetoString;
}

void SYSTEMUTIL_XML_RelaxParser(char errorChar)
{
    ixmlRelaxParser(errorChar);

}

SYSTEM_STATUS SYSTEMUTIL_XML_ParseBuffer(const uint8_t             *buffer,
                                         SYSTEMUTIL_XML_Document_t *doc,
                                         SYSTEMUTIL_CTX_Context    ctx)
{
    int l_status;

    UNUSED(ctx);
    l_status = ixmlParseBufferEx(SETTYPE(const char *, buffer),
                                 SETTYPE(IXML_Document **, doc));

    return Get_System_Status(l_status);
}

SYSTEM_STATUS SYSTEMUTIL_XML_LoadDocument(const uint8_t             *xmlFile,
                                          SYSTEMUTIL_XML_Document_t *doc,
                                          SYSTEMUTIL_CTX_Context    ctx)
{
    int l_status;

    UNUSED(ctx);

    l_status = ixmlLoadDocumentEx(SETTYPE(const char *, xmlFile),
                                  SETTYPE(IXML_Document **, doc));

    return Get_System_Status(l_status);
}

DOMString SYSTEMUTIL_XML_CloneDOMString(const DOMString        src,
                                        SYSTEMUTIL_CTX_Context ctx)
{
    DOMString l_clonedString;

    UNUSED(ctx);
    l_clonedString = ixmlCloneDOMString(src);

    return l_clonedString;
}

void SYSTEMUTIL_XML_FreeDOMString(DOMString              buf,
                                  SYSTEMUTIL_CTX_Context ctx)
{
    UNUSED(ctx);
    ixmlFreeDOMString(buf);

}

int MOCK_SYSUTIL_ToIXMLDoc(SYSTEMUTIL_XML_Document_t sys_doc,
                           IXML_Document             **xml_doc)
{
    int l_status = 1;

    UNUSED(xml_doc);

    if (NULL != sys_doc)
    {
        /* For now we are performing simple cast between the document types,
         * in future we will have to per form conversion properly.
         */
        *xml_doc = SETTYPE(IXML_Document *, sys_doc);
        l_status = 0;
    }

    return l_status;
}

int MOCK_SYSUTIL_IXMLToSysDoc(IXML_Document             *ixml_doc,
                              SYSTEMUTIL_XML_Document_t *sysutil_doc)
{
    int l_status = 1;

    if (NULL != ixml_doc)
    {
        /* For now we are performing simple cast between the document types,
         * in future we will have to per form conversion properly.
         */
        *sysutil_doc = SETTYPE(SYSTEMUTIL_XML_Document_t, ixml_doc);
        l_status = 0;
    }

    return l_status;
}

