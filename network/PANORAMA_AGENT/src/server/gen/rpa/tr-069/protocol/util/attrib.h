/* LICENSE_CODE JUNGO */
/* SYNC: rg/pkg/util/attrib.h <-> project/tools/util/attrib.h */

#ifndef _ATTRIB_H_
#define _ATTRIB_H_

/** @file
 * Attributes (name=value pairs) library.
 *
 * Matching is always done using the name field only.
 */

#include <stdarg.h>
#include <cc_config.h>

/** The 'attrib' structure (do not work with it directly, unless you know
 * what you're doing).
 */
typedef struct attrib_tag {
	struct attrib_tag *next;
	char *attrib;
	char *value;
	int value_len; /* if == -1 then value is a string */
	/* used for error messages, initialized by attrib_io API */
	char *filename;
	int lineno;
	int col;
} attrib_t;

/** Deep free the list of attributes in 'attrib'. */
void attrib_free(attrib_t **attrib);

/** Merge 'add' to the end of 'attrib'. 'add' is set to NULL and ceases to
 * exist as an independent object.
 */
attrib_t **attrib_merge(attrib_t **attrib, attrib_t **add);

/** Merge a copy of 'add' to the end of 'attrib'. Unlike attrib_merge(),
 * 'add' remains untouched. 'add' is assumed to be a single pair (not
 * a list).
 */
attrib_t **attrib_add(attrib_t **attrib, attrib_t *add);

/** Copy 'src' to 'attrib'. All previous data in 'attrib' is lost. */
attrib_t **attrib_cpy(attrib_t **attrib, attrib_t *src);

/** Add pairs from 'src' to 'attrib' according to the NULL terminated
 * list of names supplied.
 *
 * @param attrib The destination
 * @param src The source attrib object from which attribs will be copied
 * @param ... A NULL terminated list of names of attribs from 'src'
 */
attrib_t **attrib_cat_byname(attrib_t **attrib,
	attrib_t *src, ... /* char *name */);

/** Change the 'value' of an existing pair in 'attrib' according to 'name'.
 * If the pair with name 'name' is not found - add a new attrib_t to 'attrib'
 * containing 'name' and 'value'. 'name' and 'value' are strdup()ed, except for
 * attrib_set_len(), where value is memdup()ed.
 *
 * attrib_addset() will always add to 'attrib' regardless if 'name' already
 * exists.
 */

attrib_t **attrib_addset_len(attrib_t **attrib, char *name, char *value,
	int value_len);
attrib_t **attrib_set(attrib_t **attrib, char *name, char *value);
attrib_t **attrib_set_int(attrib_t **attrib, char *name, int value);
attrib_t **attrib_set_len(attrib_t **attrib, char *name, char *value,
	int value_len);
attrib_t **attrib_set_vprintf(attrib_t **attrib, char *name, char *fmt, 
	va_list ap)__attribute__((nonnull(4)));
attrib_t **attrib_set_printf(attrib_t **attrib, char *name, char *fmt, ...)
	__attribute__((__format__(__printf__, 3, 4)));

/* Add a NULL terminated list of name-value pairs to a given attrib. */
attrib_t **attrib_set_multi_ap(attrib_t **attrib, va_list ap);
attrib_t **attrib_set_multi(attrib_t **attrib, ...);

attrib_t **attrib_del(attrib_t **attrib, char *name);
attrib_t **attrib_addset(attrib_t **attrib, char *name, char *value);

/** Return whether a pair which matches 'name' exists. */
int attrib_exist(attrib_t **attrib, char *name);

/** Merge a copy of 'add' (which may be a list of attribs) to the end of
 * 'attrib'. 'add' remains untouched.
 */
attrib_t **attrib_cat(attrib_t **attrib, attrib_t *add);

/** Return a pointer to the first pair in 'attrib' which matches 'name'. */
attrib_t **attrib_get_p(attrib_t **attrib, char *name);

char **attrib_get_val_p(attrib_t **attrib, char *name);

/** Return a pointer to the pair following after the last pair in 'attrib'
 * which matches 'name'.
 */
attrib_t **attrib_get_p_after(attrib_t **attrib, char *name);

/** Return a pointer to the last attrib in 'attrib' which matches 'name'. */
attrib_t **attrib_get_p_last(attrib_t **attrib, char *name);

/** Return a pointer to the last pair in 'attrib'. */
attrib_t **attrib_get_p_end(attrib_t **attrib);

/** Return the value of the first pair in 'attrib' which matches 'name'. If
 * 'name' is not found, an empty string is returned.
 */
char *attrib_get(attrib_t **attrib, char *name);

/** Return the value of the first pair in 'attrib' which matches 'name'. If
 * 'name' is not found, the default 'def' string is returned.
 */
char *attrib_get_default(attrib_t **attrib, char *name, char *def);

/** Return the int value of the first pair in 'attrib' which matches 'name'. If
 * 'name' is not found, 0 is returned.
 */
int attrib_get_int(attrib_t **attrib, char *name);

/** Return the value of the first pair in 'attrib' which matches 'name'. If
 * 'name' is not found, NULL is returned.
 */
char *attrib_get_null(attrib_t **attrib, char *name);

/** Return the value of the first pair in 'attrib' which matches 'name', and
 * sets *value_len to value's length. If 'name' is not found, NULL is returned,
 * and *value_len is set to 0.
 */
char *attrib_get_len_null(attrib_t **attrib, char *name, int *value_len);

/** Return the value of the last pair in 'attrib' which matches 'name'. If
 * 'name' is not found, an empty string is returned.
 */
char *attrib_get_last(attrib_t **attrib, char *name);

/** Helper macros which assume there is a variable 'attrib_t attrib' in
 * scope.
 */

#define AGF(field) attrib_get(attrib, field)
#define AGFD(field, def) attrib_get_default(attrib, field, def)
#define AGFN(field) attrib_get_null(attrib, field)
#define AGFLN(field, value_len) attrib_get_len_null(attrib, field, value_len)
#define AGFI(field) attrib_get_int(attrib, field)
#define ASF(field, value) attrib_set(attrib, field, value)
#define ASFI(field, value) attrib_set_int(attrib, field, value)
#define ASF_printf(field, fmt, args...) \
	attrib_set_printf(attrib, field, fmt, ## args)
#define ASFL(field, value, value_len) attrib_set_len(attrib, field, value, \
	value_len)
#define ADF(field) attrib_del(attrib, field)
#define _AGF(attrib, field) attrib_get(attrib, field)
#define _AGFD(attrib, field, def) attrib_get_default(attrib, field, def)
#define _AGFN(attrib, field) attrib_get_null(attrib, field)
#define _AGFI(attrib, field) attrib_get_int(attrib, field)
#define _AGFLN(attrib, field, value_len) attrib_get_len_null(attrib, field, \
	value_len)
#define _ASF(attrib, field, value) attrib_set(attrib, field, value)
#define _ASFI(attrib, field, value) attrib_set_int(attrib, field, value)
#define _ASF_printf(attrib, field, fmt, args...) \
	attrib_set(attrib, field, fmt, ## args)
#define _ASFL(attrib, field, value, value_len) attrib_set_len(attrib, field, \
	value, value_len)
#define _ADF(attrib, field) attrib_del(attrib, field)

/** Copy a subset of 'src' to 'attrib' according to names. */
attrib_t **attrib_setcpy_byname_ap(attrib_t **attrib, attrib_t *src,
	char *name, va_list ap)__attribute__((nonnull(4)));

/** Copy a subset of 'src' to 'attrib' according to names in the NULL
 * terminated list of names.
 */
attrib_t **attrib_setcpy_byname(attrib_t **attrib, attrib_t *src,
	char *name, ... /* char *name2, char *name3, NULL */);

/** Copy all pairs in 'src' to 'attrib'. */
attrib_t **attrib_setcpy(attrib_t **attrib, attrib_t *src);

/** Delete pairs matching the names in 'ap' from 'attrib'. */
attrib_t **attrib_del_byname_ap(attrib_t **attrib, char *name, va_list ap)
	__attribute__((nonnull(3)));

/** Delete pairs matching the names in the NULL terminated list of names
 * from 'attrib'.
 */
attrib_t **attrib_del_byname(attrib_t **attrib, char *name,
	... /* char *name1, char *name2, NULL */);

#endif

