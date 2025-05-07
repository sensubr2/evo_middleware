/*
 * Copyright (c) NDS Limited 2013
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        cappres_horizontal_subt_ttml_namespace_parse.c
 *
 * Description : Parses an XML document.
 */
#ifdef ENABLE_TTML_SUBTITLES
#include "fusion2core.h"
#endif

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include "expat.h"

#ifndef ENABLE_TTML_SUBTITLES
#include "system_common.h"
#include "systemutil_xml.h"
#include "systemutil_xml_private.h"
#endif

#include "cappres_horizontal_subt_TTML.h"
#include "cappres_subt_track_TTML_parser.h"
#include "cappres_horizontal_subt_common.h"
#ifndef ENABLE_TTML_SUBTITLES
#include "cappres_internal.h"
#endif
#include "cappres_friend.h"
#include "slre.h"
#ifndef ENABLE_TTML_SUBTITLES
#include "fusionsafec.h"
#else
//#ifdef ENABLE_SAFEC_LIB_SUPPORT //TTML:TODO: check this macro definition
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safe_lib.h"
#include <sys/prctl.h>
//#endif
#endif

char *sytleName = "style";
static void *ttml_alloc_wrapper(size_t size);
static void *ttml_realloc_wrapper(void *ptr, size_t size);
static void ttml_free_wrapper(void *ptr);




/** Gets the qualified name for the given element/attribute name.
 *
 * Expat supplies element/attribute names as the concatenation of namespace URI,
 * separator passed into XML_ParserCreate_MM() and then local name. In order to
 * construct our equivalent SYSTEMUTIL_XML node we need the qualified name.
 * Therefore this function looks up the prefix corresponding to the namespace
 * URI in our namespace mapping table and constructs the qualified name.
 *
 * @param[in] ns_map - namespace map
 * @param[in] ns_uri_and_name - this has the format namespace uri then separator
 *                              specified in expat_separator then element name.
 * @param[out] ns_uri - pointer to namespace URI string.
 * @param[out] qualified_name - buffer to write qualified name to.
 * @param[in] qualified_name_len - length of buffer
 * @param[in] expat_separator
 *
 */

/*******************/
/* Local variables */
/*******************/
#define VALUE 2U
#define PES_BUFFER_SIZE (64U *1024U * VALUE)

/** Used when allocating buffer to construct property name */
#define MAX_PROPERTY_NAME_SIZE  (80U)

/** Maximum length of qualified property/attribute name is max prefix length
 *  plus 1 for ':' plus max property name length plus 1 for NULL terminator. */
#define MAX_QUALIFIED_NAME_LEN (MAX_NS_PREFIX_LEN + MAX_PROPERTY_NAME_SIZE + 2U)

#define TTML_ELEMENT_STYLE      "style"
#define TTML_ELEMENT_REGION     "region"
#define TTML_ELEMENT_DIV        "div"
#define TTML_ELEMENT_P          "p"
#define TTML_ELEMENT_METADATA   "metadata"
#define TTML_ELEMENT_SPAN       "span"
#define TTML_ELEMENT_LAYOUT     "layout"
#define TTML_ELEMENT_IMAGE      "smpte:image"
#define TTML_ELEMENT_BODY       "body"
#define TTML_ELEMENT_HEAD       "head"
#define TTML_ELEMENT_TITLE      "title"
#define TTML_ELEMENT_DESC       "desc"
#define TTML_ELEMENT_COPYRIGHT  "copyright"
#define TTML_ELEMENT_STYLING    "styling"
#define TTML_ELEMENT_BREAK      "br"






#define TTML_ELEMENT_INVALID_INDEX      (0xFF)


#define TTML_ELEMENT_STYLE_INDEX        (0)
#define TTML_ELEMENT_REGION_INDEX       (1)
#define TTML_ELEMENT_DIV_INDEX          (2)
#define TTML_ELEMENT_P_INDEX            (3)
#define TTML_ELEMENT_METADATA_INDEX     (4)
#define TTML_ELEMENT_SPAN_INDEX         (5)
#define TTML_ELEMENT_LAYOUT_INDEX       (6)
#define TTML_ELEMENT_IMAGE_INDEX        (7)
#define TTML_ELEMENT_BODY_INDEX         (8)
#define TTML_ELEMENT_HEAD_INDEX         (9)
#define TTML_ELEMENT_TITLE_INDEX        (10)
#define TTML_ELEMENT_DESC_INDEX         (11)
#define TTML_ELEMENT_COPYRIGHT_INDEX    (12)
#define TTML_ELEMENT_STYLING_INDEX      (13)
#define TTML_ELEMENT_BREAK_INDEX        (14)

#define TTML_ELEMENT_MAX_INDEX          (15)





/** Separator to be used by Expat to separate namespace URI and local name in
 *  Expat handler calls */
static const char ttml_expat_separator = '$';
/** Contains contents of a text node */

CAPPRES_TTML_NS_Map_Rec attributeNSpaceURI;


typedef struct CAPPRES_TTML_Text_Node_tag
{
    char *buffer;
    size_t text_len;
}CAPPRES_TTML_Text_Node_Rec;

typedef CAPPRES_TTML_Text_Node_Rec *CAPPRES_TTML_Text_Node;


typedef struct CAPPRES_TTML_NS_ListItems_tag
{
    SYSTEMUTIL_XML_NodeList_t NodeList;
    uint32_t NodeCount;
    uint32_t currentNode;
 }CAPPRES_TTML_NS_ListItems_Rec;

typedef CAPPRES_TTML_NS_ListItems_Rec *CAPPRES_TTML_NS_ListItems;

XML_Memory_Handling_Suite cappres_ttml_f_memsuite =
{
    ttml_alloc_wrapper,
    ttml_realloc_wrapper,
    ttml_free_wrapper
};




/**  XML Parser context containing parsing state information */

typedef struct  CAPPRES_TTML_XmlParse_Ctx_tag
{
    XML_Parser parser;
    void *priv;
    uint32_t num_item_containers;
    bool prop_start_tag;
    uint32_t sub_nodes_depth;
    const DOMString root_name;
    const DOMString root_ns;
    SYSTEMUTIL_XML_Document_t doc;
    SYSTEMUTIL_XML_Element_t ele;
    SYSTEMUTIL_XML_Element_t prop;
    CAPPRES_TTML_Text_Node_Rec text_node;
    CAPPRES_TTML_NS_Map_Rec ns_map;
    CAPPRES_TTML_NS_ListItems_Rec ns_listItems[TTML_ELEMENT_MAX_INDEX];
    char qualified_name[MAX_QUALIFIED_NAME_LEN];
    SYSTEM_STATUS status;
}CAPPRES_TTML_XmlParse_Ctx_Rec;

typedef CAPPRES_TTML_XmlParse_Ctx_Rec *CAPPRES_TTML_XmlParse_Ctx;

/** @cond PRIVATE_API */

/************************/
/* Forward declarations */
/************************/
static void NamespaceDeclStart(void *user_data,
                               const char *ns_prefix,
                               const char *ns_uri);

static void NamespaceDeclEnd(void *user_data,
                             const char *ns_prefix);

static void RootElementStartTagHandler(void *user_data,
                                       const char *ele_ns_and_name,
                                       const char **ele_atts);

static const XML_Memory_Handling_Suite *CAPPRES_TTML_XPAT_GetSysMemSuite(void);

SYSTEM_STATUS CAPPRES_TTML_XPAT_GetQualifiedName(const CAPPRES_TTML_NS_Map ns_map,
                                        const char *ns_uri_and_name,
                                        const char **ns_uri,
                                        char *qualified_name,
                                        size_t qualified_name_len,
                                        const char expat_separator);

SYSTEM_STATUS CAPPRES_HORI_SUBT_process_TTML_Namespace(SYSTEMUTIL_XML_Document_t Xml_Document,
                           const char *buffer);

static void CAPPRES_TTML_InitAttributeNameSpaceEntry(void);
static void TerminateParse(CAPPRES_TTML_XmlParse_Ctx parse_ctx);


/*******************/
/* Local functions */
/*******************/

/** Wrapper function around cappres_Malloc.
 *
 * We need to pass a pointer to cappres_Malloc to Expat, however, this causes
 * a problem for memwatch builds as the normal macro substitution will not
 * occur which provides filename and line number. Hence this wrapper. It also
 * means we can add extra debug if necessary to instrument the memory usage of
 * Expat.
 *
 * @param[in] size - number of bytes to allocate.
 */
static void *ttml_alloc_wrapper(size_t size)
{
    return cappres_Malloc(size);
}

/** Wrapper function around CAPPRES_Realloc.
 *
 * We need to pass a pointer to CAPPRES_Realloc to Expat, however, this causes
 * a problem for memwatch builds as the normal macro substitution will not
 * occur which provides filename and line number. Hence this wrapper. It also
 * means we can add extra debug if necessary to instrument the memory usage of
 * Expat.
 *
 * @param[in] ptr - pointer to existing buffer (or NULL) to resize.
 *
 * @param[in] size - number of bytes to allocate.
 */
static void *ttml_realloc_wrapper(void *ptr, size_t size)
{
    return CAPPRES_Realloc(ptr, size);
}

/** Wrapper function around cappres_Free.
 *
 * The Expat parser can call the supplied free function with a NULL pointer so
 * to prevent a lot of error messages from MEMMAN this wrapper checks for a
 * NULL pointer. This also gets round the memwatch problem.
 *
 * @param[in] ptr - pointer to memory to free.
 */
static void ttml_free_wrapper(void *ptr)
{
    if (ptr != NULL)
    {
        (void)cappres_Free(ptr);
    }
}

/**********************/
/* Exported functions */
/**********************/

/**********************/
/* Exported functions */
/**********************/

static const XML_Memory_Handling_Suite *CAPPRES_TTML_XPAT_GetSysMemSuite(void)
{
    return &cappres_ttml_f_memsuite;
}

/*******************/
/* Local functions */
/*******************/

/** Terminates parsing of XML document.
 *
 * If we encounter an error during parsing then there's no way to tell Expat
 * to stop parsing. So the best we can do is to set all the Expat handlers to
 * NULL so it finishes processing the current chunk as soon as possible.
 *
 * @param[in] parse_ctx - TTML parser context.
 */

static void TerminateParse(CAPPRES_TTML_XmlParse_Ctx parse_ctx)
{
    CAPPRES_PRINT_FN_ENTRY(("TerminateParse"));

    parse_ctx->status = CAPPRES_STATUS_ERROR;
    XML_SetElementHandler(parse_ctx->parser, NULL, NULL);
    XML_SetCharacterDataHandler(parse_ctx->parser, NULL);
    XML_SetNamespaceDeclHandler(parse_ctx->parser, NULL, NULL);

    CAPPRES_PRINT_FN_EXIT(("TerminateParse"));
}

/** Expat handler for start of namespace declaration.
 *
 * This handler is called when Expat encounters a namespace declaration
 * i.e. xmlns.
 *
 * When Expat encounters an element start tag it calls the element handler and
 * passes in the namespace URI and element name. However, when we construct the
 * corresponding SYSTEMUTIL_XML element we need the qualified name i.e the
 * namespace prefix. Therefore in this handler we build up a table that can be
 * used to map the supplied namespace URI to its prefix.
 *
 * @param[in] user_data - TTML parser context.
 *
 * @param[in] ns_prefix - namespace prefix.
 *
 * @param[in] ns_uri - namespace URI.
 */
static void NamespaceDeclStart(void *user_data,
                               const char *ns_prefix,
                               const char *ns_uri)
{

    CAPPRES_TTML_XmlParse_Ctx parse_ctx = user_data;
    uint32_t next_free_entry;
    CAPPRES_TTML_NS_Map_Entry ns_entry;

    CAPPRES_PRINT_FN_ENTRY(("NamespaceDeclStart"));

    if (parse_ctx != NULL)
    {
        if (parse_ctx->ns_map.num_entries < MAX_NS_MAP_ENTRIES)
        {
            if (ns_prefix != NULL)
            {
                next_free_entry = parse_ctx->ns_map.num_entries;

                ns_entry = &parse_ctx->ns_map.entry[next_free_entry];

                /* Is this the default namespace ? */
                if (ns_prefix == NULL)
                {
                    ns_entry->prefix[0] = '\0';
                }
                else
                {
                    strncpy(ns_entry->prefix, ns_prefix, (MAX_NS_PREFIX_LEN - 1U));
                    ns_entry->prefix[MAX_NS_PREFIX_LEN - 1U] = '\0';
                }

                strncpy(ns_entry->ns_uri, ns_uri,(MAX_NS_URI_LEN - 1U));
                ns_entry->ns_uri[MAX_NS_URI_LEN - 1U] = '\0';

                strncpy((char *)attributeNSpaceURI.entry[next_free_entry].ns_uri, (const char *)ns_uri, (MAX_NS_URI_LEN - 1U));
                attributeNSpaceURI.entry[next_free_entry].ns_uri[MAX_NS_URI_LEN - 1U] = '\0';

                CAPPRES_PRINT_I(("Namespace map Prefix[%s] ns_uri[%s] entry_pos[%d]", ns_prefix, ns_uri, parse_ctx->ns_map.num_entries));

                parse_ctx->ns_map.num_entries++;

                attributeNSpaceURI.num_entries++;
            }
            else
            {
                CAPPRES_PRINT_I(("Namespace prefix is null, it is not added in the ns map entry..."));
            }
        }
        else
        {
            TerminateParse(parse_ctx);
            CAPPRES_PRINT_E(("Namespace map is full"));
        }
    }
    else
    {
        CAPPRES_PRINT_E(("NULL parse context"));
    }

    CAPPRES_PRINT_FN_EXIT(("NamespaceDeclStart"));
}


/** Expat handler for end of namespace declaration.
 *
 * This handler is called when a namespace goes out of scope.
 * The handler removes the namespace and its prefix from the namespace table.
 *
 * @param[in] user_data - TTML parser context.
 *
 * @param[in] ns_prefix - namespace prefix.
 */
static void NamespaceDeclEnd(void *user_data,
                             const char *ns_prefix)
{
    CAPPRES_TTML_XmlParse_Ctx parse_ctx = user_data;
    uint32_t last_entry_idx;
    CAPPRES_TTML_NS_Map ns_map;

    CAPPRES_PRINT_FN_ENTRY(("NamespaceDeclEnd"));

    /* Is this the default namespace? */
    if (ns_prefix == NULL)
    {
        CAPPRES_PRINT_I(("Namespace prefix is null, it is not added in the ns map entry..."));
    }
    else
    {
        if (parse_ctx != NULL)
        {
            ns_map = &parse_ctx->ns_map;

            if (ns_map->num_entries != 0U)
            {
                /* we should exit the namespace scopes in the reverse order that we
                 * entered them. */
                last_entry_idx = ns_map->num_entries - 1U;

                if (strcmp(ns_map->entry[last_entry_idx].prefix,
                           ns_prefix) == 0)
                {
                    ns_map->entry[last_entry_idx].prefix[0] = '\0';
                    ns_map->entry[last_entry_idx].ns_uri[0] = '\0';
                    ns_map->num_entries--;
                }
                else
                {
                    CAPPRES_PRINT_E(("Non-matching namespace scope"));
                    TerminateParse(parse_ctx);
                }
            }
            else
            {
                /* Should never happen */
                CAPPRES_PRINT_E(("Empty namespace table"));
                TerminateParse(parse_ctx);
            }
        }
        else
        {
            CAPPRES_PRINT_E(("NULL parse context"));
        }
    }

    CAPPRES_PRINT_FN_EXIT(("NamespaceDeclEnd"));
}

/**********************/
/* Exported functions */
/**********************/

/** Expat start tag handler for root element.
 *
 * This is the first Expat element handler that is set in order to look for the
 * root element. We expect this to be the first element that we encounter.
 * If it isn't then we quit parsing the document.
 *
 * @param[in] user_data - TTML parser context.
 *
 * @param[in] ele_ns_and_name - this has the format namespace uri then separator
 * specified in call to XML_ParserCreate_MM then element name.
 *
 * @param[in] ele_atts - array of attribute name, value pairs and is NULL
 *                       terminated.
 */
static void RootElementStartTagHandler(void *user_data,
                                       const char *ele_ns_and_name,
                                       const char **ele_atts)
{
    CAPPRES_TTML_XmlParse_Ctx parse_ctx = user_data;
    size_t ns_len;
    const char *sep_pos;
    SYSTEMUTIL_XML_Node_t elementNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    SYSTEM_STATUS status = CAPPRES_STATUS_OK;
    uint32_t idx = 0U;
    const char *ns_uri = NULL;
    const char *ele_name = NULL;
    uint32_t NodeIndex = TTML_ELEMENT_INVALID_INDEX;
    const char *attr_name = NULL;
    const char *attr_value = NULL;
    SYSTEMUTIL_XML_Attr_t attrNode = SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Attr_t retAttr = SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE;


    CAPPRES_PRINT_FN_ENTRY(("RootElementStartTagHandler"));

    ele_atts = ele_atts; /*misra*/

    if (parse_ctx == NULL)
    {
        CAPPRES_PRINT_E(("NULL parse context"));
    }
    else if (ele_ns_and_name == NULL)
    {
        CAPPRES_PRINT_E(("NULL namespace and element name"));
    }
    else
    {
        sep_pos = strchr(ele_ns_and_name, ttml_expat_separator);

        if (sep_pos != NULL)
        {
            ele_name = sep_pos + 1U;

            ns_len = sep_pos - ele_ns_and_name;

            status = CAPPRES_TTML_XPAT_GetQualifiedName(&parse_ctx->ns_map,
                                               ele_ns_and_name,
                                               &ns_uri,
                                               parse_ctx->qualified_name,
                                               sizeof(parse_ctx->qualified_name),
                                               ttml_expat_separator);

            if (strcmp(ele_name, (const char *)TTML_ELEMENT_STYLE) == 0)
            {
                NodeIndex = TTML_ELEMENT_STYLE_INDEX;
            }
            else if (strcmp(ele_name, (const char *)TTML_ELEMENT_REGION) == 0)
            {
                NodeIndex = TTML_ELEMENT_REGION_INDEX;
            }
            else if (strcmp(ele_name, (const char *)TTML_ELEMENT_DIV) == 0)
            {
                NodeIndex = TTML_ELEMENT_DIV_INDEX;
            }
            else if (strcmp(ele_name, (const char *)TTML_ELEMENT_P) == 0)
            {
                NodeIndex = TTML_ELEMENT_P_INDEX;
            }
            else if (strcmp(ele_name, (const char *)TTML_ELEMENT_METADATA) == 0)
            {
                NodeIndex = TTML_ELEMENT_METADATA_INDEX;
            }
            else if (strcmp(ele_name, (const char *)TTML_ELEMENT_SPAN) == 0)
            {
                NodeIndex = TTML_ELEMENT_SPAN_INDEX;
            }
            else if (strcmp(ele_name, (const char *)TTML_ELEMENT_LAYOUT) == 0)
            {
                NodeIndex = TTML_ELEMENT_LAYOUT_INDEX;
            }
            else if (strcmp(ele_name, (const char *)TTML_ELEMENT_IMAGE) == 0)
            {
                NodeIndex = TTML_ELEMENT_IMAGE_INDEX;
            }
            else if (strcmp(ele_name, (const char *)TTML_ELEMENT_BODY) == 0)
            {
                NodeIndex = TTML_ELEMENT_BODY_INDEX;
            }
            else if (strcmp(ele_name, (const char *)TTML_ELEMENT_HEAD) == 0)
            {
                NodeIndex = TTML_ELEMENT_HEAD_INDEX;
            }
            else if (strcmp(ele_name, (const char *)TTML_ELEMENT_TITLE) == 0)
            {
                NodeIndex = TTML_ELEMENT_TITLE_INDEX;
            }
            else if (strcmp(ele_name, (const char *)TTML_ELEMENT_DESC) == 0)
            {
                NodeIndex = TTML_ELEMENT_DESC_INDEX;
            }
            else if (strcmp(ele_name, (const char *)TTML_ELEMENT_COPYRIGHT) == 0)
            {
                NodeIndex = TTML_ELEMENT_COPYRIGHT_INDEX;
            }
            else if (strcmp(ele_name, (const char *)TTML_ELEMENT_STYLING) == 0)
            {
                NodeIndex = TTML_ELEMENT_STYLING_INDEX;
            }
            else if (strcmp(ele_name, (const char *)TTML_ELEMENT_BREAK) == 0)
            {
                NodeIndex = TTML_ELEMENT_BREAK_INDEX;
            }
            else
            {
                NodeIndex = TTML_ELEMENT_INVALID_INDEX;
            }

            CAPPRES_PRINT_I(("Element Name[%s] Node Index[%d]", ele_name, NodeIndex));

            if ( NodeIndex != TTML_ELEMENT_INVALID_INDEX)
            {
                if (ns_uri != NULL)
                {
                    parse_ctx->ns_listItems[NodeIndex].NodeList = SYSTEMUTIL_XML_Document_getElementsByTagName(parse_ctx->doc,(const DOMString)parse_ctx->qualified_name);
                }
                else
                {
                    parse_ctx->ns_listItems[NodeIndex].NodeList = SYSTEMUTIL_XML_Document_getElementsByTagName(parse_ctx->doc,(const DOMString)ele_name);
                }

                parse_ctx->ns_listItems[NodeIndex].NodeCount = SYSTEMUTIL_XML_NodeList_length(parse_ctx->ns_listItems[NodeIndex].NodeList);

                if ((parse_ctx->ns_listItems[NodeIndex].NodeCount > 0) && (parse_ctx->ns_listItems[NodeIndex].currentNode < parse_ctx->ns_listItems[NodeIndex].NodeCount ))
                {
                    elementNode = SYSTEMUTIL_XML_NodeList_item(parse_ctx->ns_listItems[NodeIndex].NodeList, parse_ctx->ns_listItems[NodeIndex].currentNode);

                    if ( elementNode != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
                    {
                        while ((ele_atts[idx] != NULL) &&
                              (SYSTEM_STATUS_IS_OK(status)))
                        {
                            attr_name = ele_atts[idx];
                            attr_value = ele_atts[idx + 1U];

                            status = CAPPRES_TTML_XPAT_GetQualifiedName(&parse_ctx->ns_map,
                                                               attr_name,
                                                               &ns_uri,
                                                               parse_ctx->qualified_name,
                                                               sizeof(parse_ctx->qualified_name),
                                                               ttml_expat_separator);
                            if (SYSTEM_STATUS_IS_OK(status))
                            {
                                /* Note: if the attribute has a namespace e.g. microsoft:codec
                                 * then the attribute name is set to the qualified name
                                 * i.e. microsoft:codec. This is because we can't use the namespace
                                 * version of set attribute as the ixml load doc/parse routines do
                                 * not handle attributes with namespaces correctly which then causes
                                 * some of the unit tests to fail. This approach should be OK as
                                 * attributes with namespaces are uncommon.
                                 */

                                if (ns_uri != NULL)
                                {

                                    attrNode = SYSTEMUTIL_XML_Element_getAttributeNode((SYSTEMUTIL_XML_Element_t) elementNode,
                                                                    (const DOMString)parse_ctx->qualified_name);

                                    if (attrNode != SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE)
                                    {
                                        status = SYSTEMUTIL_XML_Element_removeAttributeNode((SYSTEMUTIL_XML_Element_t) elementNode,
                                                                    (SYSTEMUTIL_XML_Attr_t)attrNode,
                                                                    (SYSTEMUTIL_XML_Attr_t *) &retAttr);

                                        /*Free the removed attribute before setting new one.*/
                                        (void)SYSTEMUTIL_XML_Attr_free(retAttr);

                                        if (SYSTEM_STATUS_IS_OK(status))
                                        {
                                            status = SYSTEMUTIL_XML_Element_setAttributeNS(
                                                                    (SYSTEMUTIL_XML_Element_t)elementNode,
                                                                    (const DOMString)ns_uri,
                                                                    (const DOMString)parse_ctx->qualified_name,
                                                                    (const DOMString)attr_value);

                                            if (SYSTEM_STATUS_IS_OK(status))
                                            {
                                                CAPPRES_PRINT_I(("SetAttributeNS ns_uri[%s] qualified_name[%s] attr_value[%s]",
                                                                    ns_uri,
                                                                    parse_ctx->qualified_name,
                                                                    attr_value));
                                            }
                                            else
                                            {
                                                CAPPRES_PRINT_E(("Error in SetAttributeNS ns_uri[%s] qualified_name[%s] attr_value[%s]",
                                                                    ns_uri,
                                                                    parse_ctx->qualified_name,
                                                                    attr_value));
                                            }
                                        }
                                        else
                                        {
                                            CAPPRES_PRINT_E(("Error in removing the AttributeNode[%p] in Element[%p] retNode[%p]",
                                                                    attrNode,
                                                                    elementNode,
                                                                    retAttr));
                                        }
                                    }
                                }
                                else
                                {
                                    CAPPRES_PRINT_I(("attr_name[%s] ns_uri[%s] qualified_name[%s]",
                                                            attr_name,
                                                            ns_uri,
                                                            parse_ctx->qualified_name));
                                }

                                idx += 2U;
                            }
                            else
                            {
                                CAPPRES_PRINT_E(("Error in Getting the Qualified name attr_name[%s] ns_uri[%s] qualified name[%s]",
                                                        attr_name,
                                                        ns_uri,
                                                        parse_ctx->qualified_name));
                            }
                        }
                    }

                    parse_ctx->ns_listItems[NodeIndex].currentNode++;
                }

                if(parse_ctx->ns_listItems[NodeIndex].NodeList != SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE)
                {
                    (void) SYSTEMUTIL_XML_NodeList_free(parse_ctx->ns_listItems[NodeIndex].NodeList);
                    parse_ctx->ns_listItems[NodeIndex].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                }

            }
        }
    }

    CAPPRES_PRINT_FN_EXIT(("RootElementStartTagHandler"));
 }


/* The document passed in can be in any of the following forms:
 * Already we have the DOM2 model and insert the attributes
 * with the namespace by using the expat parser
 *
 */
SYSTEM_STATUS CAPPRES_HORI_SUBT_process_TTML_Namespace(SYSTEMUTIL_XML_Document_t Xml_Document,
                           const char *buffer)

{
    SYSTEM_STATUS ret_status = CAPPRES_STATUS_OK;
    XML_Parser parser;
    CAPPRES_TTML_XmlParse_Ctx parse_ctx;
    const XML_Memory_Handling_Suite *memsuite;
    uint32_t remaining_num_chars;
    const char *chunk_ptr;
    uint32_t chunk_size;
    uint32_t final_chunk = false;


    CAPPRES_PRINT_FN_ENTRY(("CAPPRES_HORI_SUBT_process_TTML_Namespace"));

    if(Xml_Document == SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
    {
        CAPPRES_PRINT_E(("Xml_Document is NULL"));
        ret_status = CAPPRES_STATUS_NULL_POINTER;
    }
    else
    {
        memsuite = CAPPRES_TTML_XPAT_GetSysMemSuite();

        parser = XML_ParserCreate_MM("UTF-8", memsuite, &ttml_expat_separator);

        if (parser == NULL)
        {
            CAPPRES_PRINT_E(("Failed to create parser"));
            ret_status = CAPPRES_STATUS_NULL_POINTER;
        }
        else
        {
            parse_ctx = cappres_Malloc(sizeof(*parse_ctx));

            if (parse_ctx == NULL)
            {
                CAPPRES_PRINT_E(("Failed to create parser context"));
                ret_status = CAPPRES_STATUS_NULL_POINTER;
            }
            else
            {
                memset(parse_ctx, 0, sizeof(*parse_ctx));

                parse_ctx->parser = parser;
                parse_ctx->priv = NULL;
                parse_ctx->num_item_containers = 0U;
                parse_ctx->prop_start_tag = false;
                parse_ctx->root_name = NULL;
                parse_ctx->root_ns = NULL;
                parse_ctx->ele = NULL;
                parse_ctx->prop = NULL;
                parse_ctx->text_node.buffer = NULL;
                parse_ctx->text_node.text_len = 0U;
                parse_ctx->ns_map.num_entries = 0U;
                parse_ctx->status = CAPPRES_STATUS_OK;
                parse_ctx->sub_nodes_depth = 0U;
                parse_ctx->doc = Xml_Document;

                /*GET STYLE list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_STYLE_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_STYLE_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_STYLE_INDEX].currentNode = 0U;

                /*GET Region list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_REGION_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_REGION_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_REGION_INDEX].currentNode = 0U;

                /*GET DIV list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_DIV_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_DIV_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_DIV_INDEX].currentNode = 0U;


                /*GET Page list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_P_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_P_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_P_INDEX].currentNode = 0U;

                /*GET metadata list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_METADATA_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_METADATA_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_METADATA_INDEX].currentNode = 0u;

                /*GET span list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_SPAN_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_SPAN_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_SPAN_INDEX].currentNode = 0u;

                /*GET layout list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_LAYOUT_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_LAYOUT_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_LAYOUT_INDEX].currentNode = 0u;

                /*GET image list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_IMAGE_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_IMAGE_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_IMAGE_INDEX].currentNode = 0u;

                /*GET Body list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_BODY_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_BODY_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_BODY_INDEX].currentNode = 0u;

                /*GET head list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_HEAD_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_HEAD_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_HEAD_INDEX].currentNode = 0u;

                /*GET title list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_TITLE_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_TITLE_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_TITLE_INDEX].currentNode = 0u;

                /*GET desc list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_DESC_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_DESC_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_DESC_INDEX].currentNode = 0u;

                /*GET copyright list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_COPYRIGHT_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_COPYRIGHT_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_COPYRIGHT_INDEX].currentNode = 0u;

                /*GET styling list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_STYLING_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_STYLING_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_STYLING_INDEX].currentNode = 0u;

                /*GET break list*/
                parse_ctx->ns_listItems[TTML_ELEMENT_BREAK_INDEX].NodeList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                parse_ctx->ns_listItems[TTML_ELEMENT_BREAK_INDEX].NodeCount = 0U;
                parse_ctx->ns_listItems[TTML_ELEMENT_BREAK_INDEX].currentNode = 0u;

                /*Reset the attribute namespaces */
                CAPPRES_TTML_InitAttributeNameSpaceEntry();

                /*Set the user data*/
                XML_SetUserData(parser, parse_ctx);

                /*Set the namespace handler so the we just look for the namespace element*/
                XML_SetNamespaceDeclHandler(parser,
                                            NamespaceDeclStart,
                                            NamespaceDeclEnd);
                /* Set handler so that we just look for the root element */
                XML_SetElementHandler(parser,
                                      RootElementStartTagHandler,
                                      NULL);

                /* When XML_Parse is called it copies the string passed
                 * in into an internal buffer. Therefore rather than
                 * passing in the complete document and thus allocating
                 * a large amount of memory we feed in the document a
                 * chunk at a time.
                 */

                chunk_ptr = buffer;

                remaining_num_chars = (int)strlen(buffer);

                if (remaining_num_chars == 0)
                {
                    parse_ctx->status = CAPPRES_STATUS_ERROR;
                }

                while (remaining_num_chars != 0)
                {
                    if (remaining_num_chars > PES_BUFFER_SIZE)
                    {
                        chunk_size = PES_BUFFER_SIZE;
                    }
                    else
                    {
                        chunk_size = remaining_num_chars;
                        final_chunk = true;
                    }

                    if (XML_Parse(parser, chunk_ptr, chunk_size,
                                  final_chunk) == XML_STATUS_ERROR)
                    {
                        parse_ctx->status = CAPPRES_STATUS_ERROR;

                        CAPPRES_PRINT_E(("Failed Expat parse : %s",
                                        XML_ErrorString(XML_GetErrorCode(parser))));

                        CAPPRES_PRINT_E(("At byte index %d (line %d column %d)",
                                        XML_GetCurrentByteIndex(parser),
                                        XML_GetCurrentLineNumber(parser),
                                        XML_GetCurrentColumnNumber(parser)));

                        break;
                    }

                    chunk_ptr += chunk_size;
                    remaining_num_chars -= chunk_size;
                }

                ret_status = parse_ctx->status;

                if (parse_ctx->text_node.buffer != NULL)
                {
                    (void)cappres_Free(parse_ctx->text_node.buffer);
                }

                TerminateParse(parse_ctx);

                (void)cappres_Free(parse_ctx);
            }

            XML_ParserFree(parser);
        }
    }

    CAPPRES_PRINT_FN_EXIT(("CAPPRES_HORI_SUBT_process_TTML_Namespace"));

    return ret_status;
}

SYSTEM_STATUS CAPPRES_TTML_XPAT_GetQualifiedName(const CAPPRES_TTML_NS_Map ns_map,
                                        const char *ns_uri_and_name,
                                        const char **ns_uri,
                                        char *qualified_name,
                                        size_t qualified_name_len,
                                        const char expat_separator)
{
    SYSTEM_STATUS ret_status = CAPPRES_STATUS_OK;
    const char *sep_pos;
    const char *ele_name;
    uint32_t ns_uri_len,ns_uri_name_len;
    int idx = 0;
    int indicator = 0;

    CAPPRES_PRINT_FN_ENTRY(("CAPPRES_TTML_XPAT_GetQualifiedName"));

    sep_pos = strchr(ns_uri_and_name, (int)expat_separator);

    if (sep_pos == NULL)
    {
        /* For attributes with no namespace the separator is absent and Expat
         * just provides the attribute name. */
        if(EOK != strncpy_s(qualified_name, qualified_name_len, ns_uri_and_name, qualified_name_len-1U))
        {
            CAPPRES_PRINT_E(("Failed to copy string %s",ns_uri_and_name));
            qualified_name[0] = '\0'; /* just adding nul terminor for safety */
        }
        *ns_uri = NULL;
    }
    else
    {

        /* find matching namespace URI.
         * We start at the end of our table and work backwards so that we
         * take the namespace declaration scope into account
         */
        ns_uri_name_len = strnlen_s(ns_uri_and_name,MAX_NS_URI_LEN);

        for (idx = (int)(ns_map->num_entries)-1; idx >= 0; --idx)
        {
            ns_uri_len = strnlen_s(ns_map->entry[idx].ns_uri,MAX_NS_URI_LEN);

            /*Compare only if the length matches as we want to compare the exact matching strings*/
//            if (ns_uri_len == ns_uri_name_len) //TTML:commented
            if (ns_uri_len <= ns_uri_name_len) //ns_uri_name_len is uri$attr_name. so compare if ns_uri_len less than or equal to ns_uri_name_len
            {
                if (EOK != strncmp_s(ns_uri_and_name, ns_uri_name_len, ns_map->entry[idx].ns_uri, ns_uri_len, &indicator))
                {
                    CAPPRES_PRINT_E(("Failed to compare strings"));
                }
                else if (indicator == 0)
                {
                    break;
                }
            }
        }

        if (idx >= 0)
        {

            ele_name = sep_pos + 1U;

            /* is this the default namespace? */
            if (ns_map->entry[idx].prefix[0] == '\0')
            {
                (void)snprintf(qualified_name, qualified_name_len,
                                "%s", ele_name);
            }
            else
            {
                (void)snprintf(qualified_name, qualified_name_len,
                                "%s:%s", ns_map->entry[idx].prefix, ele_name);
            }
            *ns_uri = ns_map->entry[idx].ns_uri;
        }
        else
        {
            CAPPRES_PRINT_E(("Namespace URI not found. Num ns_map entries = %d", ns_map->num_entries));
            *ns_uri = NULL;
            ret_status = CAPPRES_STATUS_OK;
        }
    }

    CAPPRES_PRINT_FN_EXIT(("CAPPRES_TTML_XPAT_GetQualifiedName"));

    return ret_status;
}

static void CAPPRES_TTML_InitAttributeNameSpaceEntry(void)
{
    if (attributeNSpaceURI.num_entries > 0)
    {
        memset ((char*)&attributeNSpaceURI, 0, sizeof(attributeNSpaceURI));
    }
}

