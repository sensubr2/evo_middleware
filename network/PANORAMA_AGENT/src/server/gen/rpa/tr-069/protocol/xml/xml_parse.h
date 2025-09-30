/* LICENSE_CODE JUNGO */

#ifndef _XML_PARSE_H_
#define _XML_PARSE_H_

#include "rg_xml.h"

typedef struct xml_parse_t_tag xml_parse_t;

typedef enum {
	XML_PARSE_STRIP_NAME_SPACES = 1, /* strip name spaces from element names
					  * and all attributes. */
} xml_parse_flags_t;

/* Create a new parser. The results will be stored in *xml. */
xml_parse_t *xml_parse_open(xml_t **xml, xml_parse_flags_t flags);

/* Parse XML message in input buffer, and create the result in *xml. This
 * function may be called several times, if the XML message is received in
 * chunks. Final call should be with len=0.
 * Returns 0 on success, -1 otherwise (in which case the xml is freed by the
 * function).
 */
int xml_parse_buf(xml_parse_t *xml_parse, char *buf, int len);

/* Close the parser. The created XML tree is not freed. */
void xml_parse_close(xml_parse_t *xml_parse);

/* Parse a single string into xml_t tree */
xml_t *xml_parse_string(char *str, int len, xml_parse_flags_t flags);

#endif

