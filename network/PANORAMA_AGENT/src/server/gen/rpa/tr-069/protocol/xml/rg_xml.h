/* LICENSE_CODE JUNGO */

#ifndef _RG_XML_H_
#define _RG_XML_H_

#include <rg_types.h>
#define OS_INCLUDE_TIME
#include <os_includes.h>
#include <util/attrib.h>

typedef struct xml_t_tag xml_t;

/* create xml root node */
xml_t *xml_alloc(char *name);

/* Attach new_son as a son of xml. Free any previous son of xml. */
void xml_attach(xml_t **xml, xml_t *new_son);

/* Detach and return the son of xml. */
xml_t *xml_detach(xml_t **xml);

/* Single node functions */

/* Return son of node. */
xml_t **xml_get_son(xml_t **xml);

/* Return the next node. Used to scan arrays. */
xml_t **xml_get_next(xml_t **xml);

/* Return the next node, create a new one if needed. Used to create arrays. */
xml_t **xml_set_next(xml_t **xml, char *name);

void xml_append_str(xml_t **xml, char *str);

/* functions to get and set name of node */
char *xml_get_name(xml_t **xml);
void xml_set_name(xml_t **xml, char *name);

/* Tree path functions */
/* In all places, empty path refers to tree root. */

/* Get requested node, return pointer to the found set or NULL if the
 * node does not exist. */
xml_t **xml_get(xml_t **xml, char *path);

/* Get idx'th node having the same name as last path element. idx starts from
 * 0 (0 returns the first node). For example, the marked node will be
 * returned from 'xml_get_idx(xml, "A.B.C", 1)' on the following tree:
 *					A-node
 *					   |
 *					   v
 *		B-node <--  B-node
 *					   |
 *	   (returned)	  v
 *		C-node <--  C-node
 * Return pointer to the found set or NULL if the node does not exist. */
xml_t **xml_get_idx(xml_t **xml, char *path, int idx);

/* Get requested node, create node if needed. Return pointer to the node. */
xml_t **xml_set(xml_t **xml, char *path);

/* Same as xml_set(), but the final node is always added. For example:
 * Before call:
 *		A-node
 *		   |
 *		   v
 *		B-node
 * After calling xml_add(xml, "A.B"):
 *					A-node
 *					   |
 *					   v
 *		B-node <--  B-node
 */
xml_t **xml_add(xml_t **xml, char *name);

/* Free the entire tree. */
void xml_free(xml_t **xml);

/* Tree path setting */

/* The following functions are similar to their single node counterparts, but
 * the node is specified using a tree and path. Nodes may be created if needed
 * to reach the path.
 */

void xml_set_attrib(xml_t **xml, char *path, char *name, char *value);

/* Set string value of node. */
void xml_set_str(xml_t **xml, char *path, const char *str);

/* Set int value of node. */
void xml_set_int(xml_t **xml, char *path, int i);

/* Set unsigned int value of node. */
void xml_set_u32(xml_t **xml, char *path, u32 u);

/* Set boolean value of node. */
void xml_set_bool(xml_t **xml, char *path, int b);

/* Set date-time value of node. */
void xml_set_datetime(xml_t **xml, char *path, time_t t);

/* Set base64 value of node. */
void xml_set_base64(xml_t **xml, char *path, u8 *buf, int len);

/* tree path retrieval */

/* The following functions are similar to their single node counterparts, but
 * the node is specified using a tree and path.
 */

/* Get node's attribute with name name, NULL if not defined */
char *xml_get_attrib(xml_t **xml, char *path, char *name);

/* Get node's attribute object */
attrib_t **xml_get_attrib_p(xml_t **xml, char *path);

/* Get string value from node, empty string if not defined */
char *xml_get_str(xml_t **xml, char *path);

/* Get integer value from node, 0 if not defined */
int xml_get_int(xml_t **xml, char *path);

/* Get unsigned integer value from node, 0 if not defined */
u32 xml_get_u32(xml_t **xml, char *path);

/* Get boolean value from node, 0 if not defined */
int xml_get_bool(xml_t **xml, char *path);

/* Get date-time value from node, -1 if not defined (as time() system call). */
time_t xml_get_datetime(xml_t **xml, char *path);

/* Get base64 value from node; return a new buffer, which the client has to
 * free, and set *len to the buffer length. If value is not defined or is not
 * of type base64 - return NULL. */
u8 *xml_get_base64(xml_t **xml, char *path, int *len);

/* Full versions of the above functions. Set *err to 1 if error detected,
 * leave the value unchanged if not. 
 */
char *xml_get_str_full(xml_t **xml, char *path, int *err);
int xml_get_int_full(xml_t **xml, char *path, int *err);
u32 xml_get_u32_full(xml_t **xml, char *path, int *err);
int xml_get_bool_full(xml_t **xml, char *path, int *err);
time_t xml_get_datetime_full(xml_t **xml, char *path, int *err);
u8 *xml_get_base64_full(xml_t **xml, char *path, int *len, int *err);

/* Remove all namespace ns from element names. ns should contain the ':' as the
 * last character. */
void xml_remove_namespace(xml_t **xml, char *ns);

/* Serialize the entire tree, return the result, NULL terminated, string. The
 * string should be freed by the caller. */
#define xml_serialize( ppxml )  xml_serialize_with_decl( (ppxml), NULL, NULL, 0 )
char *xml_serialize_with_decl(xml_t **xml, const char *xml_decl, char* buf, size_t len);

/* Shorthand for common string operations. xml_t **xml should exist in current
 * context. */
#define XAV(path, str) xml_set_str(xml_add(xml, (path), (str)))

#define XSV(path, str) xml_set_str(xml, (path), (str))

#define XGV(path, str) xml_get_str(xml, (path), (str))

#define XML_DECL "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"

#define XML_XSI_NAME "xmlns:xsi"
#define XML_XSI_URL "http://www.w3.org/2001/XMLSchema-instance"
#define XML_XSD_NAME "xmlns:xsd"
#define XML_XSD_URL "http://www.w3.org/2001/XMLSchema"

#define XML_XSI "xsi:"
#define XML_TYPE XML_XSI "type"

#define XML_XSD "xsd:"
#define XML_TYPE_STRING XML_XSD "string"
#define XML_TYPE_INT XML_XSD "int"
#define XML_TYPE_UNSIGNED_INT XML_XSD "unsignedInt"
#define XML_TYPE_BOOLEAN XML_XSD "boolean"
#define XML_TYPE_DATETIME XML_XSD "dateTime"
#define XML_TYPE_BASE64 XML_XSD "base64"
#define XML_TYPE_HEXBINARY XML_XSD "hexBinary"

#endif

