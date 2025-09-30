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

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include "CUnit.h"

#include "ustring.h"
#include "compare_utils.h"

#include "ums_dxml.h"
#include "ums_common.h"
#include "ums_test.h"


static const char* f_suite = "suite_dxml";
static const UMS_String f_esc_str = U("My \"text node\" that needs escaping.");

static int compare_output(const struct dxml_doc *xdoc,
                          const char* exp_file)
{
    char exp_doc_path[_POSIX_PATH_MAX];
    IXML_Document *exp_doc = NULL;
    IXML_Document *act_doc = NULL;
    int result = 1;

    (void)snprintf(exp_doc_path, sizeof(exp_doc_path), "%s%s/%s.xml",
                   RESOURCE_ROOT, f_suite, exp_file);

    exp_doc = ixmlLoadDocument(exp_doc_path);

    if (exp_doc != NULL)
    {
        act_doc = ixmlParseBuffer(xdoc->buff.p);

        if (act_doc != NULL)
        {
            if (compareNodes_debug(f_suite, exp_file, (IXML_Node*)act_doc,
                               (IXML_Node*)exp_doc) == 0)
            {
                result = 0;
            }
            else
            {
                CU_FAIL("compareNodes_debug != 0");
            }
        }
        else
        {
            CU_FAIL("act_doc == NULL");
            DBG(("act_doc == NULL, output:\n%s\n", (uint8_t *)xdoc->buff.p));
        }
    }
    else
    {
        CU_FAIL("exp_doc == NULL");
        DBG(("exp_doc == NULL, (file \"%s\")", exp_doc_path));
    }

    return result;
}

static void dxml_test_add_el(void)
{
    struct dxml_doc xdoc;
    uint8_t buffer[64];
    size_t len;

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_create_doc(&xdoc, buffer, sizeof(buffer))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_doc(&xdoc, &len)));

    CU_ASSERT(strlen(xdoc.buff.p) == len);

    CU_ASSERT(compare_output(&xdoc, "add_elem") == 0);
}

static void dxml_test_add_el_and_attr(void)
{
    struct dxml_doc xdoc;
    uint8_t buffer[64];
    size_t len;
    const UMS_String esc_str = U("escape \"this\"");

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_create_doc(&xdoc, buffer, sizeof(buffer))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_add_attribute(&xdoc, U("attr"), esc_str)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_doc(&xdoc, &len)));

    CU_ASSERT(strlen(xdoc.buff.p) == len);

    CU_ASSERT(compare_output(&xdoc, "add_elem_attr") == 0);
}

static void dxml_test_add_el_and_two_attr(void)
{
    struct dxml_doc xdoc;
    uint8_t buffer[64];
    size_t len;

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_create_doc(&xdoc, buffer, sizeof(buffer))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_add_attribute(&xdoc, U("attr"), U("val"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_add_attribute(&xdoc, U("attr2"), U("val2"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_doc(&xdoc, &len)));

    CU_ASSERT(strlen(xdoc.buff.p) == len);

    CU_ASSERT(compare_output(&xdoc, "add_elem_two_attr") == 0);
}

static void dxml_test_add_el_and_text(void)
{
    struct dxml_doc xdoc;
    uint8_t buffer[128];
    size_t len;

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_create_doc(&xdoc, buffer, sizeof(buffer))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_add_text_node(&xdoc, f_esc_str)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_doc(&xdoc, &len)));

    CU_ASSERT(strlen(xdoc.buff.p) == len);

    CU_ASSERT(compare_output(&xdoc, "add_elem_tn") == 0);
}

static void dxml_test_add_two_el_and_text(void)
{
    struct dxml_doc xdoc;
    uint8_t buffer[128];
    size_t len;

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_create_doc(&xdoc, buffer, sizeof(buffer))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element2"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_add_text_node(&xdoc, f_esc_str)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_doc(&xdoc, &len)));

    CU_ASSERT(strlen(xdoc.buff.p) == len);

    CU_ASSERT(compare_output(&xdoc, "add_elem_nested") == 0);
}

static void dxml_test_add_el_siblings(void)
{
    struct dxml_doc xdoc;
    uint8_t buffer[64];
    size_t len;

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_create_doc(&xdoc, buffer, sizeof(buffer))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("Parent"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element1"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element2"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_doc(&xdoc, &len)));

    CU_ASSERT(strlen(xdoc.buff.p) == len);

    CU_ASSERT(compare_output(&xdoc, "add_elem_siblings") == 0);
}

static void dxml_test_add_el_siblings_tn(void)
{
    struct dxml_doc xdoc;
    uint8_t buffer[128];
    size_t len;

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_create_doc(&xdoc, buffer, sizeof(buffer))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("Parent"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element1"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_add_text_node(&xdoc, f_esc_str)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element2"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_doc(&xdoc, &len)));

    CU_ASSERT(strlen(xdoc.buff.p) == len);

    CU_ASSERT(compare_output(&xdoc, "add_elem_siblings_tn") == 0);

}

static void dxml_test_add_el_attr_and_text(void)
{
    struct dxml_doc xdoc;
    uint8_t buffer[128];
    size_t len;

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_create_doc(&xdoc, buffer, sizeof(buffer))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_add_attribute(&xdoc, U("attr"), U("val"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_add_text_node(&xdoc, f_esc_str)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_doc(&xdoc, &len)));

    CU_ASSERT(strlen(xdoc.buff.p) == len);

    CU_ASSERT(compare_output(&xdoc, "add_elem_attr_tn") == 0);
}


static void dxml_fail_create_null_doc(void)
{
    uint8_t buffer[64];

    CU_ASSERT(UMS_DXML_create_doc(NULL, buffer, sizeof(buffer)) ==
                    UMS_STATUS_DXML_PARAM_ERROR);
}


static void dxml_fail_add_attr(void)
{
    struct dxml_doc xdoc;
    uint8_t buffer[64];

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_create_doc(&xdoc, buffer, sizeof(buffer))));

    CU_ASSERT(UMS_DXML_add_attribute(&xdoc, U("attr"), U("val")) ==
            UMS_STATUS_DXML_FORMAT_INCORRECT);
}

static void dxml_fail_add_attr_elem_closed(void)
{
    struct dxml_doc xdoc;
    uint8_t buffer[64];

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_create_doc(&xdoc, buffer, sizeof(buffer))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT(UMS_DXML_add_attribute(&xdoc, U("attr"), U("val")) ==
            UMS_STATUS_DXML_FORMAT_INCORRECT);
}

static void dxml_fail_add_tn(void)
{
    struct dxml_doc xdoc;
    uint8_t buffer[128];

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_create_doc(&xdoc, buffer, sizeof(buffer))));

    CU_ASSERT(UMS_DXML_add_text_node(&xdoc, f_esc_str)
              == UMS_STATUS_DXML_FORMAT_INCORRECT);
}


static void dxml_fail_add_tn_elem_closed(void)
{
    struct dxml_doc xdoc;
    uint8_t buffer[128];

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_create_doc(&xdoc, buffer, sizeof(buffer))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element"))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_close_element(&xdoc)));

    CU_ASSERT(
            UMS_DXML_add_text_node(&xdoc, f_esc_str)
            == UMS_STATUS_DXML_FORMAT_INCORRECT);
}

static void dxml_fail_add_elem_after_tn(void)
{
    struct dxml_doc xdoc;
    uint8_t buffer[128];

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_create_doc(&xdoc, buffer, sizeof(buffer))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element"))));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_DXML_add_text_node(&xdoc, f_esc_str)));

    CU_ASSERT(UMS_DXML_open_element(&xdoc, U("element2")) ==
            UMS_STATUS_DXML_FORMAT_INCORRECT);
}

static void dxml_fail_add_attr_after_tn(void)
{
    struct dxml_doc xdoc;
    uint8_t buffer[128];

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_create_doc(&xdoc, buffer, sizeof(buffer))));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(
            UMS_DXML_open_element(&xdoc, U("element"))));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_DXML_add_text_node(&xdoc, f_esc_str)));

    CU_ASSERT(UMS_DXML_add_attribute(&xdoc, U("attr"), U("val")) ==
            UMS_STATUS_DXML_FORMAT_INCORRECT);
}

struct CU_TestInfo dxml_tests[] =
{
    { "Add element",                            dxml_test_add_el },
    { "Add element and attr",                   dxml_test_add_el_and_attr },
    { "Add element, attr and text",             dxml_test_add_el_attr_and_text},
    { "Add element and 2 attr",                 dxml_test_add_el_and_two_attr },
    { "Add element and text node",              dxml_test_add_el_and_text },
    { "Add 2 nested elements and a text node" , dxml_test_add_two_el_and_text },
    { "Add 2 sibling elements",                 dxml_test_add_el_siblings },
    { "Add 2 sibling elements, text node",      dxml_test_add_el_siblings_tn },

    { "Fail create NULL buffer doc",            dxml_fail_create_null_doc },
    { "Fail add attr (no elem)",                dxml_fail_add_attr },
    { "Fail add attr (elem closed)",            dxml_fail_add_attr_elem_closed },
    { "Fail add text attr (after text)",        dxml_fail_add_attr_after_tn },
    { "Fail add text node (no elem)",           dxml_fail_add_tn },
    { "Fail add text node (elem_closed)",       dxml_fail_add_tn_elem_closed },
    { "Fail add element node (after text)",     dxml_fail_add_elem_after_tn },

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo dxml =
{
    "DXML module",
    NULL,
    NULL,
    dxml_tests
};

