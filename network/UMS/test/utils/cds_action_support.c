/*
 * Copyright (c) NDS Limited 2012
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
 * File :        cds_action_support.c
 * Description :
 */

#include <stddef.h>
#include <limits.h>
#include <stdint.h>

#include "ixml.h"
#include "xmldiff.h"
#include "compare_utils.h"

#include "ums_test.h"

#include "cds_action_support.h"


static int setup_soap_xml(char* file_in,
                          IXML_Document **resp_doc,
                          IXML_Node **resp_node,
                          const char *node_name)
{
    int retval = 1;
    int err;
    IXML_Document *doc;
    IXML_NodeList *nl;

    err = ixmlLoadDocumentEx(file_in, &doc);

    if (err == (int)IXML_SUCCESS)
    {
        nl = ixmlDocument_getElementsByTagName(doc, node_name);
        *resp_node = ixmlNodeList_item(nl, 0u);

        ixmlNodeList_free(nl);

        if (*resp_node != NULL)
        {
            retval = 0;
            *resp_doc = doc;
        }
        else
        {
            *resp_doc = NULL;
            ixmlDocument_free(doc);
        }
    }
    else
    {
        printf("Failed to open file %s.\n", file_in);
    }

    return retval;
}

int TH_GetReqTD(const char *suite_name,
                const char *test_name,
                const char *action_name,
                struct testdata *t)
{
    char filename[_POSIX_PATH_MAX];
    char soap_action[256];
    int err;

    t->doc = NULL;

    (void)snprintf(filename, sizeof(filename), RESOURCE_ROOT "%s/%s_in.xml",
                   suite_name, test_name );
    (void)snprintf(soap_action, sizeof(soap_action), "u:%s", action_name);

    err = setup_soap_xml(filename, &t->doc, &t->node, soap_action);

    return err;
}

int TH_GetRespTD(const char *suite_name,
                 const char *test_name,
                 const char *action_name,
                 struct testdata *t,
                 const char **esc_map,
                 size_t esc_map_len)
{
    char filename[_POSIX_PATH_MAX];
    char soap_action[256];
    int err = 0;

    t->doc = NULL;

    (void)snprintf(filename, sizeof(filename), RESOURCE_ROOT "%s/%s_exp.xml",
                   suite_name, test_name );

    (void)snprintf(soap_action, sizeof(soap_action), "u:%sResponse", action_name);

    err = setup_soap_xml(filename, &t->doc, &t->node, soap_action);

    if (err == 0)
    {
        /* Ensure the XML comparison takes account of escaping */
        setEscapedElements(esc_map, esc_map_len);
    }
    else
    {
        ixmlDocument_free(t->doc);
    }

    return err;
}

void TH_FreeTD(const struct testdata *t)
{
    ixmlDocument_free(t->doc);
}

