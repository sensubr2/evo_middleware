#include <stdlib.h>
#include <string.h> /* for memset() */
#include <stdio.h>  /* for printf() */
#include "llist.h"

llist *llist_add_before(llist *p_head, void *p_data)
{
    llist *p_new = malloc(sizeof(llist));

    if (p_new)
    {
	memset(p_new, 0, sizeof(llist));
	
	p_new->p_data = p_data;
	p_new->p_next = p_head;

	if (p_head)
	{
	    if (p_head->p_prev)
	    {
		p_head->p_prev->p_next = p_new;
	    }
	    p_head->p_prev = p_new;	    
	}
    }
    else
    {
	printf("failed to allocate memory for new llist\n");
    }
    return p_new;
}

llist *llist_find(llist *p_head, llist_comparator comp, void *p_data)
{
    llist *p_iter = p_head;
    
    while (p_iter != NULL)
    {
	if (comp(p_iter->p_data, p_data) == 0)
	{
	    break;
	}
	p_iter = p_iter->p_next;
    }
    return p_iter;
}

llist *llist_remove(llist *p_llist)
{
    llist *p_prev, *p_next;
    
    if (p_llist)
    {
	p_prev = p_llist->p_prev;
	p_next = p_llist->p_next;

	if (p_prev)
	{
	    p_prev->p_next = p_llist->p_next;
	}
	if (p_next)
	{
	    p_next->p_prev = p_llist->p_prev;
	}
	free(p_llist);
    }
    return p_next;
}

llist *llist_next(llist *p_llist)
{
    if (p_llist)
    {
	p_llist = p_llist->p_next;
    }
    return p_llist;
}

/* get previous node in list */
llist *llist_prev(llist *p_llist)
{
    if (p_llist)
    {
	p_llist = p_llist->p_prev;
    }
    return p_llist;
}
