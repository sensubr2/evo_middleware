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

#include "CUnit.h"

#include "ums_test.h"
#include "ums_ixml.h"
#include "systemutil_xml.h"
#include "ums_common.h"
#include "profile_cfg.h"
#include "ums.h"


/*
 * NOTE: This file is now test case for systemutil_xml.
 */

/* SHIM_BUILD_FIX: Defining a macro for casting to target type to avoid MISRA
 * warnings.
 */
#define SET_TYPE(a,b)   ((a)(void *)(b))


static int test_ixml_init(void)
{
    int rc = 1;

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if(SYSTEM_STATUS_IS_OK(UMS_Init(NULL)))
        {
            rc = 0;
        }
    }

    return rc;
}

static int test_ixml_term(void)
{
    int rc = 1;

    if(SYSTEM_STATUS_IS_OK(UMS_Term()))
    {
        rc = 0;
    }

    return rc;
}

static void test_doc_getFirstElement(void)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Element_t root = NULL;
    SYSTEMUTIL_XML_Element_t ele = NULL;
    SYSTEMUTIL_XML_Node_t text = NULL;
    SYSTEM_STATUS status;

    ele = UMS_IXML_DocGetFirstElement(NULL);
    CU_ASSERT_EQUAL(ele, NULL);

    status = UMS_IXML_CreateDocument(&doc);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "root"),
                                     &root);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);


    status = SYSTEMUTIL_XML_Document_createTextNode(doc,
                                 SET_TYPE(const DOMString,"text"),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t *,&text));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                 text);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    ele = UMS_IXML_DocGetFirstElement(doc);
    CU_ASSERT_EQUAL(ele, root);

    ele = UMS_IXML_DocGetFirstElement(SET_TYPE(SYSTEMUTIL_XML_Document_t, root));
    CU_ASSERT_EQUAL(ele, NULL);

    SYSTEMUTIL_XML_Document_free(doc);
}


static void test_getChildTextNodeValue(void)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Element_t root = NULL;
    SYSTEMUTIL_XML_Element_t child_ele = NULL;
    SYSTEMUTIL_XML_Element_t grandchild_ele = NULL;

    SYSTEMUTIL_XML_Node_t text = NULL;
    const UMS_String str;

    SYSTEM_STATUS status;


    str = UMS_IXML_GetChildTextNodeValue(NULL);
    CU_ASSERT_EQUAL(str, NULL);

    status = UMS_IXML_CreateDocument(&doc);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "root"),
                                     &root);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    str = UMS_IXML_GetChildTextNodeValue(root);
    CU_ASSERT_EQUAL(str, NULL);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "child ele"),
                                     &child_ele);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "grandchild ele"),
                                     &grandchild_ele);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                            SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele),
                            SET_TYPE(SYSTEMUTIL_XML_Node_t, grandchild_ele));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    str = UMS_IXML_GetChildTextNodeValue(child_ele);
    CU_ASSERT_EQUAL(str, NULL);

    status = SYSTEMUTIL_XML_Document_createTextNode(doc,
                                                    SET_TYPE(const DOMString, "abcde"),
                                                    SET_TYPE(SYSTEMUTIL_XML_Node_t *, &text));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                            SET_TYPE(SYSTEMUTIL_XML_Node_t, grandchild_ele),
                            text);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    str = UMS_IXML_GetChildTextNodeValue(grandchild_ele);

    CU_ASSERT_STRING_EQUAL(SET_TYPE(const char *, str), "abcde");

    SYSTEMUTIL_XML_Document_free(doc);

}


static void test_node_getChildNode(void)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Element_t root = NULL;
    SYSTEMUTIL_XML_Element_t child_ele = NULL;
    SYSTEMUTIL_XML_Node_t node = NULL;

    SYSTEM_STATUS status;

    node = UMS_IXML_NodeGetChildNode(NULL,
                                     SET_TYPE(const DOMString, "child ele"));
    CU_ASSERT_EQUAL(node, NULL);

    status = UMS_IXML_CreateDocument(&doc);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "root"),
                                     &root);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    node = UMS_IXML_NodeGetChildNode(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                     SET_TYPE(const UMS_String, "child ele"));
    CU_ASSERT_EQUAL(node, NULL);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "child ele"),
                                     &child_ele);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    node = UMS_IXML_NodeGetChildNode(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                     SET_TYPE(const UMS_String, "child ele"));
    CU_ASSERT_EQUAL(node, SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele));

    node = UMS_IXML_NodeGetChildNode(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                     SET_TYPE(const UMS_String, "ele"));
    CU_ASSERT_EQUAL(node, NULL);

    SYSTEMUTIL_XML_Document_free(doc);

}


static void test_node_getChildElementValue(void)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Element_t root = NULL;
    SYSTEMUTIL_XML_Element_t child_ele = NULL;
    SYSTEMUTIL_XML_Node_t text = NULL;
    const DOMString     str;

    SYSTEM_STATUS status;

    str = UMS_IXML_NodeGetChildElementValue(NULL, SET_TYPE(const UMS_String, "child ele"));
    CU_ASSERT_EQUAL(str, NULL);

    status = UMS_IXML_CreateDocument(&doc);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    str = UMS_IXML_NodeGetChildElementValue(SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                                            SET_TYPE(const UMS_String, "child ele"));
    CU_ASSERT_EQUAL(str, NULL);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "root"),
                                     &root);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "child ele"),
                                     &child_ele);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createTextNode(doc,
                                                    SET_TYPE(const DOMString, "abcde"),
                                                    SET_TYPE(SYSTEMUTIL_XML_Node_t *, &text));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele),
                                 text);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    str = UMS_IXML_NodeGetChildElementValue(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                            SET_TYPE(const UMS_String, "child ele"));
    CU_ASSERT_STRING_EQUAL(SET_TYPE(const char *, str), "abcde");

    str = UMS_IXML_NodeGetChildElementValue(SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele),
                                            SET_TYPE(const UMS_String, "#text"));
    CU_ASSERT_EQUAL(str, NULL);

    SYSTEMUTIL_XML_Document_free(doc);
}


static void test_node_getChildNodeNS(void)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Element_t root = NULL;
    SYSTEMUTIL_XML_Element_t child_ele1 = NULL;
    SYSTEMUTIL_XML_Element_t child_ele2 = NULL;
    SYSTEMUTIL_XML_Element_t grandchild_ele = NULL;

    SYSTEMUTIL_XML_Node_t node = NULL;

    SYSTEM_STATUS status;

    node = UMS_IXML_NodeGetChildNodeNS(NULL,
                                       SET_TYPE(const UMS_String, "b"),
                                       SET_TYPE(const UMS_String, "child"));
    CU_ASSERT_EQUAL(node, NULL);

    status = UMS_IXML_CreateDocument(&doc);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "root"),
                                     &root);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElementNS(
                                     doc,
                                     SET_TYPE(const DOMString, "a"),
                                     SET_TYPE(const DOMString, "a:child"),
                                     &child_ele1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele1));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElementNS(
                                     doc,
                                     SET_TYPE(const DOMString, "b"),
                                     SET_TYPE(const DOMString, "b:child"),
                                     &child_ele2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele2));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    node = UMS_IXML_NodeGetChildNodeNS(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                       SET_TYPE(const UMS_String, "b"),
                                       SET_TYPE(const UMS_String, "child"));
    CU_ASSERT_EQUAL(node, SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele2));

    node = UMS_IXML_NodeGetChildNodeNS(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                       SET_TYPE(const UMS_String, "*"),
                                       SET_TYPE(const UMS_String, "child"));
    CU_ASSERT_EQUAL(node, SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele1));

    node = UMS_IXML_NodeGetChildNodeNS(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                       SET_TYPE(const UMS_String, "z"),
                                       SET_TYPE(const UMS_String, "child"));
    CU_ASSERT_EQUAL(node, NULL);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "grandchild"),
                                     &grandchild_ele);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                            SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele1),
                            SET_TYPE(SYSTEMUTIL_XML_Node_t, grandchild_ele));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    node = UMS_IXML_NodeGetChildNodeNS(SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele1),
                                       SET_TYPE(const UMS_String, "*"),
                                       SET_TYPE(const UMS_String, "grandchild"));
    CU_ASSERT_EQUAL(node, SET_TYPE(SYSTEMUTIL_XML_Node_t, grandchild_ele));

    SYSTEMUTIL_XML_Document_free(doc);
}


static void test_node_getChildElementValueNS(void)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Element_t root = NULL;
    SYSTEMUTIL_XML_Element_t child_ele1 = NULL;
    SYSTEMUTIL_XML_Element_t child_ele2 = NULL;

    SYSTEMUTIL_XML_Node_t text = NULL;
    const UMS_String     str;

    SYSTEM_STATUS status;

    str = UMS_IXML_NodeGetChildElementValueNS(NULL,
                                              SET_TYPE(const UMS_String, "z"),
                                              SET_TYPE(const UMS_String, "child"));
    CU_ASSERT_EQUAL(str, NULL);

    status = UMS_IXML_CreateDocument(&doc);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "root"),
                                     &root);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElementNS(
                                     doc,
                                     SET_TYPE(const DOMString, "a"),
                                     SET_TYPE(const DOMString, "a:child"),
                                     &child_ele1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele1));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElementNS(
                                     doc,
                                     SET_TYPE(const DOMString, "b"),
                                     SET_TYPE(const DOMString, "b:child"),
                                     &child_ele2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele2));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createTextNode(doc,
                                                    SET_TYPE(const DOMString, "text"),
                                                    SET_TYPE(SYSTEMUTIL_XML_Node_t *, &text));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele2),
                                 text);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    str = UMS_IXML_NodeGetChildElementValueNS(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                              SET_TYPE(const UMS_String, "b"),
                                              SET_TYPE(const UMS_String, "child"));
    CU_ASSERT_STRING_EQUAL(SET_TYPE(const char *, str), "text");

    str = UMS_IXML_NodeGetChildElementValueNS(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                              SET_TYPE(const UMS_String, "z"),
                                              SET_TYPE(const UMS_String, "child"));
    CU_ASSERT_EQUAL(str, NULL);

    str = UMS_IXML_NodeGetChildElementValueNS(
                                   SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele1),
                                   SET_TYPE(const UMS_String, "z"),
                                   SET_TYPE(const UMS_String, "child"));
    CU_ASSERT_EQUAL(str, NULL);

    str = UMS_IXML_NodeGetChildElementValueNS(
                                   SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele2),
                                   SET_TYPE(const UMS_String, "*"),
                                   SET_TYPE(const UMS_String, "#text"));
    CU_ASSERT_EQUAL(str, NULL);

    SYSTEMUTIL_XML_Document_free(doc);
}


static void test_appendNewTextNode(void)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Element_t root = NULL;
    SYSTEMUTIL_XML_Element_t child_ele = NULL;
    const UMS_String     str;
    SYSTEM_STATUS status;


    status = UMS_IXML_AppendNewTextNode(NULL, SET_TYPE(const UMS_String, "abcde"));
    CU_ASSERT_NOT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_CreateDocument(&doc);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "root"),
                                     &root);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "child ele"),
                                     &child_ele);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_AppendNewTextNode(child_ele, NULL);
    CU_ASSERT_NOT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_AppendNewTextNode(child_ele, SET_TYPE(const UMS_String, "abcde"));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    str = UMS_IXML_GetChildTextNodeValue(child_ele);
    CU_ASSERT_STRING_EQUAL(SET_TYPE(const char *, str), "abcde");

    SYSTEMUTIL_XML_Document_free(doc);
}


static void test_appendNewChildElement(void)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Element_t root = NULL;
    SYSTEMUTIL_XML_Element_t child_ele = NULL;
    SYSTEMUTIL_XML_Node_t child_node = NULL;
    SYSTEM_STATUS status;


    status = UMS_IXML_AppendNewChildElement(NULL, SET_TYPE(const UMS_String, "child"), &child_ele);
    CU_ASSERT_NOT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_CreateDocument(&doc);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "root"),
                                     &root);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_AppendNewChildElement(NULL, SET_TYPE(const UMS_String, "child"), &child_ele);
    CU_ASSERT_NOT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_AppendNewChildElement(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                            NULL,
                                            &child_ele);
    CU_ASSERT_NOT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    child_ele = NULL;
    status = UMS_IXML_AppendNewChildElement(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                   SET_TYPE(const UMS_String, "child"),
                                   &child_ele);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(child_ele, NULL);

    child_node = UMS_IXML_NodeGetChildNode(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                   SET_TYPE(const UMS_String, "child"));
    CU_ASSERT_EQUAL(child_node, SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele));

    SYSTEMUTIL_XML_Document_free(doc);

}


static void test_appendNewChildElementNS(void)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Element_t root = NULL;
    SYSTEMUTIL_XML_Element_t child_ele = NULL;
    SYSTEMUTIL_XML_Node_t child_node = NULL;
    SYSTEM_STATUS status;

    status = UMS_IXML_CreateDocument(&doc);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                                     doc,
                                     SET_TYPE(const DOMString, "root"),
                                     &root);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, root));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_AppendNewChildElementNS(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                              NULL,
                                              SET_TYPE(const UMS_String, "xmlns:z"),
                                              SET_TYPE(const UMS_String, "xyz"),
                                              &child_ele);
    CU_ASSERT_NOT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_AppendNewChildElementNS(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                              SET_TYPE(const UMS_String, "z:child"),
                                              NULL,
                                              SET_TYPE(const UMS_String, "xyz"),
                                              &child_ele);
    CU_ASSERT_NOT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_AppendNewChildElementNS(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                              SET_TYPE(const UMS_String, "z:child"),
                                              SET_TYPE(const UMS_String, "xmlns:z"),
                                              NULL,
                                              &child_ele);
    CU_ASSERT_NOT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    child_ele = NULL;
    status = UMS_IXML_AppendNewChildElementNS(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                              SET_TYPE(const UMS_String, "z:child"),
                                              SET_TYPE(const UMS_String, "xmlns:z"),
                                              SET_TYPE(const UMS_String, "abcd"),
                                              &child_ele);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(child_ele, NULL);

    child_node = UMS_IXML_NodeGetChildNode(SET_TYPE(SYSTEMUTIL_XML_Node_t, root),
                                           SET_TYPE(const UMS_String, "z:child"));
    CU_ASSERT_EQUAL(child_node, SET_TYPE(SYSTEMUTIL_XML_Node_t, child_ele));

    SYSTEMUTIL_XML_Document_free(doc);

}


static void test_appendChildElementAndTextNode(void)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Node_t root = NULL;
    SYSTEMUTIL_XML_Element_t child_ele = NULL;
    const UMS_String     str;
    SYSTEM_STATUS status;


    status = UMS_IXML_CreateDocument(&doc);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                                    doc,
                                    SET_TYPE(const DOMString, "root"),
                                    SET_TYPE(SYSTEMUTIL_XML_Element_t *,&root));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                                 root);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_AppendChildElementAndTextNode(NULL,
                                            SET_TYPE(const UMS_String, "child"),
                                            SET_TYPE(const UMS_String, "abcde"),
                                            &child_ele);
    CU_ASSERT_NOT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_AppendChildElementAndTextNode(root,
                                           SET_TYPE(const UMS_String, "child1"),
                                           NULL,
                                           &child_ele);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_AppendChildElementAndTextNode(root,
                                           SET_TYPE(const UMS_String, "child2"),
                                           SET_TYPE(const UMS_String, "abcde"),
                                           NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    child_ele = NULL;
    status = UMS_IXML_AppendChildElementAndTextNode(root,
                                           SET_TYPE(const UMS_String, "child3"),
                                           SET_TYPE(const UMS_String, "fghij"),
                                           &child_ele);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(child_ele, NULL);

    str = UMS_IXML_NodeGetChildElementValue(root, SET_TYPE(const UMS_String, "child3"));
    CU_ASSERT_STRING_EQUAL(SET_TYPE(const char *, str), "fghij");

    SYSTEMUTIL_XML_Document_free(doc);
}


static void test_appendChildElementAndTextNodeUInt(void)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Node_t root = NULL;
    SYSTEMUTIL_XML_Element_t child_ele = NULL;
    const UMS_String     str;
    SYSTEM_STATUS status;


    status = UMS_IXML_CreateDocument(&doc);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                            doc,
                            SET_TYPE(const DOMString, "root"),
                            SET_TYPE(SYSTEMUTIL_XML_Element_t *, &root));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(SET_TYPE(
                                                 SYSTEMUTIL_XML_Node_t, doc),
                                                 root);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_AppendChildElementAndTextNodeUInt(NULL,
                                               SET_TYPE(const UMS_String, "child"),
                                               123u,
                                               &child_ele);
    CU_ASSERT_NOT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_AppendChildElementAndTextNodeUInt(root,
                                               SET_TYPE(const UMS_String, "child2"),
                                               456u,
                                               NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    child_ele = NULL;
    status = UMS_IXML_AppendChildElementAndTextNodeUInt(root,
                                               SET_TYPE(const UMS_String, "child3"),
                                               789u,
                                               &child_ele);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(child_ele, NULL);

    str = UMS_IXML_NodeGetChildElementValue(root, SET_TYPE(const UMS_String, "child3"));
    CU_ASSERT_STRING_EQUAL(SET_TYPE(const char *, str), "789");

    SYSTEMUTIL_XML_Document_free(doc);
}


static void test_elementSetAttributeUInt(void)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Node_t root = NULL;
    const UMS_String     str;
    SYSTEM_STATUS status;


    status = UMS_IXML_CreateDocument(&doc);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                            doc,
                            SET_TYPE(const DOMString, "root"),
                            SET_TYPE(SYSTEMUTIL_XML_Element_t *, &root));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                                 root);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_ElementSetAttributeUInt(SET_TYPE(SYSTEMUTIL_XML_Element_t, root),
                                     SET_TYPE(const UMS_String, "root_attr"),
                                     1234u);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    str = SYSTEMUTIL_XML_Element_getAttribute(
                                 SET_TYPE(SYSTEMUTIL_XML_Element_t, root),
                                 SET_TYPE(const DOMString, "root_attr"));
    CU_ASSERT_STRING_EQUAL(SET_TYPE(const char *, str), "1234");

    SYSTEMUTIL_XML_Document_free(doc);
}

static void test_printToAllocatedBuffer(void)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Node_t root = NULL;
    UMS_String result_str;
    SYSTEM_STATUS status;


    status = UMS_IXML_CreateDocument(&doc);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Document_createElement(
                                    doc,
                                    SET_TYPE(const DOMString, "root"),
                                    SET_TYPE(SYSTEMUTIL_XML_Element_t *,&root));
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_XML_Node_appendChild(
                                 SET_TYPE(SYSTEMUTIL_XML_Node_t, doc),
                                 root);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    status = UMS_IXML_AppendChildElementAndTextNode(root,
                                           SET_TYPE(const UMS_String, "child"),
                                           SET_TYPE(const UMS_String, "abcde"),
                                           NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    result_str = UMS_IXML_GetOutputBuffer(NULL);

    if (result_str == NULL)
    {
        CU_FAIL("UMS_IXML_GetOutputBuffer returned NULL");
    }
    else
    {
        status = UMS_IXML_DocumentToStringInBuffer(doc, result_str);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

        CU_ASSERT(strlen((const char *)result_str) > 0u);

        UMS_IXML_ReleaseOutputBuffer(result_str);
    }

    SYSTEMUTIL_XML_Document_free(doc);
}

/***************
 * CU TEST INFO
 ***************/

struct CU_TestInfo ixml_tests[] =
{
    { "Test doc_getFirstElement API", test_doc_getFirstElement},
    { "Test getChildTextNodeValue API", test_getChildTextNodeValue},
    { "Test node_getChildNode API", test_node_getChildNode},
    { "Test node_getChildElementValue API", test_node_getChildElementValue},
    { "Test node_getChildNodeNS API", test_node_getChildNodeNS},
    { "Test node_getChildElementValueNS API", test_node_getChildElementValueNS},
    { "Test appendNewTextNode API", test_appendNewTextNode},
    { "Test appendNewChildElement API", test_appendNewChildElement},
    { "Test appendNewChildElementNS API", test_appendNewChildElementNS},
    { "Test appendChildElementAndTextNode API", test_appendChildElementAndTextNode},
    { "Test appendChildElementAndTextNodeUInt API", test_appendChildElementAndTextNodeUInt},
    { "Test elementSetAttributeUInt API", test_elementSetAttributeUInt},
    { "Test UMS_IXML_DocumentToStringInBuffer", test_printToAllocatedBuffer},
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo test_ixml =
{
    "IXML",
    test_ixml_init,
    test_ixml_term,
    ixml_tests
};

