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
 * File :        ums_ixml.c
 * Description :
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemutil_xml.h"
#include "systemutil_thread.h"
#include "systemutil_ctx.h"
#include "ums_common_priv.h"
#include "ums_mem.h"
#include "ums_ixml.h"
#include "ums_common.h"
#include "ums_context.h"
#include "ums_cfg.h"
#include "ustring.h"

#if defined(UMS_PRJ_USE_CDS) && defined(UMS_PRJ_USE_SRS)
#define NUM_PRINT_BUFFERS 2
#else
#define NUM_PRINT_BUFFERS 1
#endif

struct print_buffer
{
    UMS_String buffer;
    bool available;
};

static struct print_buffer f_ums_print_buffers[NUM_PRINT_BUFFERS];

/* Multiple threads may call to get and release print buffers simultaneously */
static SYSTEMUTIL_THR_Mutex_t f_ums_print_buffer_mtx
    = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/** Copy of common context */
static SYSTEMUTIL_CTX_Context f_ctx = NULL;

SYSTEM_STATUS UMS_IXML_Init(void)
{
    SYSTEM_STATUS status;
    SYSTEM_STATUS sys_status;
    UMS_DECLARE_FN();

    /* Get context. */
    status = UMS_ctxGet(&f_ctx);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_ERROR(("Failed to get context for ums_ixml (0x%08x)", status));
    }
    else
    {
        /* Initialise sysutil_xml. */
        sys_status = SYSTEMUTIL_XML_Init();
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            UMS_LOG_ERROR(("Failed to initialise sysutil_xml (0x%08x)",
                          sys_status));

            /* Release context. */
            UMS_ctxRelease();
            f_ctx = NULL;
            status = UMS_STATUS_FAILED;
        }
        else
        {
            int i;

            for (i = 0; i < NUM_PRINT_BUFFERS; i++)
            {
                size_t buffer_size =
                    UMS_GetConfiguration()->common_options.resp_xml_parse_buffer_size;

                f_ums_print_buffers[i].buffer
                    = UMS_SV_alloc(buffer_size);
                f_ums_print_buffers[i].available = true;

                if (f_ums_print_buffers[i].buffer == NULL)
                {
                    UMS_LOG_ERROR(("Failed to allocate XML print buffers"));

                    /* Free buffers already allocated */
                    while (i > 0)
                    {
                        i--;
                        (void)UMS_SV_free(f_ums_print_buffers[i].buffer);
                    }

                    /* Terminate sysutil_xml */
                    (void)SYSTEMUTIL_XML_Term();

                    /* Release context */
                    UMS_ctxRelease();
                    f_ctx = NULL;

                    status = UMS_STATUS_FAILED;
                    break;
                }
            }
        }
    }

    return status;
}

SYSTEM_STATUS UMS_IXML_Term(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS sys_status;
    UMS_DECLARE_FN();

    /*
     * Perform cleanup in reverse order of initialisation.
     */

    if (f_ctx != NULL)
    {
        int i;

        for (i = 0; i < NUM_PRINT_BUFFERS; i++)
        {
            if (f_ums_print_buffers[i].buffer != NULL)
            {
                (void)UMS_SV_free(f_ums_print_buffers[i].buffer);
                f_ums_print_buffers[i].buffer = NULL;
            }
        }

        /* Terminate systemutil_xml. */
        sys_status = SYSTEMUTIL_XML_Term();
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            UMS_LOG_ERROR(("Failed to terminate sysutil_xml from ums_ixml (0x%08x)",
                          sys_status));
            status = UMS_STATUS_FAILED;
        }

        /* Always release context. */
        UMS_ctxRelease();
    }

    return status;
}


SYSTEMUTIL_XML_Element_t UMS_IXML_DocGetFirstElement(SYSTEMUTIL_XML_Document_t doc)
{
    SYSTEMUTIL_XML_Node_t top = NULL;

    top = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)doc);
    while (top != NULL)
    {
        if (SYSTEMUTIL_XML_Node_getNodeType(top) == eELEMENT_NODE)
        {
            break;
        }

        top = SYSTEMUTIL_XML_Node_getNextSibling(top);
    }

    return (SYSTEMUTIL_XML_Element_t)top;
}

/* This function is written to assume that it is being passed an XML
 * fragment of the single text node inside an element,
 * e.g. <element>Text</element>.
 */
const UMS_String UMS_IXML_GetChildTextNodeValue(SYSTEMUTIL_XML_Element_t parent)
{
    SYSTEMUTIL_XML_Node_t node = SYSTEMUTIL_XML_Node_getFirstChild(
                                                (SYSTEMUTIL_XML_Node_t)parent);
    const UMS_String string = NULL;

    if (node != NULL)
    {
        if (SYSTEMUTIL_XML_Node_getNodeType(node) == eTEXT_NODE)
        {
            string = SYSTEMUTIL_XML_Node_getNodeValue(node);
        }
    }

    return string;
}

/* This function returns the first matching node by qualified node
 * name under the supplied parent.
 */
SYSTEMUTIL_XML_Node_t UMS_IXML_NodeGetChildNode(SYSTEMUTIL_XML_Node_t nodeptr,
                             const UMS_String localname)
{
    SYSTEMUTIL_XML_Node_t test_node;

    test_node = SYSTEMUTIL_XML_Node_getFirstChild(nodeptr);

    while (test_node != NULL)
    {
        const UMS_String test_name = SYSTEMUTIL_XML_Node_getNodeName(test_node);

        if (test_name != NULL)
        {
            if (ustrcmp(test_name, localname) == 0)
            {
                break;
            }
        }

        test_node = SYSTEMUTIL_XML_Node_getNextSibling(test_node);
    }

    return test_node;
}

/* The following function assumes a node structure of the following sort:
 * <parent>
 *   <element_1>Text1</element_1>
 *   <element_2>Text2</element_2>
 *   <element_3>Text3</element_3>
 * </parent>
 */
const UMS_String UMS_IXML_NodeGetChildElementValue(SYSTEMUTIL_XML_Node_t nodeptr,
                                          const UMS_String name)
{
    SYSTEMUTIL_XML_Node_t node;
    const UMS_String value;

    value = NULL;
    node = UMS_IXML_NodeGetChildNode(nodeptr, name);

    if (node != NULL)
    {
        if (SYSTEMUTIL_XML_Node_getNodeType(node) == eELEMENT_NODE)
        {
            value = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);
        }
    }

    return value;
}

/* This function returns the first matching node by namespace and
 * local name under the supplied parent. If local name is undefined,
 * we fall back on qualified node name.
 */
SYSTEMUTIL_XML_Node_t UMS_IXML_NodeGetChildNodeNS(SYSTEMUTIL_XML_Node_t nodeptr,
                               const UMS_String namespaceURI,
                               const UMS_String localname)
{
    SYSTEMUTIL_XML_Node_t test_node;
    bool check_ns = true;

    if (ucstrcmp("*", namespaceURI) == 0)
    {
        check_ns = false;
    }

    test_node = SYSTEMUTIL_XML_Node_getFirstChild(nodeptr);

    while (test_node != NULL)
    {
        /* local name is not always set, so check that it is not NULL.
         * The parser will set local name and the namespaces
         * correctly. However, this will not happen if the XML tree is
         * created via the document interface.
         *
         * See ixmlDocument_createElementEx()
         */
        const UMS_String test_name = SYSTEMUTIL_XML_Node_getLocalName(test_node);

        if (test_name == NULL)
        {
            test_name = SYSTEMUTIL_XML_Node_getNodeName(test_node);
        }

        if (test_name != NULL)
        {
            if (ustrcmp(test_name, localname) == 0)
            {
                if (check_ns)
                {
                    const UMS_String test_ns;

                    test_ns = SYSTEMUTIL_XML_Node_getNamespaceURI(test_node);
                    if (test_ns != NULL)
                    {
                        if (ustrcmp(test_ns, namespaceURI) == 0)
                        {
                            break;
                        }
                    }
                }
                else
                {
                    break;
                }
            }
        }

        test_node = SYSTEMUTIL_XML_Node_getNextSibling(test_node);
    }

    return test_node;
}

/* The following function assumes a node structure of the following sort:
 *
 * <parent>
 *   <a:element_1>Text1</a:element_1>
 *   <b:element_2>Text2</b:element_2>
 *   <c:element_3>Text3</c:element_3>
 * </parent>
 */
const UMS_String UMS_IXML_NodeGetChildElementValueNS(SYSTEMUTIL_XML_Node_t nodeptr,
                                                     const UMS_String namespaceURI,
                                                     const UMS_String localname)
{
    SYSTEMUTIL_XML_Node_t node;
    const UMS_String value = NULL;

    node = UMS_IXML_NodeGetChildNodeNS(nodeptr, namespaceURI, localname);
    if (node != NULL)
    {
        if (SYSTEMUTIL_XML_Node_getNodeType(node) == eELEMENT_NODE)
        {
            value = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);
        }
    }

    return value;
}

/* This function appends a text node to an existing element node */
SYSTEM_STATUS UMS_IXML_AppendNewTextNode(SYSTEMUTIL_XML_Element_t parent_node,
                                         const UMS_String text)
{
    SYSTEMUTIL_XML_Text_t text_node;
    SYSTEMUTIL_XML_Document_t owner_document =
        SYSTEMUTIL_XML_Node_getOwnerDocument((SYSTEMUTIL_XML_Node_t)parent_node);

    SYSTEM_STATUS retval = SYSTEMUTIL_XML_Document_createTextNode(
                                          owner_document,
                                          text,
                                          (SYSTEMUTIL_XML_Node_t *)&text_node);

    if (SYSTEM_STATUS_IS_OK(retval))
    {
        retval = SYSTEMUTIL_XML_Node_appendChild(
                                     (SYSTEMUTIL_XML_Node_t)parent_node,
                                     (SYSTEMUTIL_XML_Node_t)text_node);

        if (!SYSTEM_STATUS_IS_OK(retval))
        {
            /* there is no dedicated text node free function */
            SYSTEMUTIL_XML_Node_free((SYSTEMUTIL_XML_Node_t)text_node);
        }
    }

    return retval;
}

/* The following function appends a new child element to an existing
 * parent node. */
SYSTEM_STATUS UMS_IXML_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_node,
                                             const UMS_String element_name,
                                             SYSTEMUTIL_XML_Element_t *new_element)
{
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;
    SYSTEMUTIL_XML_Document_t owner_document =
                                    SYSTEMUTIL_XML_Node_getOwnerDocument(parent_node);

    SYSTEM_STATUS retval = SYSTEMUTIL_XML_Document_createElement(owner_document,
                                              element_name,
                                              &new_element_node);

    if (SYSTEM_STATUS_IS_OK(retval))
    {
        retval = SYSTEMUTIL_XML_Node_appendChild(parent_node,
                                     (SYSTEMUTIL_XML_Node_t)new_element_node);

        if (!SYSTEM_STATUS_IS_OK(retval))
        {
            SYSTEMUTIL_XML_Element_free(new_element_node);
        }
    }

    if (SYSTEM_STATUS_IS_OK(retval) &&
        (new_element != NULL))
    {
        *new_element = new_element_node;
    }

    return retval;
}

/* This function appends a new child element with a given namespace, e.g.
 *
 * <p:element_name xmlns:p="http://mynamespace.com"/>
 * <element_name xmlns="http://mynamespace.com"/>
 */
SYSTEM_STATUS UMS_IXML_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_node,
                                          const UMS_String element_name,
                                          const UMS_String attr_ns_node_name,
                                          const UMS_String attr_ns_value,
                                          SYSTEMUTIL_XML_Element_t *new_element)
{
    SYSTEM_STATUS retval;
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;
    SYSTEMUTIL_XML_Document_t parent_doc;

    /* Get pointer to owner document of parent node. */
    parent_doc = SYSTEMUTIL_XML_Node_getOwnerDocument(parent_node);

    /* To fully populate the metadata in the XML DOM tree we should
     * explicitly set the namespace on each element and attribute. The
     * XML library does not require us to do this. However certain SSM
     * calls assume the metadata is present on the top level element.
     *
     * Therefore we set the namespace on the element here. Note that
     * we do not set the namespace on the namespace attribute, as in
     * the case where we are setting the default namespace there is no
     * namespace (and this would cause a segfault).
     */
    retval = SYSTEMUTIL_XML_Document_createElementNS(parent_doc,
                                                     attr_ns_value,
                                                     element_name,
                                                     &new_element_node);

    if (SYSTEM_STATUS_IS_OK(retval))
    {
        retval = SYSTEMUTIL_XML_Element_setAttribute(new_element_node,
                                                     attr_ns_node_name,
                                                     attr_ns_value);

        if (SYSTEM_STATUS_IS_OK(retval))
        {
            retval = SYSTEMUTIL_XML_Node_appendChild(parent_node,
                                (SYSTEMUTIL_XML_Node_t)new_element_node);

            if (SYSTEM_STATUS_IS_OK(retval) && (new_element != NULL))
            {
                *new_element = new_element_node;
            }
        }
    }

    if (!SYSTEM_STATUS_IS_OK(retval) &&
        (new_element_node != NULL))
    {
        SYSTEMUTIL_XML_Element_free(new_element_node);
    }

    return retval;
}

/* This function adds the following to an existing parent node:
 *
 * <element_name>text</element_name>
 */
SYSTEM_STATUS UMS_IXML_AppendChildElementAndTextNode(SYSTEMUTIL_XML_Node_t parent_node,
                                          const UMS_String element_name,
                                          const UMS_String text,
                                          SYSTEMUTIL_XML_Element_t *new_element)
{
    SYSTEMUTIL_XML_Element_t new_element_node;
    SYSTEM_STATUS retval = UMS_IXML_AppendNewChildElement(parent_node,
                                                          element_name,
                                                          &new_element_node);

    if ((SYSTEM_STATUS_IS_OK(retval)) &&
        (text != NULL))
    {
        retval = UMS_IXML_AppendNewTextNode(new_element_node, text);

        if (!SYSTEM_STATUS_IS_OK(retval))
        {
            SYSTEMUTIL_XML_Element_free(new_element_node);
        }
    }

    if ((SYSTEM_STATUS_IS_OK(retval)) &&
        (new_element != NULL))
    {
        *new_element = new_element_node;
    }

    return retval;
}

/* This function formats an unsigned integer to a string and adds the
 * following to an existing parent node:
 *
 * <element_name>12345</element_name>
 */
SYSTEM_STATUS UMS_IXML_AppendChildElementAndTextNodeUInt(SYSTEMUTIL_XML_Node_t parent_node,
                                          const UMS_String element_name,
                                          uint32_t val,
                                          SYSTEMUTIL_XML_Element_t *new_element)
{
    uint8_t buffer[STR_FORMATTED_UINT_STORAGE];

    (void)snprintf((char *)buffer, sizeof(buffer), "%u", val);

    return UMS_IXML_AppendChildElementAndTextNode(parent_node, element_name, buffer,
                                                  new_element);
}

/* This function formats an unsigned integer to a string and adds an
 * attribute to an existing element with the provided name.
 */
SYSTEM_STATUS UMS_IXML_ElementSetAttributeUInt(SYSTEMUTIL_XML_Element_t element,
                                               const UMS_String attr_name,
                                               uint32_t attr_val)
{
    SYSTEM_STATUS retval;
    uint8_t buffer[STR_FORMATTED_UINT_STORAGE];

    (void)snprintf((char *)buffer, sizeof(buffer), "%u", attr_val);

    retval = SYSTEMUTIL_XML_Element_setAttribute(element,
                                                 attr_name,
                                                 buffer);

    return retval;
}

uint8_t *UMS_IXML_GetOutputBuffer(uint32_t *size)
{
    int i;
    uint8_t *buf;

    UMS_DECLARE_FN();

    (void)SYSTEMUTIL_THR_MutexLock(&f_ums_print_buffer_mtx);

    for (i = 0; i < NUM_PRINT_BUFFERS; i++)
    {
        if (f_ums_print_buffers[i].available)
        {
            f_ums_print_buffers[i].available = false;
            break;
        }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_ums_print_buffer_mtx);

    if (i == NUM_PRINT_BUFFERS)
    {
        UMS_LOG_ERROR(("No free XML print buffers available"));
        buf = NULL;
    }
    else
    {
        buf = f_ums_print_buffers[i].buffer;

        if (size != NULL)
        {
            *size = UMS_GetConfiguration()->common_options.resp_xml_parse_buffer_size;
        }
    }

    return buf;
}

void UMS_IXML_ReleaseOutputBuffer(const uint8_t *buf)
{
    int i;

    UMS_DECLARE_FN();

    (void)SYSTEMUTIL_THR_MutexLock(&f_ums_print_buffer_mtx);

    for (i = 0; i < NUM_PRINT_BUFFERS; i++)
    {
        if (buf == f_ums_print_buffers[i].buffer)
        {
            f_ums_print_buffers[i].available = true;
            break;
        }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_ums_print_buffer_mtx);

    if (i == NUM_PRINT_BUFFERS)
    {
        UMS_LOG_ERROR(("XML print buffer not recognised - failed to release"));
    }
}

SYSTEM_STATUS UMS_IXML_DocumentToStringInBuffer(SYSTEMUTIL_XML_Document_t doc,
                                                uint8_t *buf)
{
    return SYSTEMUTIL_XML_DocumenttoStringInBuffer(doc,
                                                   (char *)buf,
                                                   (UMS_GetConfiguration()->common_options.resp_xml_parse_buffer_size));
}

/*==============================================================================
 *      Wrappers for SYSTEMUTIL_XML-APIS dealing with SYSTEMUTIL_CONTEXT.
 *==============================================================================
 * From UMS never call those functions of SYSTEMUTIL_XML that require context
 * pointer. Always use following wrapper functions.
 */

SYSTEM_STATUS UMS_IXML_CreateDocument(SYSTEMUTIL_XML_Document_t *doc)
{
    SYSTEM_STATUS status;

    UMS_DECLARE_FN();

    status = SYSTEMUTIL_XML_Document_createDocument(doc, f_ctx);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_ERROR(("SYSTEMUTIL_XML_Document_createDocument failed (0x%08x)",
                      status));
    }

    return status;
}

SYSTEM_STATUS UMS_IXML_ParseBuffer(const uint8_t             *buffer,
                                   SYSTEMUTIL_XML_Document_t *doc)
{
    SYSTEM_STATUS status;

    UMS_DECLARE_FN();

    status = SYSTEMUTIL_XML_ParseBuffer(buffer, doc, f_ctx);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_ERROR(("SYSTEMUTIL_XML_ParseBuffer failed (0x%08x)", status));
    }

    return status;
}

UMS_String UMS_IXML_NodeToString(SYSTEMUTIL_XML_Node_t nodeptr)
{
    return SYSTEMUTIL_XML_NodetoString(nodeptr, f_ctx);
}

UMS_String UMS_IXML_DocumentToString(SYSTEMUTIL_XML_Document_t doc)
{
    return SYSTEMUTIL_XML_DocumenttoString(doc, f_ctx);
}

void UMS_IXML_FreeUMS_String(UMS_String buf)
{
    SYSTEMUTIL_XML_FreeDOMString(buf, f_ctx);
}

SYSTEMUTIL_XML_Node_t UMS_IXML_CloneNode(SYSTEMUTIL_XML_Node_t nodeptr,
                                         bool                  deep)
{
    return SYSTEMUTIL_XML_Node_cloneNode(nodeptr, deep, f_ctx);
}

SYSTEM_STATUS UMS_IXML_LoadDocument(const char                *xmlFile,
                                    SYSTEMUTIL_XML_Document_t *doc)
{
    SYSTEM_STATUS status;

    UMS_DECLARE_FN();

    status = SYSTEMUTIL_XML_LoadDocument((const UMS_String)xmlFile, doc, f_ctx);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_ERROR(("UMS_IXML_LoadDocument failed (0x%08x)", status));
    }

    return status;
}

UMS_String UMS_IXML_CloneUMS_String(const UMS_String src)
{
    return SYSTEMUTIL_XML_CloneDOMString(src, f_ctx);
}

