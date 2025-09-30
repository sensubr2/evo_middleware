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
 *  action_utils.c : This file contains utilities for generating CDS action
 *                   requests.
 *
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>

#include "ixml.h"

#include "ums_test.h"
#include "action_utils.h"
#include "xml_utils.h"

/** Maximum length of a printf string formatted with %u */
#define STR_FORMATTED_UINT_STORAGE      (10 + 1)

#define CDS_NS_STR "urn:schemas-upnp-org:service:ContentDirectory:"

#define MAX_CDS_NS_STR_SIZE     (256u)
#define MAX_ACTION_NAME_BUFSIZE  (32u)


IXML_Document *TH_ConstructBrowse(bool browsedc,
                                  const char *object_id,
                                  const char *filter,
                                  const char *sort_crit,
                                  uint32_t starting_index,
                                  uint32_t requested_count)
{
    IXML_Document *doc;
    IXML_Element *top;
    bool rv;
    const char *browse_flag;
    char start[STR_FORMATTED_UINT_STORAGE] = { "-1" };
    char count[STR_FORMATTED_UINT_STORAGE] = { "-1" };

    if (browsedc == true)
    {
        browse_flag = "BrowseDirectChildren";
    }
    else
    {
        browse_flag = "BrowseMetadata";
    }

    if (starting_index != MINUS_ONE)
    {
        (void) snprintf((char *)start, sizeof(start), "%u", starting_index);
    }

    if (requested_count != MINUS_ONE)
    {
        (void) snprintf((char *)count, sizeof(count), "%u", requested_count);
    }

    doc = ixmlDocument_createDocument();

    if (doc == NULL)
    {
        DBG(("Failed to create XML document\n"));
    }
    else
    {
        top = TH_XML_AppendNewChildElementNS((IXML_Node *)doc,
                                       "u:Browse",
                                       "xmlns:u",
                                       "urn:schemas-upnp-org:service:ContentDirectory:2");
        if (top == NULL)
        {
            rv = false;
        }
        else
        {
            rv = TH_XML_AppendChildElementAndTextNode((IXML_Node *)top,
                                                      "ObjectID",
                                                      object_id);
            if (rv == true)
            {
                rv = TH_XML_AppendChildElementAndTextNode((IXML_Node *)top,
                                                          "BrowseFlag",
                                                          browse_flag);

                if (rv == true)
                {
                    rv = TH_XML_AppendChildElementAndTextNode(
                                    (IXML_Node *)top,
                                     "Filter",
                                     filter);

                    if (rv == true)
                    {
                        rv = TH_XML_AppendChildElementAndTextNode(
                                        (IXML_Node *)top,
                                        "StartingIndex",
                                        start);

                        if (rv == true)
                        {
                            rv = TH_XML_AppendChildElementAndTextNode(
                                            (IXML_Node *)top,
                                            "RequestedCount",
                                            count);

                            if (rv == true)
                            {
                                rv = TH_XML_AppendChildElementAndTextNode(
                                                (IXML_Node *)top,
                                                "SortCriteria",
                                                sort_crit);
                            } /* Check status of node : "RequestedCount" */
                        } /* node : "StartingIndex" */
                    } /* node : "Filter" */
                } /* node : "BrowseFlag" */
            } /* node : "ObjectID" */
        } /* node : "u:Browse" */

        if (rv == false)
        {
            DBG(("Failed to create child nodes"));
            ixmlDocument_free(doc);
            doc = NULL;
        }
    }

    return doc;
}

IXML_Document *TH_ConstructSearch(const char *cont_id,
                                  const char *search_criteria,
                                  const char *filter,
                                  const char *sort_crit,
                                  uint32_t starting_index,
                                  uint32_t requested_count)
{
    IXML_Document *doc = NULL;
    IXML_Element *top;
    bool rv;
    char start[STR_FORMATTED_UINT_STORAGE] = { "-1" };
    char count[STR_FORMATTED_UINT_STORAGE] = { "-1" };

    if (starting_index != MINUS_ONE)
    {
        (void) snprintf((char *)start, sizeof(start), "%u", starting_index);
    }

    if (requested_count != MINUS_ONE)
    {
        (void) snprintf((char *)count, sizeof(count), "%u", requested_count);
    }

    doc = ixmlDocument_createDocument();

    if (doc == NULL)
    {
        DBG(("Failed to create XML document"));
    }
    else
    {
        top = TH_XML_AppendNewChildElementNS((IXML_Node *)doc,
                                       "u:Search",
                                       "xmlns:u",
                                       "urn:schemas-upnp-org:service:ContentDirectory:2");
        if (top == NULL)
        {
            rv = false;
        }
        else
        {
            rv = TH_XML_AppendChildElementAndTextNode((IXML_Node *)top,
                                                      "ContainerID",
                                                      cont_id);
            if (rv == true)
            {
                rv = TH_XML_AppendChildElementAndTextNode(
                                (IXML_Node *)top,
                                 "Filter",
                                 filter);
                if (rv == true)
                {
                    rv = TH_XML_AppendChildElementAndTextNode(
                                    (IXML_Node *)top,
                                    "SearchCriteria",
                                     search_criteria);
                    if (rv == true)
                    {
                        rv = TH_XML_AppendChildElementAndTextNode(
                                        (IXML_Node *)top,
                                        "StartingIndex",
                                        start);

                        if (rv == true)
                        {
                            rv = TH_XML_AppendChildElementAndTextNode(
                                            (IXML_Node *)top,
                                            "RequestedCount",
                                            count);

                            if (rv == true)
                            {
                                rv = TH_XML_AppendChildElementAndTextNode(
                                                (IXML_Node *)top,
                                                "SortCriteria",
                                                sort_crit);
                            } /* Check status of node : "RequestedCount" */
                        } /* node : "StartingIndex" */
                    } /* node : "Filter" */
                } /* node : "SearchCriteria" */
            } /* node : "ObjectID" */
        } /* node : "u:Browse" */

        if (rv == false)
        {
            DBG(("Failed to create child nodes"));
            ixmlDocument_free(doc);
            doc = NULL;
        }
    }

    return doc;

}

IXML_Document *TH_ConstructDestroyObject(bool x_nds,
                                         const char *object_id,
                                         const char *secure_key)
{
    IXML_Document *doc = NULL;
    IXML_Element *top;
    bool rv;

    doc = ixmlDocument_createDocument();

    if (doc == NULL)
    {
        DBG(("Failed to create XML document"));
    }
    else
    {
        const char *action_name;

        action_name = (x_nds == true) ?  "u:X_NDS_DestroyObject" : "u:DestroyObject";

        top = TH_XML_AppendNewChildElementNS((IXML_Node *)doc,
                                      action_name,
                                      "xmlns:u",
                                      "urn:schemas-upnp-org:service:ContentDirectory:2");

        if (top == NULL)
        {
            rv = false;
        }
        else
        {
            rv = TH_XML_AppendChildElementAndTextNode((IXML_Node *) top,
                                               "ObjectID",
                                               object_id);

            if ((rv == true) && (x_nds == true) && (secure_key != NULL))
            {
                rv = TH_XML_AppendChildElementAndTextNode((IXML_Node *) top,
                                                   "SecureKey",
                                                   secure_key);
            }
        }

        if (rv == false)
        {
            DBG(("Failed to create child nodes"));
            ixmlDocument_free(doc);
            doc = NULL;
        }
    }

    return doc;
}

IXML_Document *TH_ConstructGenericReq(const char *action_name,
                                      uint32_t cds_version)
{
    IXML_Document *doc = NULL;
    IXML_Element *top;
    char action_string[MAX_ACTION_NAME_BUFSIZE + 2u] = {0}; /* +2 for "u:"*/
    char name_space_str[MAX_CDS_NS_STR_SIZE + 2u] = {0}; /* +2 for version and NULL terminator */
    char cds_ver[STR_FORMATTED_UINT_STORAGE] = { "0" };

    doc = ixmlDocument_createDocument();

    if (doc == NULL)
    {
        DBG(("Failed to create XML document"));
    }
    else
    {
        strcat(action_string, "u:");
        strncat(action_string, action_name, MAX_ACTION_NAME_BUFSIZE);

        (void) snprintf((char *)cds_ver, sizeof(cds_ver), "%u", cds_version);
        strncpy(name_space_str, CDS_NS_STR, MAX_CDS_NS_STR_SIZE);
        strcat(name_space_str, cds_ver);

        top = TH_XML_AppendNewChildElementNS((IXML_Node *)doc,
                                              action_string,
                                              "xmlns:u",
                                              name_space_str);

        if (top == NULL)
        {
            DBG(("Failed to create Element"));
            ixmlDocument_free(doc);
            doc = NULL;
        }
    }

    return doc;
}

IXML_Document *TH_ConstructUpdateObject(bool x_nds,
                                        const char *object_id,
                                        const char *curr_value,
                                        const char *new_value,
                                        const char *secure_key)
{
    IXML_Document *doc;
    IXML_Element *top;
    bool rv;

    doc = ixmlDocument_createDocument();

    if (doc == NULL)
    {
        DBG(("Failed to create XML document\n"));
    }
    else
    {
        const char *action_name;

        action_name = (x_nds == true) ?  "u:X_NDS_UpdateObject" : "u:UpdateObject";

        top = TH_XML_AppendNewChildElementNS((IXML_Node *)doc,
                                              action_name,
                                              "xmlns:u",
                                              "urn:schemas-upnp-org:service:ContentDirectory:2");
        if (top == NULL)
        {
            rv = false;
        }
        else
        {
            rv = TH_XML_AppendChildElementAndTextNode((IXML_Node *)top,
                                                       "ObjectID",
                                                       object_id);
            if (rv == true)
            {
                rv = TH_XML_AppendChildElementAndTextNode((IXML_Node *)top,
                                                           "CurrentTagValue",
                                                           curr_value);

                if (rv == true)
                {
                    rv = TH_XML_AppendChildElementAndTextNode((IXML_Node *)top,
                                                               "NewTagValue",
                                                               new_value);

                    if ((rv == true) && (x_nds == true) && (secure_key != NULL))
                    {
                        rv = TH_XML_AppendChildElementAndTextNode((IXML_Node *) top,
                                                                   "SecureKey",
                                                                   secure_key);
                    }
                }
            }
        }

        if (rv == false)
        {
            DBG(("Failed to create child nodes"));
            ixmlDocument_free(doc);
            doc = NULL;
        }
    }

    return doc;
}

IXML_Document *TH_ConstructDeleteResource(const char *res_uri)
{
    IXML_Document *doc = NULL;
    IXML_Element *top;
    bool rv = true;

    doc = ixmlDocument_createDocument();

    if (doc == NULL)
    {
        DBG(("Failed to create XML document"));
    }
    else
    {
        top = TH_XML_AppendNewChildElementNS((IXML_Node *)doc,
                                      "u:DeleteResource",
                                      "xmlns:u",
                                      "urn:schemas-upnp-org:service:ContentDirectory:2");

        if (top == NULL)
        {
            rv = false;
        }
        else
        {
            if (NULL != res_uri)
            {
                rv = TH_XML_AppendChildElementAndTextNode((IXML_Node *) top,
                                                          "ResourceURI",
                                                          res_uri);
            }
        }

        if (rv == false)
        {
            DBG(("Failed to create child nodes"));
            ixmlDocument_free(doc);
            doc = NULL;
        }
    }

    return doc;
}


IXML_Document *TH_ConstructUpdateSchedule(const char *schedule_id,
                                          const char *curr_value,
                                          const char *new_value)
{
    IXML_Document *doc;
    IXML_Element *top;
    bool rv;

    doc = ixmlDocument_createDocument();

    if (doc == NULL)
    {
        DBG(("Failed to create XML document\n"));
    }
    else
    {
        const char *action_name = "u:X_NDS_UpdateSchedule";

        top = TH_XML_AppendNewChildElementNS((IXML_Node *)doc,
                                              action_name,
                                              "xmlns:u",
                                              "urn:schemas-upnp-org:service:ScheduledRecording:2");
        if (top == NULL)
        {
            rv = false;
        }
        else
        {
            rv = TH_XML_AppendChildElementAndTextNode((IXML_Node *)top,
                                                       "RecordScheduleID",
                                                       schedule_id);
            if (rv == true)
            {
                rv = TH_XML_AppendChildElementAndTextNode((IXML_Node *)top,
                                                           "CurrentTagValue",
                                                           curr_value);

                if (rv == true)
                {
                    rv = TH_XML_AppendChildElementAndTextNode((IXML_Node *)top,
                                                               "NewTagValue",
                                                               new_value);
                }
            }
        }

        if (rv == false)
        {
            DBG(("Failed to create child nodes"));
            ixmlDocument_free(doc);
            doc = NULL;
        }
    }

    return doc;
}

