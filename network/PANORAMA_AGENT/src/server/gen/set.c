/* LICENSE_CODE JUNGO */
/* SYNC: rg/pkg/util/set.c <-> project/tools/util/set.c */

#define OS_INCLUDE_STD
#define OS_INCLUDE_STRING
#define OS_INCLUDE_INET
#include <strings.h>
#include <stdlib.h>
#include <stdarg.h>
#include <ctype.h>

#include "set.h"
#include "set_port.h"
#include "pan_common.h"


/* FIXME: temporary */
#define ARBITRARY_MASK 1

#define SET_PARSE_BUF_SIZE 128

static int set_merge_sets_mask_recursive(set_t **to_set, mask_t to_mask,
	set_t **from_set, mask_t from_mask);
static int set_layer_count(mask_t mask);
static void set_mask_to_root(set_t *set, mask_t mask);
static set_t *set_alloc_one(char *value);
static void set_free_one(set_t *set);
static int set_free_mask_recursive(set_t **set, mask_t mask);
static set_t **set_add_son_mask_ordered(set_t **set, mask_t mask, set_t **prev_son, char *value, int (*cmp)(char *, char *));
static set_t **set_add_son_mask(set_t **set, mask_t mask, char *value);
static void set_free_sons_mask(set_t **set, mask_t mask);
static void set_free_sons(set_t **set);
static set_t *set_dup_one(set_t *org_set, mask_t mask);
static set_t *set_dup_mask_recursive(set_t *set, mask_t mask, set_t *parent);
static int set_path_unescape(char *path, char *dst);
static set_t **set_get_or_set_mask(set_t **set, mask_t mask, char *path, int is_get);
static set_t **set_get_topmost_son(set_t **set, mask_t mask);
static int build_is_special_char(int c, int flag);
static void set_write_print_char(char *buf, int count, int c);
static int set_write_recursive_mask(set_t **set, mask_t mask, char *buf, int depth, int new_line, int is_dos);
static char *do_set_write_alloc_mask(set_t **set, mask_t mask, int is_dos);
static char *set_write_alloc_mask(set_t **set, mask_t mask);
static char *set_write_alloc_dos_mask(set_t **set, mask_t mask);
static char *set_read_value_alloc(char *buf, int *len);
static char *set_read_recursive_mask(set_t **set, mask_t mask, set_t *parent, char *buf);
static int set_read_sanity_check(char *buf);
static set_t *set_read_mask(char *buf, mask_t mask);
static int set_compare_mask_recursive(set_t **set, mask_t mask_a, mask_t mask_b);
static int set_compare_sets_mask_recursive(set_t **set_a, mask_t mask_a, set_t **set_b, mask_t mask_b);
static int set_copy_sets_mask_recursive(set_t **to_set, mask_t to_mask, set_t **from_set, mask_t from_mask, int is_in_merge);
static void set_copy_sets_mask(set_t **to_set, set_t **from_set, mask_t from_mask);
static int is_property_node(set_t *set);
static void set_merge_mask_recursive(set_t **set, mask_t to_mask, mask_t from_mask);
static set_t **set_set_str_mask_ordered(set_t **set, mask_t mask, char *value, int (*cmp)(char *, char *));
static set_t **set_set_int_mask_ordered(set_t **set, mask_t mask, int value, int (*cmp)(char *, char *));
static set_t **set_set_int_mask(set_t **set, mask_t mask, int value);
static void find_free_index(set_t ***set_idx, mask_t mask, int *last);
static void _set_swap_mask(set_t **set, mask_t mask, char *son1, char *son2, int swap_values);
static void shift_indices_up(set_t **set, mask_t mask, int start_from, int free_slot);
static set_t **set_index_add_new_set(set_t **set, mask_t mask, set_t *parent, int idx);
static char *vset_path_create(char delim, const char *first, va_list ap);
static set_t **vset_get_path_create_mask(set_t **root, mask_t mask, char *first, va_list ap);
static set_t **vset_set_path_create_mask(set_t **root, mask_t mask, char *first, va_list ap);
static void set_print_tree_mask_recursive(set_t **set, mask_t mask, int tab);


/* Static buffer used by set_get() and set_set_path_mask() */
static char set_short_buf[SET_PARSE_BUF_SIZE];

/* Represent a node in the 'set' tree. */
struct set_t_tag {
	char *value;
	mask_t mask; /* Specifies which layers (bits) this node belongs to */
	set_t *next; /* Sibling list */
	set_t *son; /* Leftmost son */
	set_t *parent;
};

/* Represent a single element in a stack of masks. */
typedef struct mask_stack_t_tag {
	struct mask_stack_t_tag *next;
	mask_t read;
	mask_t write;
} mask_stack_t;

/* The default read/write masks. The initial element of the stack of masks
 * cannot be popped. */
static mask_stack_t def_mask = { NULL, ARBITRARY_MASK, ARBITRARY_MASK };

/* The global stack of masks */
static mask_stack_t *mask_stack = &def_mask;

/* Accessors to the current (top-most) element in stack of masks */
#define CURR_READ_MASK (mask_stack->read)
#define CURR_WRITE_MASK (mask_stack->write)

void set_mask_push(mask_t read_mask, mask_t write_mask)
{
	mask_stack_t *n = (mask_stack_t *)malloc_e(sizeof(*n));

	n->read = read_mask;
	n->write = write_mask;
	n->next = mask_stack;
	mask_stack = n;
}

void set_mask_pop(void)
{
	mask_stack_t *d;

	if (mask_stack == &def_mask)
	rg_error(LPANIC, "Cannot pop set mask stack beyond the default entry");
	d = mask_stack;
	mask_stack = mask_stack->next;
	PANOS_VFree(d);
}

/* The list of all registered layers */
static mask_t layers;

/* Count how many layers are contained within the given mask. */
static int set_layer_count(mask_t mask)
{
	int count = 0;

	for (; mask; mask >>= 1)
	{
	if (mask & 1)
		count++;
	}

	return count;
}

mask_t set_layer_register(void)
{
	int shift;
	mask_t layer = 0;

	/* Find an unused bit in 'layers'. Set its value from 0 to 1. */
	for (shift = 0; shift < sizeof(mask_t); shift++)
	{
	layer = 1 << shift;
	if (!(layers & layer))
	{
		/* An unused "slot" was found. */
		layers |= layer;
		break;
	}
	}

	if (shift == sizeof(mask_t))
	rg_error(LPANIC, "Too many assigned set layers");

	return layer;
}

void set_layer_unregister(mask_t layer)
{
	layers &= ~layer;
}

/* Add the given mask to the given set and to all its ancestors. */
static void set_mask_to_root(set_t *set, mask_t mask)
{
	for (; set && (set->mask & mask) != mask; set = set->parent)
		 set->mask |= mask;
}

/* Internal constructor. Create a 'set' with a given value. Do not set mask. */
static set_t *set_alloc_one(char *value)
{
	set_t *tmp;

	if (!value)
	return NULL;

	tmp = (set_t *)zalloc_e(sizeof(set_t));
	setport_str_cpy(&tmp->value, value);
	return tmp;
}

set_t *set_alloc_mask(char *value, mask_t mask)
{
	set_t *tmp;

	if (!(tmp = set_alloc_one(value)))
	return NULL;
	tmp->mask = mask;
	return tmp;
}

set_t *set_alloc(char *value)
{
	return set_alloc_mask(value, CURR_WRITE_MASK);
}

/* Free the given set (shallow - without updating the parent, sons or siblings).
 * Assume that 'set' is not NULL. Use this function carefully, since if used on
 * a complex tree it might corrupt the data structure. */
static void set_free_one(set_t *set)
{
	PANOS_VFree(set->value);
	PANOS_VFree(set);
}

/* Internal recursive implementation of set_free_mask() */
static int set_free_mask_recursive(set_t **set, mask_t mask)
{
	set_t **s, *d;

	/* Recursively purge sons of the given mask. */
	s = &(*set)->son;
	while (*s)
	{
	if (!((*s)->mask & mask) || !set_free_mask_recursive(s, mask))
		s = &(*s)->next;
	}

	/* Mask out the given set. */
	(*set)->mask &= ~mask;

	if ((*set)->mask)
	return 0;

	/* Physically free 'set' if not referenced by any layer. */
	d = *set;
	*set = (*set)->next;
	set_free_one(d);
	return 1;
}

int set_free_mask(set_t **set, mask_t mask)
{
	if (!set || !*set || !((*set)->mask & mask))
	return 0;

	return set_free_mask_recursive(set, mask);
}

void set_free(set_t **set)
{
	set_free_mask(set, CURR_WRITE_MASK);
}

/* Add a son for a given set, in the given mask (if the son already exists, the
 * mask is added to it). Assume that 'value' is not empty.
 * There are three ways to insert a new son node:
 * - Use a comparison function ('cmp') that determines where to insert the new
 *   son.
 * - Insert at the end of the list of sons ('prev_son' should be NULL).
 * - Insert after a given son ('prev_son' is not NULL).
 *
 * Return:
 * The added son.
 */
static set_t **set_add_son_mask_ordered(set_t **set, mask_t mask,
	set_t **prev_son, char *value, int (*cmp)(char *, char *))
{
	set_t **s;
	int add_sorted = 0;

	/* Search for a son with key ('value') as given. */
	for (s = &(*set)->son; *s; s = &(*s)->next)
	{
	if (!strcmp((*s)->value, value))
		break;

	if (cmp && cmp((*s)->value, value) > 0)
	{
		add_sorted = 1;
		break;
	}
	}

	/* Check if a new son node should be created. */
	if (!*s || add_sorted)
	{
	set_t *n;

	if (prev_son)
		s = &(*prev_son)->next;

	n = set_alloc_one(value);
	n->parent = *set;
	n->next = *s;
	*s = n;
	}

	/* Add the requested mask. */
	(*s)->mask |= mask;
	return s;
}

static set_t **set_add_son_mask(set_t **set, mask_t mask, char *value)
{
	return set_add_son_mask_ordered(set, mask, NULL, value, NULL);
}

static set_t **set_add_son(set_t **set, char *value)
{
	return set_add_son_mask(set, CURR_WRITE_MASK, value);
}

/* Purge the given mask view for all sons of 'set'. */
static void set_free_sons_mask(set_t **set, mask_t mask)
{
	set_t **s = &(*set)->son;

	while (*s)
	{
	if (!set_free_mask(s, mask))
		s = &(*s)->next;
	}
}

static void set_free_sons(set_t **set)
{
	return set_free_sons_mask(set, CURR_WRITE_MASK);
}

/* Duplicate a 'set' node (shallow - allocate and duplicate value. Sons and
 * siblings are not duplicated). Assume that 'org_set' is not NULL, and is found
 * within the given view (i.e. org_set->mask&mask is true).
 * The duplicated set mask will be the same mask as of the original, within the
 * given view (i.e. will be org_set->mask&mask).
 *
 * Return:
 * A pointer to duplicate set or NULL upon failure (the only failure is
 * in case original set has a NULL value field - not likely to happen).
 */
static set_t *set_dup_one(set_t *org_set, mask_t mask)
{
	set_t *n;

	if (!(n = set_alloc_one(org_set->value)))
	return NULL;
	n->mask = org_set->mask & mask;
	return n;
}

/* Internal recursive implementation of set_dup_mask(). Duplicate whatever
 * found in the given set under the given view.
 * Assume that 'set' is not NULL. Assume 'set' is within the given view.
 *
 * Return:
 * A pointer to the duplicated set, or NULL upon failure.
 */
static set_t *set_dup_mask_recursive(set_t *set, mask_t mask, set_t *parent)
{
	set_t *n;
	set_t *sf, **st; /* Iterators: sf - son from, st - son to */

	if (!(n = set_dup_one(set, mask)))
	return NULL;

	n->parent = parent;

	/* Recursively duplicate sons of 'set' (that are within the given view). */
	for (sf = set->son, st = &n->son; sf; sf = sf->next)
	{
	if (!(sf->mask & mask))
		continue;

	*st = set_dup_mask_recursive(sf, mask, n);
	if (!*st)
	{
		set_free_mask(&n, mask);
		return NULL;
	}
	st = &(*st)->next;
	}
	return n;
}

set_t *set_dup_mask(set_t **set, mask_t mask)
{
	if (!set || !*set || !((*set)->mask & mask))
	return NULL;
	return set_dup_mask_recursive(*set, mask, NULL);
}

set_t *set_dup(set_t **set)
{
	return set_dup_mask(set, CURR_READ_MASK);
}

/* Create a formatted copy of 'path' in 'dst' buffer.
 * The result is a concatenation of path keys, with a single '\0' delimiting
 * between keys:
 * - '/' separator is converted into '\0' separator.
 *   Multiple adjacent '/' separators are treated as a single separator.
 * - '/' separator(s) at the beginning of path are meaningless (skipped).
 * - '\\' is treated as escaping character.
 * The entire buffer is terminated with additional '\0' (past '\0' of the last
 * key).
 * Note: assume 'dst' size is at least one byte more than path. */
static int set_path_unescape(char *path, char *dst)
{
	char *src = path;

	for (; *src=='/'; src++);

	for (; *src; src++, dst++)
	{
	if (*src=='/')
	{
		*dst = 0;
		/* Eat multiple slashes (a//b/c == a/b/c). */
		for (; *(src + 1)=='/'; src++);

		continue;
	}
	if (*src=='\\')
	{
		src++;
		if (!*src)
		return -1;
	}

	*dst = *src;
	}

	*dst++ = 0;
	*dst = 0;
	return 0;
}

static set_t **set_get_or_set_mask(set_t **set, mask_t mask, char *path,
	int is_get)
{
	set_t **set_idx = NULL;
	char *buf = set_short_buf, *unescaped_path;
	int path_len;

	if (!set || !*set || !path)
	return NULL;

	path_len = strlen(path);
	if (path_len >= sizeof(set_short_buf) - 2)
	buf = malloc_e(path_len + 2);

	/* Unescape the given path to a '\0' terminated version, into 'buf'. */
	if (set_path_unescape(path, buf))
	goto Exit;

	if (!is_get)
	set_mask_to_root(*set, mask);

	for (set_idx = set, unescaped_path = buf; *unescaped_path;
	unescaped_path += strlen(unescaped_path) + 1)
	{
	if (is_get)
	{
		for (set_idx = set_get_son_mask(set_idx, mask, 0);
		set_idx && strcmp((*set_idx)->value, unescaped_path);
		set_idx = set_get_next_mask(set_idx, mask));

		if (!set_idx)
		goto Exit;
	}
	else
		set_idx = set_add_son_mask(set_idx, mask, unescaped_path);
	}

Exit:
	if (buf != set_short_buf)
	PANOS_VFree(buf);
	return set_idx;
}

set_t **set_set_mask(set_t **set, mask_t mask, char *path)
{
	return set_get_or_set_mask(set, mask, path, 0);
}

set_t **set_set(set_t **set, char *path)
{
	return set_set_mask(set, CURR_WRITE_MASK, path);
}

set_t **set_set_path_str(set_t **set, char *path, char *value)
{
	set_t **p;

	if (!value || !(p = set_set(set, path)))
	return NULL;
	set_free_sons(p);
	return set_add_son(p, value);
}

set_t **set_set_path_u32(set_t **set, char *path, uint32_t value)
{
	return set_set_path_str(set, path, setport_u32toa(value));
}

set_t **set_set_path_int(set_t **set, char *path, int value)
{
	return set_set_path_str(set, path, setport_itoa(value));
}

set_t **set_set_path_flag(set_t **set, char *path, int flag)
{
	return set_set_path_str(set, path, flag ? "1" : "0");
}

#if 0 //ielran: this function is not needed
set_t **set_set_path_ip(set_t **set, char *path, struct in_addr ip)
{
	return set_set_path_str(set, path, inet_ntoa(ip));
}
#endif

void set_set_path_bin(set_t **set, char *path, int len, uint8_t *bin)
{
	char *hex;
	int hexlen = len*2+1;

	hex = (char *)malloc_e(hexlen);
	setport_bin_2_hex(hex, bin, len);
	set_set_path_str(set, path, hex);
	PANOS_VFree(hex);
}

/* Helper. Given a property node, find its "value son" (among sons "viewed"
 * by the given mask) in the top-most layer. Assume that only one such son
 * exists (there cannot be multiple data values to a property located at a
 * single layer). Used by value extraction functions, such as set_son_get_str(),
 * set_get_path_str() and similar. */
static set_t **set_get_topmost_son(set_t **set, mask_t mask)
{
	set_t **s, **top = NULL;

	/* Traverse sons of 'set'. Among those "viewed" by the given mask, find the
	 * one with highest mask value. */
	for (s = &(*set)->son; *s; s = &(*s)->next)
	{
		if (!((*s)->mask & mask))
		continue;
	if (!top || (*s)->mask > (*top)->mask)
		top = s;
	}
	return top;
}

char *set_get_value_mask(set_t **set, mask_t mask)
{
	if (!set || !*set || !((*set)->mask & mask))
	return NULL;
	return (*set)->value;
}

char *set_get_value(set_t **set)
{
	return set_get_value_mask(set, CURR_READ_MASK);
}

int set_get_int(set_t **set)
{
	char *val = set_get_value(set);
	return val ? atoi(val) : 0;
}

set_t **set_get_mask(set_t **set, mask_t mask, char *path)
{
	return set_get_or_set_mask(set, mask, path, 1);
}

set_t **set_get(set_t **set, char *path)
{
	return set_get_mask(set, CURR_READ_MASK, path);
}

set_t **set_get_case_byname(set_t **set, char *path, char *value)
{
	return set_get_byname_case_aware(set, path, value, 0);
}

set_t **set_get_byname(set_t **set, char *path, char *value)
{
	return set_get_byname_case_aware(set, path, value, 1);
}

set_t **set_get_byname_case_aware(set_t **set, char *path, char *value,
	int case_sensitive)
{
	set_t **s;
	int (*compare_func)(const char *, const char *);

	if (!set || !*set || !path || !*path || !value || !*value)
	return NULL;

	compare_func = case_sensitive ? strcmp : strcasecmp;

	for (s = set_get_son(set, 0); s; s = set_get_next(s))
	{
	if (!compare_func(set_get_path_strz(s, path), value))
		return s;
	}

	return NULL;
}

char *set_get_path_str(set_t **set, char *path)
{
	return set_son_get_str(set_get(set, path));
}

char *set_get_path_strz(set_t **set, char *path)
{
	return set_son_get_strz(set_get(set, path));
}

uint32_t set_get_path_u32(set_t **set, char *path)
{
	return set_son_get_u32(set_get(set, path));
}

int set_get_path_int(set_t **set, char *path)
{
	return set_son_get_int(set_get(set, path));
}

int set_get_path_flag(set_t **set, char *path)
{
	return set_get_path_int(set, path);
}

#if 0 //ielran: this function is not needed
struct in_addr set_get_path_ip(set_t **set, char *path)
{
	struct in_addr ip;

	if (!inet_aton(set_get_path_strz(set, path), &ip))
	ip.s_addr = 0;

	return ip;
}
#endif

#if 0 //ylevi: those functions are not needed
ether_mac_t set_get_path_mac(set_t **set, char *path)
{
	ether_mac_t *set_mac = atomac(set_get_path_str(set, path));
	ether_mac_t mac = {};

	if (set_mac)
	memcpy(&mac, set_mac, sizeof(ether_mac_t));

	return mac;
}

void set_set_path_mac(set_t **set, char *path, ether_mac_t *mac)
{
	set_set_path_str(set, path, mactoa(mac));
}
#endif

int set_get_path_bin_len(set_t **set, char *path)
{
	int hexlen;

	hexlen = strlen(set_get_path_strz(set, path));
	if (hexlen%2)
	return 0;
	return hexlen/2;
}

uint8_t *set_get_path_bin_buf(set_t **set, char *path, uint8_t *bin)
{
	setport_hex_2_bin(bin, set_get_path_bin_len(set, path), set_get_path_strz(set,
	path));
	return bin;
}

set_t **set_get_next_mask(set_t **set, mask_t mask)
{
	if (!set || !*set)
		return NULL;
	/* Find the next sibling of 'set' that is "viewed" by the mask. */
	while (*(set = &(*set)->next) && !((*set)->mask & mask));
	return *set ? set : NULL;
}

set_t **set_get_next(set_t **set)
{
	return set_get_next_mask(set, CURR_READ_MASK);
}

set_t **set_get_son_mask(set_t **set, mask_t mask, int n)
{
	int idx = 0;
	set_t **set_idx;

	if (!set || !*set || !((*set)->mask & mask))
	return NULL;

	/* Make sure the iteration starts from the first son that is "viewed" by
	 * the mask. */
	set_idx = &(*set)->son;
	if (*set_idx && !((*set_idx)->mask & mask))
	set_idx = set_get_next_mask(set_idx, mask);
	for (; set_idx && *set_idx && idx != n;
	set_idx = set_get_next_mask(set_idx, mask), idx++);

	return set_idx && *set_idx ? set_idx : NULL;
}

set_t **set_get_son(set_t **set, int n)
{
	return set_get_son_mask(set, CURR_READ_MASK, n);
}

int set_get_nsons_mask(set_t **set, mask_t mask)
{
	int nsons = 0;
	set_t **iter;

	/* Count how many sons of 'set' are "viewed" by given mask. */
	for (iter = set_get_son_mask(set, mask, 0); iter;
	iter = set_get_next_mask(iter, mask))
	{
	nsons++;
	}
	return nsons;
}

int set_get_nsons(set_t **set)
{
	return set_get_nsons_mask(set, CURR_READ_MASK);
}

char *set_son_get_str_mask(set_t **set, mask_t mask)
{
	set_t **son;

	if (!set || !*set)
	return NULL;
	son = set_get_topmost_son(set, mask);
	return son ? (*son)->value : NULL;
}

char *set_son_get_str(set_t **set)
{
	return set_son_get_str_mask(set, CURR_READ_MASK);
}

char *set_son_get_strz(set_t **set)
{
	char *ret = set_son_get_str(set);

	return ret ? ret : "";
}

uint32_t set_son_get_u32(set_t **set)
{
	char *val;

	val = set_son_get_str(set);
	return val ? strtoul(val, NULL, 10) : 0;
}

int set_son_get_int(set_t **set)
{
	char *val;

	val = set_son_get_str(set);
	return val ? atoi(val) : 0;
}

#define SPECIAL_CHAR_TO_AMP_HEX 1
#define SPECIAL_AMP_HEX_TO_CHAR 2
#define SPECIAL_CHAR_SIZE 3

static int build_is_special_char(int c, int flag)
{
	switch (flag)
	{
	case SPECIAL_CHAR_TO_AMP_HEX:
	if (c > 126 || c < 32 || c == '(' || c == ')' || c == '&' || c == ';'
		|| c == '\'' || c == '\"' || c == '\\')
		return 1;
	break;
	case SPECIAL_AMP_HEX_TO_CHAR:
	if (c == '&')
		return 1;
	break;
	}

	return 0;
}

int set_write_special_chars(char *str, char *buf)
{
	int special, len;

	for (special = 0, len = 0; *str; str++, len++)
	{
	if (build_is_special_char(*str, SPECIAL_CHAR_TO_AMP_HEX))
	{
		special++;
		if (buf)
		{
		snprintf(buf, SPECIAL_CHAR_SIZE + 2, "&%02x;",
			(unsigned char)*str);
		buf += SPECIAL_CHAR_SIZE + 1;
		}
	}
	else
	{
		if (buf)
		*buf++ = *str;
	}
	}
	len += SPECIAL_CHAR_SIZE * special;

	return len;
}

static void set_write_print_char(char *buf, int count, int c)
{
	if (!buf || count < 0)
	return;

	for (; count; count--) /* Print characters. */
	*buf++ = c;
}

/* Set tree serializing into 'buf'. If 'buf' is NULL, calculate the needed space
 * for serializing. 'new_line' specifies whether to print a new line upon EOL.
 * 'is_dos' specifies whether to print '\r' before '\n'.
 *
 * Return:
 * The number of characters written. */
static int set_write_recursive_mask(set_t **set, mask_t mask, char *buf,
	int depth, int new_line, int is_dos)
{
	set_t **son;
	int len, buf_size;

	if (!set)
	return -1;
	if (!*set || !((*set)->mask & mask))
	return 0;
	set_write_print_char(buf, depth, ' ');
	if (buf)
	{
	buf += depth;
	*buf++ = '('; /* Print the open braces. */
	}
	buf_size = depth + 1; /* For char + open braces */
	/* Open braces + set value. */
	len = set_write_special_chars((*set)->value, buf);
	if (buf)
	buf += len;
	buf_size += len;
	son = &(*set)->son;
	if (!*son)
	goto Exit; /* No sons - end set with ')\n'. */
	/* If only one son, print it in the same line. */
	if (!(*son)->next && !(*son)->son)
	{
	len = set_write_recursive_mask(son, mask, buf, 0, 0, is_dos);
	if (buf)
		buf += len;
	buf_size += len;
	goto Exit;
	}
	if (buf)
	{
	if (is_dos)
		*buf++ = '\r';
	*buf = '\n'; /* There is more than one son - write new line. */
	buf++;
	}
	if (is_dos)
	buf_size++;
	buf_size++;
	for (; *son; son = &(*son)->next)
	{
	len = set_write_recursive_mask(son, mask, buf, depth + 2, new_line,
		is_dos);
	if (buf)
		buf += len;
	buf_size += len;
	}
	if (buf)
	{
	set_write_print_char(buf, depth, ' ');
	buf += depth;
	}
	buf_size += depth;

Exit:
	if (buf)
	*buf++ = ')';
	buf_size++;
	if (new_line)
	{
	if (buf)
	{
		if (is_dos)
		*buf++ = '\r';
		*buf++ = '\n';
	}
	if (is_dos)
		buf_size++;
	buf_size++;
	}
	return buf_size;
}

static char *do_set_write_alloc_mask(set_t **set, mask_t mask, int is_dos)
{
	char *buf;
	int len;

	if (!set || !*set)
	return NULL;

	/* Calculate the required buffer length. */
	len = set_write_recursive_mask(set, mask, NULL, 0, 1, is_dos);
	if (len <= 0)
	return NULL;

	buf = (char *)zalloc_e(len + 1);

	if (set_write_recursive_mask(set, mask, buf, 0, 1, is_dos) < 0)
	{
	PANOS_VFree(buf);
	return NULL;
	}

	return buf;
}

static char *set_write_alloc_mask(set_t **set, mask_t mask)
{
	return do_set_write_alloc_mask(set, mask, 0);
}

static char *set_write_alloc_dos_mask(set_t **set, mask_t mask)
{
	return do_set_write_alloc_mask(set, mask, 1);
}

char *set_write_alloc(set_t **set)
{
	return set_write_alloc_mask(set, CURR_READ_MASK);
}

char *set_write_alloc_dos(set_t **set)
{
	return set_write_alloc_dos_mask(set, CURR_READ_MASK);
}

char *set_read_special_chars_alloc(char *buf, int len)
{
	int special, i, new_len;
	char *str, *idx, *tmp;
	char amp_hex_buf[SPECIAL_CHAR_SIZE];

	for (special = 0, i = 0; i < len; i++)
	{
	if (build_is_special_char(buf[i], SPECIAL_AMP_HEX_TO_CHAR))
		special++;
	}
	amp_hex_buf[SPECIAL_CHAR_SIZE - 1] = 0;
	new_len = len - SPECIAL_CHAR_SIZE * special;
	str = (char *)zalloc_e(new_len + 1);
	for (idx = str, tmp = buf + len; buf < tmp; buf++, idx++)
	{
	if (build_is_special_char(*buf, SPECIAL_AMP_HEX_TO_CHAR))
	{
		buf++; /* To avoid '&' */
		strncpy(amp_hex_buf, buf, SPECIAL_CHAR_SIZE - 1);
		special = setport_hex2int(amp_hex_buf);
		if (special < 0)
		{
		PANOS_VFree(str);
		return NULL;
		}
		*idx = special;
		buf += SPECIAL_CHAR_SIZE - 1;
	}
	else
		*idx = *buf;
	}
	return str;
}

/* Search for terminating character, and allocate formatted string.
 *
 * Return:
 * Allocated string and length to advance buffer, or NULL upon failure. */
static char *set_read_value_alloc(char *buf, int *len)
{
	char *str = NULL;
	int i;

	for (i = 0; buf[i] && buf[i] != ')' && buf[i] != '(' &&
	buf[i] != '\n' && buf[i] != '\r'; i++);

	if (!i) /* Empty string */
	{
	*len = 0;
	return PANOS_StrDup("");
	}

	str = set_read_special_chars_alloc(buf, i);
	buf += i;
	/* Handle EOL, "eat" spaces and tabs. */
	for (; *buf && isspace(*buf); i++, buf++);

	*len = i;

	return str;
}

/* Read the serialized buffer and generate a set structure.
 *
 * Return:
 * The new buffer location or NULL upon failure.
 */
static char *set_read_recursive_mask(set_t **set, mask_t mask, set_t *parent,
	char *buf)
{
	char *tmp;
	int len;

	while (1)
	{
	switch (*buf)
	{
	case '(':
		buf++;
		tmp = set_read_value_alloc(buf, &len);
		if (!tmp)
		return NULL;
		buf += len;
		*set = set_alloc_mask(tmp, mask);
		PANOS_VFree(tmp);
		buf = set_read_recursive_mask(&(*set)->son, mask, *set, buf);
		if (!buf)
		return NULL;
		(*set)->parent = parent;
		set = &(*set)->next;
		break;
	case ')': /* Fall-through until return and "eat" EOL characters. */
		buf++;
	case '\r':
	case '\n': /* Handle EOL character, "eat" spaces and tabs. */
		for (; isspace(*buf); buf++);
	case 0:
	default:
		*set = NULL;
		return buf;
	}
	}
}

static int set_read_sanity_check(char *buf)
{
	int unbalanced = 0;
	for (; *buf; buf++)
	{
	switch (*buf)
	{
	case '(': unbalanced++; break;
	case ')': unbalanced--; break;
	}
	}
	return unbalanced;
}

static set_t *set_read_mask(char *buf, mask_t mask)
{
	set_t *set_root = NULL;

	if (!buf || !*buf || set_read_sanity_check(buf))
	return NULL;

	if (!set_read_recursive_mask(&set_root, mask, NULL, buf))
	{
	set_free(&set_root);
	set_root = NULL;
	}

	return set_root;
}

set_t *set_read(char *buf)
{
	return set_read_mask(buf, CURR_WRITE_MASK);
}

/* Internal recursive implementation of set_compare_mask(). Compare 2 views of
 * the same set.
 *
 * Return:
 * 0 if the two views are equal, non-zero otherwise.
 */
static int set_compare_mask_recursive(set_t **set, mask_t mask_a, mask_t mask_b)
{
	set_t **son_a, **son_b;

	for (son_a = set_get_son_mask(set, mask_a, 0),
	son_b = set_get_son_mask(set, mask_b, 0); son_a && son_b;
	son_a = set_get_next_mask(son_a, mask_a),
	son_b = set_get_next_mask(son_b, mask_b))
	{
	if (son_a != son_b)
		return -1;

	/* If views differ in the same son, consider views as different. */
	if (set_compare_mask_recursive(son_a, mask_a, mask_b))
		return -1;
	}

	return son_a || son_b ? -1 : 0;
}

int set_compare_mask(set_t **set, mask_t mask_a, mask_t mask_b)
{
	if (!set || !*set)
	return 0;

	/* 'set' is not found in either views ? views are equal by nullity. */
	if (!((*set)->mask & (mask_a|mask_b)))
	return 0;

	/* 'set' is found in only one view ? views differ. */
	if (!((*set)->mask&mask_a) || !((*set)->mask&mask_b))
	return -1;

	/* 'set' is found in both views. Recursively compare its sons. */
	return set_compare_mask_recursive(set, mask_a, mask_b);
}

/* Internal recursive implementation of set_compare_sets_mask(). Compare two
 * different sets (each in a specific view).
 *
 * Return:
 * 0 if the sets are equal, non-zero otherwise.
 */
static int set_compare_sets_mask_recursive(set_t **set_a, mask_t mask_a,
	set_t **set_b, mask_t mask_b)
{
	set_t **son_a, **son_b;

	/* The sets have different number of sons (each under its given mask) ?
	 * sets differ. */
	if (set_get_nsons_mask(set_a, mask_a) != set_get_nsons_mask(set_b, mask_b))
		return -1;

	/* Traverse each son of 'set_a', and find the corresponding son of 'set_b'
	 * (with the same key), and compare recursively. */
	for (son_a = set_get_son_mask(set_a, mask_a, 0); son_a;
	son_a = set_get_next_mask(son_a, mask_a))
	{
	for (son_b = set_get_son_mask(set_b, mask_b, 0); son_b;
		son_b = set_get_next_mask(son_b, mask_b))
	{
		if (!strcmp((*son_a)->value, (*son_b)->value))
		break;
	}
	if (!son_b)
		return -1;
	/* Compare sons recursively.
	 * Notice: if 'son_b' (with the required key) is not found, it does NOT
	 * mean that there's a difference, since 'son_a' might be outside the
	 * given 'mask_a' view. The recursive call will handle such cases
	 * (since it treats NULL node and node outside its given view in the
	 * same way). */
	if (set_compare_sets_mask_recursive(son_a, mask_a, son_b, mask_b))
		return -1;
	}

	/* All sons equal. */
	return 0;
}

int set_compare_sets_mask(set_t **set_a, mask_t mask_a, set_t **set_b,
	mask_t mask_b)
{
	mask_t a_in_view, b_in_view;

	a_in_view = set_a && *set_a && (*set_a)->mask & mask_a;
	b_in_view = set_b && *set_b && (*set_b)->mask & mask_b;

	/* Both sets are outside the given views ? sets are equal by nullity. */
	if (!a_in_view && !b_in_view)
		return 0;

	/* Only one set is found within its given view ? sets differ. */
	if (!a_in_view || !b_in_view)
		return -1;

	/* If survived the above conditions, both 'set_a' and 'set_b' are in their
	 * given views, hence *set_a and *set_b point to valid nodes. */

	/* The sets have a different key ? sets differ. */
	if (strcmp((*set_a)->value, (*set_b)->value))
		return -1;

	return set_compare_sets_mask_recursive(set_a, mask_a, set_b, mask_b);
}

int set_compare(set_t **seta, set_t **setb)
{
	return set_compare_sets_mask(seta, CURR_READ_MASK, setb, CURR_READ_MASK);
}

int set_compare_path(set_t **seta, set_t **setb, char *path)
{
	return set_compare(set_get(seta, path), set_get(setb, path));
}

/* Internal recursive implementation of set_copy_sets_mask() and for
 * set_merge_sets_mask_recursive(). This function copies one level in 'from_set'
 * into 'to_set', and continues with two possible recursion paths -
 * copy or merge (depends on whether the root of the recursion is a merge
 * or a copy operation).
 * Assume that 'to_set' isn't a sub-set of 'from_set' or vice versa, otherwise
 * this function's operation is undefined.
 *
 * Return:
 * 0 on success, -1 if merge conflicts were found.
 */
static int set_copy_sets_mask_recursive(set_t **to_set, mask_t to_mask,
	set_t **from_set, mask_t from_mask, int is_in_merge)
{
	int ret = 0;
	set_t **sf, **st; /* sons iterators: sf - son from, st - son to */

	(*to_set)->mask |= to_mask ?: (*from_set)->mask & from_mask;

	/* Traverse sons of 'from_set', recursively copying as sons of 'to_set'. */
	for (sf = &(*from_set)->son; *sf; sf = &(*sf)->next)
	{
	/* Skips sons not belonging to the 'from_mask' view. */
	if (!((*sf)->mask & from_mask))
		continue;

	st = set_add_son_mask(to_set, to_mask ?: (*sf)->mask & from_mask,
		(*sf)->value);
	if (is_in_merge)
		ret |= set_merge_sets_mask_recursive(st, to_mask, sf, from_mask);
	else
		set_copy_sets_mask_recursive(st, to_mask, sf, from_mask, 0);
	}
	return ret;
}

/* Copy 'from_mask' view in 'from_set' into 'to_set'. */
static void set_copy_sets_mask(set_t **to_set, set_t **from_set,
	mask_t from_mask)
{
	/* Recursion assumption: (*to_set)->value equals (*from_set)->value.
	 * Recursion assumption: ((*from_set)->mask & from_mask) is true. */
	set_mask_to_root(*to_set, (*from_set)->mask & from_mask);
	set_copy_sets_mask_recursive(to_set, 0, from_set, from_mask, 0);
}

/* Heuristic for identifying property nodes. A property node is a 'set' that
 * holds data values underneath it (i.e. having son(s) defining the value of a
 * property. For example, /dev/rtl0/metric is a property node).
 * In single-layered tree, a property node is a node which has a single son as
 * a leaf. In multi-layered tree, a property node is a node which has sons
 * that are all leaves, where each son must reside in a different view than
 * its siblings.
 *
 * Return:
 * 0 - set is definitely not a property node (i.e. it is a group node).
 * 1 - set is possibly a property node.
 */
static int is_property_node(set_t *set)
{
	set_t *s = set->son;
	mask_t m = 0;

	for (; s; s = s->next)
	{
	/* This son is not a leaf ? 'set' is not a property node. */
	if (s->son)
		return 0;
	/* This son's mask collides with accumulated mask of its siblings ?
	 * it means that we have two 'values' on the same view, meaning 'set'
	 * is not a property node. */
	if (m & s->mask)
		return 0;
	/* Accumulate the mask of the current son. */
	m |= s->mask;
	}
	return 1;
}

/* Internal recursive implementation of set_merge(). Merge what's read from
 * 'from_mask' view into 'to_mask' view. Assume that 'set' is NOT a data value
 * node (node which represent a data value of a property), rather a property or
 * a group node.
 *
 * Note: set_merge_mask_recursive(s, m, m) may actually modify the tree (in
 * case m is multi-bit), since if there are several values defined in several
 * layers (defined by 'm'), the top-most value will be taken by the merge
 * process. When writing the value, all previous values found in 'm' view will
 * be purged, the top-most value will be written with 'm' mask.
 */
static void set_merge_mask_recursive(set_t **set, mask_t to_mask,
	mask_t from_mask)
{
	set_t **topmost;
	char *val;

	/* Check if the set doesn't belong to 'from' view. */
	if (!((*set)->mask & from_mask))
	return;

	/* Place this set at 'to' view. */
	(*set)->mask |= to_mask;

	/* No sons - nothing to merge. */
	if (!(*set)->son)
	return;

	if (!is_property_node(*set))
	{
	set_t **s;

	/* Set is a group node (holds several properties).
	 * recursively merge its sons. */
	for (s = &(*set)->son; *s; s = &(*s)->next)
		set_merge_mask_recursive(s, to_mask, from_mask);
	return;
	}

	/* Set is a property node:
	 * Get its top-most value as viewed by the from_mask (if such exists).
	 * Purge all existing values of 'to_mask' view.
	 * Place the fetched value as a son with the 'to_mask' view. */
	if (!(topmost = set_get_topmost_son(set, from_mask)))
	return;

	/* Duplicate value, because top-most might be freed. */
	val = PANOS_StrDup((*topmost)->value);
	/* This may actually free topmost. No worry. */
	set_free_sons_mask(set, to_mask);
	set_add_son_mask(set, to_mask, val);
	PANOS_VFree(val);
}

void set_merge_mask(set_t **set, mask_t to_mask, mask_t from_mask)
{
	if (!set || !*set)
		return;
	set_merge_mask_recursive(set, to_mask, from_mask);
	/* In case something was merged, we need to associate all ancestors of this
	 * set into the 'to_mask' view. */
	if ((*set)->mask & to_mask)
	set_mask_to_root(*set, to_mask);
}

/* Internal recursive implementation of set_merge_sets_mask().
 * Assume the given sets are NOT data value nodes (but rather a property or a
 * group node). Assume that 'to_set' isn't a sub-set of 'from_set' or vice
 * versa, otherwise this function's operation is undefined.
 *
 * Return:
 * 0 on success, non-zero if merge conflicts were found.
 */
static int set_merge_sets_mask_recursive(set_t **to_set, mask_t to_mask,
	set_t **from_set, mask_t from_mask)
{
	int from_has_sons, to_has_sons, from_is_group, to_is_group;
	set_t **topmost;

	/* Recursion assumption: (*to_set)->value equals (*from_set)->value.
	 * Recursion assumption: ((*from_set)->mask & from_mask) is true. */
	from_has_sons = (*from_set)->son != NULL;
	to_has_sons = (*to_set)->son != NULL;
	from_is_group = !is_property_node(*from_set);
	to_is_group = !is_property_node(*to_set);

	/* Attempt to find merge conflicts:
	 * this happens when both sets have sons, but each set is categorized
	 * differently by the is_property_node() heuristic.
	 * In rare cases, the heuristic may falsely categorize the sets as property
	 * nodes, where they are in fact group nodes. This may corrupt the merged
	 * set. */
	if (from_has_sons && to_has_sons && ((from_is_group && !to_is_group) ||
	(!from_is_group && to_is_group)))
	{
	return -1;
	}

	if (((from_has_sons && from_is_group) || !from_has_sons) &&
	(!to_has_sons || to_is_group))
	{
	/* The sets are group nodes. */
	return set_copy_sets_mask_recursive(to_set, to_mask, from_set,
		from_mask, 1);
	}

	/* If here, both sets are considered property nodes.
	 * Get the top-most data value son of 'from_set', in the 'from_mask' view.
	 * Purge existing data value sons of 'to_set' (of 'to_mask' view). Place
	 * the value as a son of 'to_set', at the given 'to_mask' view. */
	if ((topmost = set_get_topmost_son(from_set, from_mask)))
	{
	set_free_sons_mask(to_set, to_mask);
	set_add_son_mask(to_set, to_mask, (*topmost)->value);
	}
	return 0;
}

int set_merge_sets_mask(set_t **to_set, mask_t to_mask, set_t **from_set,
	mask_t from_mask)
{
	if (!to_set || !from_set || !*to_set || !*from_set)
	return 0;
	if (!((*from_set)->mask & from_mask))
	   return 0;
	set_mask_to_root(*to_set, to_mask);
	return set_merge_sets_mask_recursive(to_set, to_mask, from_set, from_mask);
}

int set_merge(set_t **to, set_t **from)
{
	return set_merge_sets_mask(to, CURR_WRITE_MASK, from, CURR_READ_MASK);
}

set_t **set_replace_mask(set_t **set, mask_t to_mask, mask_t from_mask)
{
	if (!set || !*set)
		return NULL;

	/* First, purge 'to_mask' view of 'to_set', but don't purge those which are
	 * shared with 'from_mask' view. */
	set_free_mask(set, to_mask & ~from_mask);

	/* Merge 'from_mask' view into 'to_mask' view. */
	set_merge_mask(set, to_mask, from_mask);
	return set;
}

set_t **set_replace_sets_mask(set_t **to_set, mask_t to_mask, set_t **from_set,
	mask_t from_mask)
{
	int freed_root, roots_differ;
	set_t *parent;

	if (!to_set || !from_set)
	return NULL;

	/* Store the parent before purge. */
	parent = *to_set ? (*to_set)->parent : NULL;

	/* First, purge 'to_mask' view of 'to_set'. */
	freed_root = set_free_mask(to_set, to_mask);

	/* If 'from_mask' view is empty, then there's nothing to merge. */
	if (!*from_set || !((*from_set)->mask & from_mask))
	return to_set;

	roots_differ = *to_set && strcmp((*to_set)->value, (*from_set)->value);

	if (roots_differ && !parent)
	rg_error(LPANIC, "Set cannot have more than one root");

	if (!*to_set || freed_root || roots_differ)
	{
	set_t *tmp_set;

	/* Create a root (because set_copy_sets_mask() doesn't copy the root).
	 */
	tmp_set = set_alloc_one((*from_set)->value);
	tmp_set->next = *to_set ?: NULL;
	*to_set = tmp_set;
	tmp_set->parent = parent;
	}

	/* Copy 'from_mask' view from 'from_set' into 'to_set'. */
	set_copy_sets_mask(to_set, from_set, from_mask);
	return to_set;
}

set_t **set_replace(set_t **to_set, set_t **from_set)
{
	return set_replace_sets_mask(to_set, CURR_WRITE_MASK, from_set,
	CURR_READ_MASK);
}

set_t **set_join_ordered(set_t **root, set_t **set, int (*cmp)(char *, char *))
{
	set_t **s;

	if (!root || !*root || !set || !*set)
	return NULL;

	/* Join operation is actually a combination of creating a new son ('s')
	 * under 'root' (if it doesn't exist there already), and then copying all
	 * the layers from 'set' to this son. */
	set_mask_to_root(*root, (*set)->mask);
	s = set_add_son_mask_ordered(root, (*set)->mask, NULL, (*set)->value, cmp);
	set_replace_sets_mask(s, (*set)->mask, set, (*set)->mask);
	/* This will free the set pointed by 'set' and will also update it to point
	 * to the newly added son ('*s'), so it will still be usable after calling
	 * set_join_ordered(). */
	set_use(set, *s);
	/* Don't return 'set', rather 's', because 'set' might be referencing a
	 * stack variable with a limited scope, whereas 's' is always valid. */
	return s;
}

set_t **set_join(set_t **root, set_t **set)
{
	return set_join_ordered(root, set, NULL);
}

static set_t **set_set_str_mask_ordered(set_t **set, mask_t mask, char *value,
	int (*cmp)(char *, char *))
{
	set_t **sibling;
	set_t *tmp;

	if (!set || !*set || !((*set)->mask & mask) || !value)
	return NULL;

	if (!strcmp((*set)->value, value))
	return set;

	/* If the set it the root, we cannot use set_add_son_mask_ordered(). */
	if (!(*set)->parent)
	{
	if ((*set)->mask != mask)
		rg_error(LPANIC, "Set cannot have more than one root");
	else
	{
		setport_str_cpy(&(*set)->value, value);
		return set;
	}
	}

	/* Try to add a sibling with the new value (if such sibling already exists,
	 * its mask is updated). */
	sibling = set_add_son_mask_ordered(&(*set)->parent, mask, set, value, cmp);

	/* If a new node was added before the old node, we need to fix 'set' to
	 * point to the old node. */
	if (sibling == set)
	set = &(*sibling)->next;

	/* Copy given view of 'set' into 'sibling'. */
	set_copy_sets_mask(sibling, set, mask);

	/* Be careful - 'set' might be physically freed, and 'sibling' might be
	 * invalid (in case sibling == &(*set)->next). We need to fix 'sibling' if
	 * that happens. */
	tmp = *sibling;
	if (set_free_mask(set, mask) && *set==tmp)
	sibling = set;
	return sibling;
}

set_t **set_set_str_mask(set_t **set, mask_t mask, char *value)
{
	return set_set_str_mask_ordered(set, mask, value, NULL);
}

set_t **set_set_str(set_t **set, char *value)
{
	return set_set_str_mask(set, CURR_WRITE_MASK, value);
}

static set_t **set_set_int_mask_ordered(set_t **set, mask_t mask, int value,
	int (*cmp)(char *, char *))
{
	return set_set_str_mask_ordered(set, mask, setport_itoa(value), cmp);
}

static set_t **set_set_int_mask(set_t **set, mask_t mask, int value)
{
	return set_set_int_mask_ordered(set, mask, value, NULL);
}

set_t **set_set_int(set_t **set, int value)
{
	return set_set_int_mask(set, CURR_WRITE_MASK, value);
}

static void find_free_index(set_t ***set_idx, mask_t mask, int *last)
{
	for (; **set_idx; *set_idx = &(**set_idx)->next, (*last)++)
	{
	/* Search for a "hole" in the given view. */
	if (!((**set_idx)->mask & mask) ||
		*last < atoi((**set_idx)->value))
	{
		break; /* Found a "hole". */
	}
	}
}

static void _set_swap_mask(set_t **set, mask_t mask, char *son1, char *son2,
	int swap_values)
{
	set_t *tmp, **first_set, **second_set;
	char *val;
	mask_t m;

	first_set = set_get_mask(set, mask, son1);
	second_set = set_get_mask(set, mask, son2);

	if (!first_set || !second_set || first_set == second_set)
	return;

	/* Swap the sub-trees underneath the swapped nodes. */
	tmp = set_alloc_mask("tmp", mask);
	set_copy_sets_mask(&tmp, first_set, mask);
	set_free_sons_mask(first_set, mask);
	set_copy_sets_mask(first_set, second_set, mask);
	set_free_sons_mask(second_set, mask);
	set_copy_sets_mask(second_set, &tmp, mask);
	set_free_mask(&tmp, mask);

	if (swap_values)
	{
	val = (*first_set)->value;
	(*first_set)->value = (*second_set)->value;
	(*second_set)->value = val;
	m = (*first_set)->mask;
	(*first_set)->mask = (*second_set)->mask;
	(*second_set)->mask = m;
	}
}

void set_swap_mask(set_t **set, mask_t mask, char *son1, char *son2)
{
	_set_swap_mask(set, mask, son1, son2, 0);
}

void set_swap(set_t **set, char *son1, char *son2)
{
	_set_swap_mask(set, 0xffffffff, son1, son2, 1);
}

/* Shift ahead all the indices of the given view, until reaching a "hole".
 * We do it from end to start (e.g: if 1 is the new added index and 3 is a
 * "hole", then the iteration will change the indices as follows:
 * 2->3, 1->2). 'free_slot' is always bigger than 'start_from'. */
static void shift_indices_up(set_t **set, mask_t mask, int start_from,
	int free_slot)
{
	int i;

	for (i = free_slot; i > start_from; i--)
	{
	set_t **idx;

	for (idx = set_get_son_mask(set, mask, 0); idx &&
		atoi((*idx)->value) < i - 1;
		idx = set_get_next_mask(idx, mask));
	set_set_int_mask(idx, mask, i);
	}
}

static set_t **set_index_add_new_set(set_t **set, mask_t mask, set_t *parent,
	int idx)
{
	set_t *tmp_set;

	/* If the index already exists in another layer, then just fix the mask. */
	if (*set && atoi((*set)->value) == idx && !((*set)->mask & mask))
	goto Exit;

	tmp_set = set_alloc_one(setport_itoa(idx));
	tmp_set->next = *set;
	*set = tmp_set;
	tmp_set->parent = parent;

Exit:
	set_mask_to_root(*set, mask);
	return set;
}

set_t **set_index_add_mask(set_t **set, mask_t mask, int idx)
{
	int last = 0;
	int value = 0;
	set_t **set_idx;

	if (!set || !*set)
	return NULL;

	/* First, make sure that the given mask doesn't contain more than one
	 * layer. */
	if (set_layer_count(mask) > 1)
	{
	rg_error(LPANIC, "Cannot add index to more than one layer "
		"simultaneously");
	}

	switch (idx)
	{
	case SET_IDX_ADD_AUTO:
	last = set_get_nsons_mask(set, mask) - 1;
	if (last < 0) /* No sons - add with index 0. */
		return set_index_add_new_set(&(*set)->son, mask, *set, 0);

	/* Get the last son, and add 1 to its index. */
	set_idx = set_get_son_mask(set, mask, last);
	if (!set_idx)
		return NULL;
	last = atoi((*set_idx)->value) + 1;
	return set_index_add_new_set(&(*set_idx)->next, mask, *set, last);

	case SET_IDX_ADD_FREE:
	set_idx = &(*set)->son;
	find_free_index(&set_idx, mask, &last);
	return set_index_add_new_set(set_idx, mask, *set, last);

	default:
	/* Index should be not smaller than 0. */
	if (idx < 0)
		return NULL;

	for (set_idx = &(*set)->son; *set_idx; set_idx = &(*set_idx)->next)
	{
		/* Search the place to insert in the given view. */
		if (idx <= atoi((*set_idx)->value))
		break;
	}

	if (*set_idx && idx == (value = atoi((*set_idx)->value)) &&
		((*set_idx)->mask & mask))
	{
		int free_slot = value;
		set_t **dummy = set_idx;

		/* Need to make room for the new index. Thus, we shift the indices
		 * up, until finding a "hole". A simple reindexing is not good
		 * enough. */
		find_free_index(&dummy, mask, &free_slot);
		shift_indices_up(set, mask, value, free_slot);
	}
	/* Now we are sure there's a room for the new index. */
	set_index_add_new_set(set_idx, mask, *set, idx);
	return set_idx;
	}

	return NULL;
}

set_t **set_index_add(set_t **set, int idx)
{
	return set_index_add_mask(set, CURR_WRITE_MASK, idx);
}

int set_index_reindex_mask(set_t **set, mask_t mask)
{
	int i = 0;

	if (!set || !*set || !(*set)->son)
	return -1;

	/* First, make sure that the given view doesn't contain more than one
	 * layer. */
	if (set_layer_count(mask) > 1)
	rg_error(LPANIC, "Cannot reindex more than one layer simultaneously");

	/* 'set' iterates over the indices that belong to the given layer. They are
	 * fixed to be sequential if needed. */
	set = &(*set)->son;
	while (*set)
	{
	set_t *tmp = (*set)->next;

	if (((*set)->mask & mask))
	{
		if (atoi((*set)->value) != i)
		set_set_int_mask(set, mask, i);
		i++;
	}
	/* Be careful - 'set' might be advanced indirectly after calling
	 * set_set_int(). */
	if (*set && tmp == (*set)->next)
		set = &(*set)->next;
	}

	return i - 1; /* Return the last index. */
}

int set_index_reindex(set_t **set)
{
	return set_index_reindex_mask(set, CURR_WRITE_MASK);
}

void set_index_swap_mask(set_t **set, mask_t mask, int i, int j)
{
	char *i_ = PANOS_StrDup(setport_itoa(i)), *j_ = PANOS_StrDup(setport_itoa(j));

	_set_swap_mask(set, mask, i_, j_, 0);
	PANOS_VFree(i_);
	PANOS_VFree(j_);
}

void set_index_swap(set_t **set, int i, int j)
{
	set_index_swap_mask(set, CURR_WRITE_MASK, i, j);
}

set_t **set_use(set_t **set, set_t *new_set)
{
	set_free(set);
	*set = new_set;
	return set;
}

set_t **set_link(set_t **set, set_t *new_set, set_link_t link)
{
	/* CAUTION!!
	 * This is a very LOW LEVEL function!
	 * Using incorrectly may corrupt the tree!
	 * If you are not sure about it, you probably do not need this function!
	 * MUST read API comments in set.h prior using this function! */
	set_t **p;
	set_t *parent;

	if (!set || !*set)
	return NULL;

	switch (link)
	{
	case SET_LINK_SON:
	p = &(*set)->son;
	parent = *set;
	break;
	case SET_LINK_NEXT:
	p = &(*set)->next;
	parent = (*set)->parent;
	break;
	default:
	return NULL;
	}

	while (*p)
	set_free_mask(p, (*p)->mask);
	*p = new_set;
	new_set->parent = parent;
	set_mask_to_root(parent, new_set->mask);
	return p;
}

static char *vset_path_create(char delim, const char *first, va_list ap)
{
	char *arg;
	static char buf[MAX_CONF_PATH_LEN];

	buf[0] = 0;

	strncat(buf, (first)?first:"", MAX_CONF_PATH_LEN-1);
	while ((arg = va_arg(ap, char *)))
            snprintf(buf+strlen(buf), MAX_CONF_PATH_LEN-strlen(buf),  "%c%s", delim, arg);

	return buf;
}

char *set_path_create(char *first, ...)
{
	va_list ap;
	char *ret_path;

	va_start(ap, first);
	ret_path = vset_path_create('/', first, ap);
	va_end(ap);

	return ret_path;
}

static set_t **vset_get_path_create_mask(set_t **root, mask_t mask, char *first,
	va_list ap)
{
	return set_get_mask(root, mask, vset_path_create('/', first, ap));
}

set_t **set_get_path_create_mask(set_t **root, mask_t mask, char *first, ...)
{
	va_list ap;
	set_t **ret_set;

	va_start(ap, first);
	ret_set = vset_get_path_create_mask(root, mask, first, ap);
	va_end(ap);

	return ret_set;
}

set_t **set_get_path_create(set_t **root, char *first, ...)
{
	va_list ap;
	set_t **ret_set;

	va_start(ap, first);
	ret_set = vset_get_path_create_mask(root, CURR_READ_MASK, first, ap);
	va_end(ap);

	return ret_set;
}

static set_t **vset_set_path_create_mask(set_t **root, mask_t mask, char *first,
	va_list ap)
{
	return set_set_mask(root, mask, vset_path_create('/', first, ap));
}

set_t **set_set_path_create_mask(set_t **root, mask_t mask, char *first, ...)
{
	va_list ap;
	set_t **ret_set;

	va_start(ap, first);
	ret_set = vset_set_path_create_mask(root, mask, first, ap);
	va_end(ap);

	return ret_set;
}

set_t **set_set_path_create(set_t **root, char *first, ...)
{
	va_list ap;
	set_t **ret_set;

	va_start(ap, first);
	ret_set = vset_set_path_create_mask(root, CURR_WRITE_MASK, first, ap);
	va_end(ap);

	return ret_set;
}

static void set_print_tree_mask_recursive(set_t **set, mask_t mask, int tab)
{
	int is_print = 0, len;
	char *buf = NULL;

	if (!set || !*set || !((*set)->mask & mask))
	return;

	/* Calculate how many bytes to allocate, then allocate. */
	len = set_write_special_chars((*set)->value, NULL);
	buf = zalloc_e(len + 1);
	set_write_special_chars((*set)->value, buf);

	tab += printf("[ %s <0x%x> ]", buf, (*set)->mask & mask);
	PANOS_VFree(buf);

	set = &(*set)->son;
	if (*set)
	tab += printf("--");
	for (; *set; set = &(*set)->next)
	{
	if (!((*set)->mask & mask))
		continue;
	if (is_print++)
		printf("\n%*c|\n%*c", tab + 2, ' ', tab, ' ');
	set_print_tree_mask_recursive(set, mask, tab);
	}
}

void set_print_tree_mask(set_t **set, mask_t mask)
{
	set_print_tree_mask_recursive(set, mask, 0);
	printf("\n");
}

void set_print_tree(set_t **set)
{
	set_print_tree_mask(set, CURR_READ_MASK);
}

char *set_get_path_unobscured(set_t **set, char *path)
{
	char* rv=set_get_path_str(set, path);
	return PANOS_StrDup((rv)?rv:"");
}
