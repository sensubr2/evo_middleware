/*
 * Copyright (c) NDS Limited 2006
 *
 * PROPRIETARY & CONFIDENTIAL
 * 
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */
/* Written by J. Dubost */
/* April 2006 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>

#include "../inc/list.h"
#include "../../inc/upsetmemory.h"

static const pthread_mutex_t lMutexInitializer = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t s_LockList;
static uint8_t s_ListInitialized = 0;

static void InitList(void);

struct s_ItemList;

struct s_ItemList
{
    void *item;
    struct s_ItemList *next;
};

static struct s_ItemList *s_HeadList = NULL;


static void ListCleanAllItems(void)
{
  struct s_ItemList *ptr, *freeit;
  
  InitList();
  
  pthread_mutex_lock(&s_LockList);
  
  ptr = s_HeadList;
  while (ptr)
    {
      freeit = ptr;
      ptr = ptr->next;
      
      free(freeit->item);
      free(freeit);
    }
  
  pthread_mutex_unlock(&s_LockList);
}


static void InitList(void)
{
  if (s_ListInitialized) return;

  s_ListInitialized = 1;

  memcpy(&s_LockList, &lMutexInitializer, sizeof(s_LockList));  

  atexit(ListCleanAllItems);
}


/********************/
/* PUBLIC FUNCTIONS */
/********************/

void ListRemoveItem(void *item)
{
    struct s_ItemList *ptr, *ptr2;
    
    InitList();

    pthread_mutex_lock(&s_LockList);

    /* Case First item list */
    if (s_HeadList->item == item)
    {
        ptr = s_HeadList;
        s_HeadList = ptr->next;
        free(ptr->item);
        free(ptr);
        pthread_mutex_unlock(&s_LockList);
        return;
    }

    /* Look for the item */
    ptr = s_HeadList;
    while (ptr->next)
    {
        if (ptr->next->item == item)
        {
            ptr2 = ptr->next;
            ptr->next = ptr2->next;
            free(ptr2->item);
            free(ptr2);
            pthread_mutex_unlock(&s_LockList);
            return;
        }

        ptr = ptr->next;
    }

    pthread_mutex_unlock(&s_LockList);
}

int8_t ListInsertItem(void *item)
{
    struct s_ItemList *ptr;

    InitList();

    if ((ptr = malloc(sizeof(struct s_ItemList))) == NULL)
    {
        fprintf(stderr, "malloc failed !\n");
        return (-1);
    }

    pthread_mutex_lock(&s_LockList);

    ptr->item = item;
    ptr->next = s_HeadList;
    s_HeadList = ptr;

    pthread_mutex_unlock(&s_LockList);

    return 0;
}

