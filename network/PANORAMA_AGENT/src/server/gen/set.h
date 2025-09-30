/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 *
 *  rg/pkg/include/set.h *
 *
 * This file is Jungo's confidential and proprietary property.
 * This file may not be copied,
 * distributed or otherwise used in any way without
 * the express prior approval of Jungo Ltd.
 * For information contact info@jungo.com
 *
 *
 */
/* SYNC: rg/pkg/include/set.h <-> project/tools/util/set.h */

#ifndef _SET_H_
#define _SET_H_

#include <stdint.h>
#include "rg_conf_entries.h"

#define MAX_CONF_PATH_LEN 256 /* Maximal length of static set_t path */

#define SET_IDX_ADD_AUTO (-1)
#define SET_IDX_ADD_FREE (-2)

#define COMP_INT(old, new, x) (set_son_get_int(set_get(old, x)) == \
	set_son_get_int(set_get(new, x)) ? 0 : 1)
#define COMP_STR(old, new, x) strcmp(set_son_get_strz(set_get(old, x)), \
	set_son_get_strz(set_get(new, x)))
#define COMP_SET(old, new, x) (set_compare_path(new, old, x))

/* The set library uses the zalloc_e functions for allocations and will exit
 * on error. Any error returned from these functions is a programming error
 * such as giving a NULL value. */

typedef struct set_t_tag set_t;
typedef uint32_t mask_t;

typedef enum { SET_LINK_SON, SET_LINK_NEXT } set_link_t;

/* Set the current view to work with by pushing read and write masks into the
 * layers stack. */
void set_mask_push(mask_t read_mask, mask_t write_mask);

/* Pop the current layer from the layers stack. */
void set_mask_pop(void);

/* Register a layer.
 *
 * Return:
 * The assigned layer.
 */
mask_t set_layer_register(void);

/* Unregister a layer */
void set_layer_unregister(mask_t layer);

/* Allocate a new set with a requested value, under the given view.
 *
 * Return:
 * The allocated set.
 */
set_t *set_alloc_mask(char *value, mask_t mask);

/* Same as set_alloc_mask(), but for the current write-mask view. */
set_t *set_alloc(char *value);

/* Purge the given mask view of 'set'.
 * Notice: This doesn't necessarily physically free the set. The set (and its
 * descendants) are physically freed if any of them are no longer referenced
 * by any layer.
 * If the set was physically freed, and it was a part of a sibling list, the
 * list is updated.
 *
 * Return:
 * 1 if 'set' was physically freed, 0 otherwise.
 */
int set_free_mask(set_t **set, mask_t mask);

/* Same as set_free_mask(), but for the current read-mask view. */
void set_free(set_t **set);

/* Create a duplicate of the given set and all of its descendants, as defined
 * by the given mask.
 *
 * Return:
 * The root of a newly allocated duplicate set (not sharing the same root as
 * the original set), or NULL upon failure.
 */
set_t *set_dup_mask(set_t **set, mask_t mask);

/* Same as set_dup_mask(), but for the current read-mask view. */
set_t *set_dup(set_t **set);

/* Add a path to the given set, creating new nodes if necessary. The path is
 * added in the given view.
 *
 * Return:
 * The set at the end of the path, or NULL upon failure.
 */
set_t **set_set_mask(set_t **set, mask_t mask, char *path);

/* Same as set_set_mask(), for the current write-mask view. */
set_t **set_set(set_t **set, char *path);

/* Add a data set with the given value, as a son of the set defined by the
 * given path, in the current write-mask view.
 * If the path does not exist, it is created.
 * If a data value already exists in the given path (within the the current
 * write-mask view), that data value is replaced.
 *
 * Return:
 * The data set, or NULL upon failure.
 */
set_t **set_set_path_str(set_t **set, char *path, char *value);

/* Same as set_set_path_str(), but the value is a u32. */
set_t **set_set_path_u32(set_t **set, char *path, uint32_t value);

/* Same as set_set_path_str(), but the value is an integer. */
set_t **set_set_path_int(set_t **set, char *path, int value);

/* Same as set_set_path_str(), but the value is a boolean. */
set_t **set_set_path_flag(set_t **set, char *path, int flag);

/* Same as set_set_path_str(), but the value is an IP address. */
#if 0 //ielran: this function is not needed
set_t **set_set_path_ip(set_t **set, char *path, struct in_addr ip);
#endif

/* Same as set_set_path_str(), but the value is a MAC address. */
#if 0 //ylevi: those functions are not needed
ether_mac_t set_get_path_mac(set_t **set, char *path);
void set_set_path_mac(set_t **set, char *path, ether_mac_t *mac);
#endif

/* Same as set_set_path_str(), but the value is a binary buffer instead of
 * a string with a specified length in bytes. */
void set_set_path_bin(set_t **set, char *path, int len, uint8_t *bin);

/* Return:
 * The key ('value' field) of the given set, in the given view.
 */
char *set_get_value_mask(set_t **set, mask_t mask);

/* Same as set_get_value_mask(), but for the current read-mask view. */
char *set_get_value(set_t **set);

/* Same as set_get_value(), but returns an integer instead of a string. */
int set_get_int(set_t **set);

/* Get the requested set defined by the given path in the given view.
 *
 * Return:
 * The requested set, or NULL if the requested set wasn't found.
 */
set_t **set_get_mask(set_t **set, mask_t mask, char *path);

/* Same as set_get_mask(), but for the current read-mask view. */
set_t **set_get(set_t **set, char *path);

/* Perform a search over all the sons of the given set until finding one
 * in which the given value resides under the given path. The value can
 * be treated as case-sensitive or case-insensitive.
 *
 * Return:
 * The son with the above condition, or NULL if no such son was found.
 */
set_t **set_get_byname_case_aware(set_t **set, char *path, char *value,
	int case_sensitive);

/* Same as set_get_byname_case_aware(), but the value is case-insensitive */
set_t **set_get_case_byname(set_t **set, char *path, char *value);

/* Same as set_get_byname_case_aware(), but the value is case-sensitive */
set_t **set_get_byname(set_t **set, char *path, char *value);

/* Get the data value found under the given set and path, in the current
 * read-mask view.
 * If read-mask specifies several layers (multi-bit mask), and there are
 * different data-values on each of these layers, then the data-value of the
 * top-most layer is returned.
 *
 * Return:
 * The data set value, or NULL if no such set is found.
 */
char *set_get_path_str(set_t **set, char *path);

/* Same as set_get_path_str(), but replaces NULL return value with an empty
 * string. */
char *set_get_path_strz(set_t **set, char *path);

/* Same as set_get_path_str(), but the return value is the u32 stored in
 * the given path. */
uint32_t set_get_path_u32(set_t **set, char *path);

/* Same as set_get_path_str(), but the return value is the integer stored in
 * the given path. */
int set_get_path_int(set_t **set, char *path);

/* Same as set_get_path_str(), but the return value is the boolean stored in
 * the given path. */
int set_get_path_flag(set_t **set, char *path);

/* Same as set_get_path_str(), but the return value is the IP address stored
 * in the given path. */
#if 0 //ielran: this function is not needed
struct in_addr set_get_path_ip(set_t **set, char *path);
#endif

/* Same as set_get_path_str(), but the return value is the length of the binary
 * value stored in the given path. */
int set_get_path_bin_len(set_t **set, char *path);

/* Same as set_get_path_str(), but the return value is a buffer that contains
 * the binary value stored in the given path. 'bin' argument will also point
 * to this buffer after invoking this function. */
uint8_t *set_get_path_bin_buf(set_t **set, char *path, uint8_t *bin);

/* Sibling iterator.
 *
 * Return:
 * The sibling that belongs to the given view following the given set, or NULL
 * if no more siblings that belong to the given view.
 */
set_t **set_get_next_mask(set_t **set, mask_t mask);

/* Same as set_get_next_mask(), but for the current read-mask view. */
set_t **set_get_next(set_t **set);

/* Return:
 * The n'th son that belongs to the given view under the given set (if n is 0,
 * the first son that belongs to the given view is returned), or NULL if there
 * is no such set.
 */
set_t **set_get_son_mask(set_t **set, mask_t mask, int n);

/* Same as set_get_son_mask(), but for the current read-mask view. */
set_t **set_get_son(set_t **set, int n);

/* Return:
 * The number of sons that belong to given view under the given set.
 */
int set_get_nsons_mask(set_t **set, mask_t mask);

/* Same as set_get_nsons_mask(), but for the current read-mask view. */
int set_get_nsons(set_t **set);

/* Return:
 * The Value of a son data node set under the given set in the given view, or
 * NULL if no such son exists. If the view contains more than one layer, the
 * value of the top-most layer will be returned.
 */
char *set_son_get_str_mask(set_t **set, mask_t mask);

/* Same as set_son_get_str_mask(), but for the current read-mask view. */
char *set_son_get_str(set_t **set);

/* Same as set_son_get_strz(), but replaces NULL return value with an empty
 * string. */
char *set_son_get_strz(set_t **set);

/* Same as set_son_get_strz(), but the return value is a u32. */
uint32_t set_son_get_u32(set_t **set);

/* Same as set_son_get_strz(), but the return value is an integer. */
int set_son_get_int(set_t **set);

/* Search for special characters and code to hexadecimal value in the format
 * '(' --> &28; in 'buf'. If 'buf' is NULL, this function tells how many bytes
 * are needed in buf for the coded string.
 *
 * Return:
 * The number of bytes in 'buf' needed for the coded string.
 */
int set_write_special_chars(char *str, char *buf);

/* "Serialization" function that converts a set tree structure into a
 * dynamically allocated string. The caller is responsible for freeing the
 * string later.
 *
 * Return:
 * The allocated string.
 */
char *set_write_alloc(set_t **set);

/* Same as set_write_alloc(), but also adds '\r' before each '\n'. */
char *set_write_alloc_dos(set_t **set);

/* Search for special coded characters and decode them in the format
 * &28 --> '(' from a given buffer 'buf' with length 'len'.
 *
 * Return:
 * The decoded string, or NULL upon failure.
 */
char *set_read_special_chars_alloc(char *buf, int len);

/* "De-serialization" function that converts a string into a dynamically
 * allocated set tree structure, with the current write-mask view.
 * The caller is responsible for freeing the set later.
 *
 * Return:
 * The allocated set, or NULL upon parsing failure. */
set_t *set_read(char *buf);

/* Compare two views of the given set. The two views are specified by
 * mask_a and mask_b.
 *
 * Return:
 * 0 if views are equal, -1 otherwise.
 */
int set_compare_mask(set_t **set, mask_t mask_a, mask_t mask_b);

/* Compare two different sets (each pointing to a different sub-root).
 * Each set is defined by a root and its read-view view.
 *
 * Return:
 * 0 if sets are equal, -1 otherwise.
 */
int set_compare_sets_mask(set_t **set_a, mask_t mask_a, set_t **set_b,
	mask_t mask_b);

/* Same as set_compare_sets_mask(), but for the current read-mask view. */
int set_compare(set_t **seta, set_t **setb);

/* Same as set_compare(), but compares only the given path from the given sets.
 */
int set_compare_path(set_t **seta, set_t **setb, char *path);

/* Merge two views of the given set: "add" the set defined by the 'from_mask'
 * mask into the 'to_mask' view. If several data-values are defined in the
 * 'from_mask' view, the value of the top-most layer will be chosen as the
 * value to merge.
 *
 * Return:
 * 0 on success, -1 if merge conflicts were found.
 */
void set_merge_mask(set_t **set, mask_t to_mask, mask_t from_mask);

/* Merge two different sets (each pointing to a different sub-root).
 * Each set is defined by a root and its view mask.
 * All nodes found in the 'from_mask' view of the 'from_set' will be placed
 * into the 'to_mask' view of the the 'to_set'.
 * If several data-values are found in the 'from_set' (defined by
 * 'from_mask'), the value of the top-most layer (of 'from_mask') will be
 * chosen as the value to merge.
 * Notice: assume that 'to_set' isn't a sub-set of 'from_set' or vice versa,
 * otherwise this function's operation is undefined.
 *
 * Return:
 * 0 on success, -1 if merge conflicts were found.
 */
int set_merge_sets_mask(set_t **to_set, mask_t to_mask, set_t **from_set,
	mask_t from_mask);

/* Same as set_merge_sets_mask(), but merges only the current read-mask view
 * from 'from' into the current write-mask view in 'to'. */
int set_merge(set_t **to, set_t **from);

/* Same as set_merge_mask(), but also purges 'to_mask' view of 'set'.
 * This operation is equivalent to first purging set out of 'to_mask' view and
 * then merging 'from_mask' view into 'to_mask' view. */
set_t **set_replace_mask(set_t **set, mask_t to_mask, mask_t from_mask);

/* Same as set_merge_sets_mask(), but also purges 'to_mask' view of 'to_set'.
 * This operation is equivalent to first purging 'to_mask' view in 'to_set' and
 * then merging 'from_mask' view in 'from_set' into 'to_mask' view in 'to_set'.
 * Notice: assume that 'to_set' isn't a sub-set of 'from_set' or vice versa,
 * otherwise this function's operation is undefined.
 *
 * Return:
 * 'to_set', or NULL upon failure.
 */
set_t **set_replace_sets_mask(set_t **to_set, mask_t to_mask, set_t **from_set,
	mask_t from_mask);

/* Same as set_replace_sets_mask(), but replaces only the current write-mask
 * view in 'to_set' with the current read-mask view in 'from_set'. */
set_t **set_replace(set_t **to_set, set_t **from_set);

/* Join a new sub-tree ('set') as a son of an existing tree ('root').
 * If there is a son with the same key ('value' field) as the new sub-tree
 * root, replace it. If no such son exists, position the new sub-tree as the
 * last son (if 'cmp' is NULL) or in an ordered manner ('cmp' is a comparison
 * function between sets' keys (value fields), which determines the order on
 * the sons list of 'root').
 * Notice: assume that 'root' isn't a sub-set of 'set' or vice versa, otherwise
 * this function's operation is undefined.
 * Notice: The new sub-tree must not have any siblings.
 * Notice: The sub-tree, 'set', is copied, then 'set' is freed and updated to
 * point to the joined sub-tree under the existing tree ('root'). Meaning - no
 * need to free 'set' after calling set_join(), and all references to nodes
 * inside the old 'set' become invalid.
 *
 * Return:
 * The son where the new sub-tree is positioned (after joining), or NULL upon
 * failure.
 */
set_t **set_join_ordered(set_t **root, set_t **set, int (*cmp)(char *, char *));

/* Same as set_join_ordered(), but the new son is always added last. */
set_t **set_join(set_t **root, set_t **set);

/* Change the key ('value' field) of the given set, in the given view.
 * Notice: Use with care - 'set' might point to a different place in the
 * global tree after calling this function. If, after calling this function,
 * values need to changed in the given set, use the return value for that,
 * (but don't use 'set').
 * Notice: The function assumes the given set has no sibling with the same key
 * as the desired value, in the given view. It is legal to have such a sibling
 * in different views (the function will merge the original set into this
 * sibling).
 *
 * Return:
 * The set with the new key value, or NULL upon failure.
 */
set_t **set_set_str_mask(set_t **set, mask_t mask, char *value);

/* Same as set_set_str_mask(), but for the current write-mask view. */
set_t **set_set_str(set_t **set, char *value);

/* Same as set_set_str(), but works with an integer instead of a string. */
set_t **set_set_int(set_t **set, int i);

/* Create a new "indexed" son of given set under a given layer.
 * index:
 *   SET_IDX_ADD_AUTO: The added index will be highest existing in the given
 *	 layer, plus one.
 *   SET_IDX_ADD_FREE: The added index will be the first free (unused) index in
 *	 the given layer.
 *   Other (index>=0): Will add a son set with the index requested. If the
 *	 index is already used in the given layer, the existing indices starting
 *	 from this index will be shifted forward, to make room for the new index.
 * Notice: When calling this function, the given mask must not have more than
 * one layer, otherwise the new index position is undefined.
 *
 * Return:
 * The "indexed" son set, or NULL upon failure.
 */
set_t **set_index_add_mask(set_t **set, mask_t mask, int index);

/* Same as set_index_add_mask(), but for the current write-mask layer. */
set_t **set_index_add(set_t **set, int index);

/* Re-index the indices from 0 to n-1 (sequential) in the given layer,
 * where n is the number of sons in the given layer.
 * Notice: When calling this function, the given mask must not have more than
 * one layer, otherwise the last index position is undefined.
 *
 * Return:
 * The last index, or -1 upon failure.
 */
int set_index_reindex_mask(set_t **set, mask_t mask);

/* Same as set_index_reindex_mask(), but for the current write-mask layer. */
int set_index_reindex(set_t **set);

/* Swap between two array indices sub-trees. The indices themselves are not
 * swapped, rather only the sub-tree underneath them. */
void set_index_swap_mask(set_t **set, mask_t mask, int i, int j);

/* Same as set_index_swap_mask(), but for the current write-mask layer. */
void set_index_swap(set_t **set, int i, int j);

/* Swap between 'son1' of 'set' and 'son2' of 'set'. The node value and mask are
 * not swapped, rather only the sub-trees underneath them. */
void set_swap_mask(set_t **set, mask_t mask, char *son1, char *son2);

/* Same as set_swap_mask() except that the node value and mask are also
 * swapped. Note that this swapping affects ALL layers!!! */
void set_swap(set_t **set, char *son1, char *son2);

/* Free 'set' and put 'new_set' into it.
 *
 * Return:
 * 'set'.
 */
set_t **set_use(set_t **set, set_t *new_set);

/* Link a new_set into the son/next field of the given set.
 * CAUTION!!
 *  This is a very LOW LEVEL function!!
 *  Using incorrectly may corrupt the tree!!
 *  If you are not sure about it, you probably do not need this function!!
 *
 * The 'link' parameter specifies how linking is performed:
 *   SET_LINK_SON - The new_set will be placed at the 'son' field of 'set'.
 *	 Careful! All existing sons will be freed prior linking!
 *   SET_LINK_NEXT - The new set will be placed at the 'next' field of 'set'.
 *	 Careful! All following siblings of 'set' will be freed prior linking!
 *
 * Return:
 * The handle where the new_set was linked, or NULL upon failure.
 */
set_t **set_link(set_t **set, set_t *new_set, set_link_t link);

 /* Build a path from the arguments. The last parameter MUST be NULL.
 * For example: set_path_create("a", "b", "c", NULL);
 * will yield the path "a/b/c".
 * Notice: Don't use with elements that end with a '\' - set APIs consider this
 * as an escape sequence.
 *
 * Return:
 * The static buffer with the built path.
 */
char *set_path_create(char *first, ...);

/* Same as set_get_mask(), but allows building the path dynamically. */
set_t **set_get_path_create_mask(set_t **root, mask_t mask, char *first, ...);

/* Same as set_get_path_create_mask(), but for the current read-mask view. */
set_t **set_get_path_create(set_t **root, char *first, ...);

/* Same as set_set_mask(), but allows building the path dynamically. */
set_t **set_set_path_create_mask(set_t **root, mask_t mask, char *first, ...);

/* Same as set_set_path_create_mask(), but for the current write-mask view. */
set_t **set_set_path_create(set_t **root, char *first, ...);

/* Print the set tree structure (for debugging purposes) of a given view. */
void set_print_tree_mask(set_t **set, mask_t mask);

/* Same as set_print_tree_mask(), but for the current read-mask view. */
void set_print_tree(set_t **set);

/* Read value from path and unobscure it.
 * NOTE. Function allocates returned buffer. Caller need to call free().
 */
char *set_get_path_unobscured(set_t **set, char *path);

#endif

