#ifndef __CAPPRES_SUBT_TRACK_TTML_PARSER_H__
#define __CAPPRES_SUBT_TRACK_TTML_PARSER_H__

#include "cappres_horizontal_subt_TTML.h"

/** Maximum supported length of namespace URI */
#define MAX_NS_URI_LEN 80U

/** Namespace declarations can have nested scope. This defines the maximum
 *  supported depth of the namespace 'stack' */
#define MAX_NS_MAP_ENTRIES 20U

/** Maximum supported length of namespace prefix */
#define MAX_NS_PREFIX_LEN 10U


/** Namespace table entry. Maps namespace URI to its corresponding prefix */
typedef struct CAPPRES_TTML_NS_Map_Entry_tag
{
    char ns_uri[MAX_NS_URI_LEN];
    char prefix[MAX_NS_PREFIX_LEN];
}CAPPRES_TTML_NS_Map_Entry_Rec;

typedef CAPPRES_TTML_NS_Map_Entry_Rec *CAPPRES_TTML_NS_Map_Entry;

/** Namespace map used to record namespace URI and corresponding prefix */
typedef struct CAPPRES_TTML_NS_Map_tag
{
    CAPPRES_TTML_NS_Map_Entry_Rec entry[MAX_NS_MAP_ENTRIES];
    uint32_t num_entries;
}CAPPRES_TTML_NS_Map_Rec;

typedef CAPPRES_TTML_NS_Map_Rec *CAPPRES_TTML_NS_Map;

void CAPPRES_HORI_SUBT_process_TTML_doc(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Document_t Xml_Document);

#endif /* __CAPPRES_SUBT_TRACK_TTML_PARSER_H__ */
