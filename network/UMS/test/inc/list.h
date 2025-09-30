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
 */

#ifndef LIST_H
#define LIST_H

struct list_head
{
    struct list_elem *head;
    struct list_elem *tail;
};

struct list_elem
{
    void *priv;
    struct list_elem *prev;
    struct list_elem *next;
    struct list_head *head;
};

/* Iterate through list */
#define FOR_EACH_LIST_ITEM(h, n, d)                     \
    for ((n) = (h)->head;                               \
         ((n) != NULL) && (((d) = (n)->priv) || 1);     \
         (n) = (n)->next)

/** Initialise list
 *
 * @param[out] head - container for list head
 */
void list_init(struct list_head *head);

/** Add tail to list
 *
 * @param[in] head - head of list
 * @param[in] data - data to be added to list tail
 */
void list_add_tail(struct list_head *head,
                   void *data);

/** Add head to list
 *
 * @param[in] head - head of list
 * @param[in] data - data to be added to list head
 */
void list_add_head(struct list_head *head,
                   void *data);

/** Pop head of list
 *
 * @param[in] head - container for head of list
 *
 * @return data of list head
 */
void *list_pop_head(struct list_head *head);

/** Extricate element from list
 *
 * @param[in] rem_el - element to be extricated
 */
void list_del(struct list_elem *rem_el);

/** Find element in list by data
 *
 * @param[in] head - head of list
 * @param[in] data - data of required element
 *
 * @return desired element, NULL if not found
 */
struct list_elem * list_find_elem(const struct list_head *head,
                                  const void *data);

#endif /* LIST_H */
