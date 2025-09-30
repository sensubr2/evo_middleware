#include <stdlib.h>
#include <stdio.h>

#include "ccl_platform_if.h"
#include "list.h"

extern ccl_platform_t *gPlatformIf;

void *ccl_list_find(ccl_list_t* list_handle, void *data, list_compare func)
{
    ccl_list_node_t *head;
    void *find_data = NULL;

    if (list_handle == NULL)
        return NULL;

    if (list_handle->mutex) {
        gPlatformIf->mutex_lock(list_handle->mutex);
    }

    head = list_handle->head;

    if (head == NULL) {
        if (list_handle->mutex) {
            gPlatformIf->mutex_unlock(list_handle->mutex);
        }
        return NULL;
    }
    for (; head != NULL; head = head->next) {
        if (func != NULL) {
            if (func(head->data, data) == 0) {
                find_data = head->data;
                break;
            }
        } else if (head->data == data) {
            find_data = head->data;
            break;
        }
    }

    if (list_handle->mutex) {
        gPlatformIf->mutex_unlock(list_handle->mutex);
    }
    return find_data;
}

void ccl_list_add(ccl_list_t* list_handle, void *data)
{
    ccl_list_node_t *item;
    ccl_list_node_t *head;

    if (list_handle == NULL)
        return;

    if ((item = (ccl_list_node_t *) gPlatformIf->mem_alloc(
			sizeof(ccl_list_node_t))) == NULL) {
        return;
    }

    if (list_handle->mutex) {
        gPlatformIf->mutex_lock(list_handle->mutex);
    }

    head = list_handle->head;

    item->data = data;
    item->next = NULL;

    if (head == NULL) {
        head = item;
    } else {
        item->next = head;
        head = item;
    }

    list_handle->head = head;
    list_handle->count++;

    if (list_handle->mutex) {
        gPlatformIf->mutex_unlock(list_handle->mutex);
    }
    return;
}

void ccl_list_remove(ccl_list_t* list_handle, void *data, list_compare compare, list_free freefunc)
{
    ccl_list_node_t *item, *prev;
    ccl_list_node_t *head;

    if (list_handle == NULL)
        return;

    if (list_handle->mutex) {
        gPlatformIf->mutex_lock(list_handle->mutex);
    }

    head = list_handle->head;

    if (head == NULL) {
        if (list_handle->mutex) {
            gPlatformIf->mutex_unlock(list_handle->mutex);
        }
        return;
    }

    /* first one */
    if ((compare != NULL && compare(head->data, data) == 0) || head->data == data) {
        item = head;
        head = head->next;
        goto done;
    }

    /* 2nd one and after */
    for (item = head->next, prev = head; item != NULL; prev = item, item = item->next) {
        if ((compare != NULL && compare(item->data, data) == 0) ||
            item->data == data) {
            break;
        }
    }

    if (item == NULL) {
        if (list_handle->mutex) {
            gPlatformIf->mutex_unlock(list_handle->mutex);
        }
        /* not found */
        return;
    }

    prev->next = item->next;

 done:
    if (freefunc != NULL) {
        freefunc(item->data);
    }
    gPlatformIf->mem_free(item);
    list_handle->count--;
    list_handle->head = head;

    if (list_handle->mutex) {
        gPlatformIf->mutex_unlock(list_handle->mutex);
    }
    return;
}

void ccl_list_destroy(ccl_list_t *list_handle, list_free func)
{
    ccl_list_node_t *p;
    ccl_list_node_t *head;

    if (list_handle == NULL)
        return;

    if (list_handle->mutex) {
        gPlatformIf->mutex_lock(list_handle->mutex);
    }

    head = list_handle->head;
    p = head;

    while (p != NULL) {
        ccl_list_node_t* q = p;
        p = p->next;
        if (func != NULL) {
            func(q->data);
        }
        gPlatformIf->mem_free(q);
        list_handle->count--;
    }

    if (list_handle->mutex) {
        gPlatformIf->mutex_unlock(list_handle->mutex);
    }
}

int ccl_list_get_size(ccl_list_t *list_handle)
{
    int size = 0;

    if (list_handle == NULL)
        return 0;

    if (list_handle->mutex) {
        gPlatformIf->mutex_lock(list_handle->mutex);
    }

    size = list_handle->count;

    if (list_handle->mutex) {
        gPlatformIf->mutex_unlock(list_handle->mutex);
    }
    return size;
}

void **ccl_list_get_all(ccl_list_t *list_handle, int *size)
{
    int i;
    void **ret;
    ccl_list_node_t *p;
    ccl_list_node_t *head;

    if (list_handle == NULL)
        return NULL;

    if (list_handle->mutex) {
        gPlatformIf->mutex_lock(list_handle->mutex);
    }

    head  = list_handle->head;
    *size = list_handle->count;

    if (*size == 0) {
        if (list_handle->mutex) {
            gPlatformIf->mutex_unlock(list_handle->mutex);
        }
        return NULL;
    }
    ret = (void **) gPlatformIf->mem_alloc(
		sizeof(void*) * (unsigned long) (*size));
    if (ret == NULL) {
        if (list_handle->mutex) {
            gPlatformIf->mutex_unlock(list_handle->mutex);
        }
        return NULL;
    }
    i = 0;
    p = head;
    while (p != NULL) {
        ret[i++] = p->data;
        p = p->next;
    }

    if (list_handle->mutex) {
        gPlatformIf->mutex_unlock(list_handle->mutex);
    }
    return ret;
}

void ccl_list_print(ccl_list_t* list_handle, list_print func)
{
    ccl_list_node_t *p;
    ccl_list_node_t *head;

    if (list_handle == NULL)
        return;

    if (list_handle->mutex) {
        gPlatformIf->mutex_lock(list_handle->mutex);
    }

    head = list_handle->head;
    p = head;

    while (p != NULL) {
        if (func != NULL) {
            func(p->data);
        }
        p = p->next;
    }

    if (list_handle->mutex) {
        gPlatformIf->mutex_unlock(list_handle->mutex);
    }
}
