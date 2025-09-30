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
 * File :        list.c
 */

#include <stdlib.h>

#ifdef UMS_MEMWATCH
#include "memwatch.h"
#endif

#include "ums_test.h"
#include "list.h"

void list_init(struct list_head *head)
{
    head->head = NULL; head->tail = NULL;
}

void list_add_tail(struct list_head *head,
                   void *data)
{
    struct list_elem *el;

    el = malloc(sizeof(*el));
    if (el != NULL)
    {
        el->priv = data;
        el->prev = head->tail;
        el->next = NULL;
        el->head = head;

        if (!head->tail)
        {
            head->head = el;
            head->tail = el;
        }
        else
        {
            head->tail->next = el;
            head->tail = el;
        }
    }
    else
    {
        DBG(("list: failed to allocate memory\n"));
    }
}

void list_add_head(struct list_head *head,
                   void *data)
{
    struct list_elem *el;

    el = malloc(sizeof(*el));
    if (el != NULL)
    {
        el->priv = data;
        el->prev = NULL;
        el->next = head->head;
        el->head = head;

        if (!head->tail)
        {
            head->head = el;
            head->tail = el;
        }
        else
        {
            head->head->prev = el;
            head->head = el;
        }
    }
    else
    {
        DBG(("list: failed to allocate memory\n"));
    }
}

void *list_pop_head(struct list_head *head)
{
    struct list_elem *el;
    void *data;

    el = head->head;

    if (el)
    {
        head->head = head->head->next;

        if (!head->head)
        {
            head->tail = NULL;
        }
        else
        {
            head->head->prev = NULL;
        }

        data = el->priv;
        free(el);
    }
    else
    {
        data = NULL;
    }

    return data;
}

/* Extricate element from list */
void list_del(struct list_elem *rem_el)
{
    struct list_elem *prev = rem_el->prev;
    struct list_elem *next = rem_el->next;

    if (prev)
    {
        prev->next = next;
    }
    else
    {
        /* At head */
        rem_el->head->head = next;
    }

    if (next)
    {
        next->prev = prev;
    }
    else
    {
        /* At tail */
        rem_el->head->tail = prev;
    }

    free(rem_el);

    return;
}

struct list_elem * list_find_elem(const struct list_head *head,
                                  const void *data)
{
    struct list_elem *el;
    void *d;

    FOR_EACH_LIST_ITEM(head, el, d)
    {
       if (d == data)
       {
          return el;
       }
    }

    return NULL;
}

