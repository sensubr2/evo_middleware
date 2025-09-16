#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include "llist.h"
#include "catalog.h"


/* this variable is defined in static_catalog and dynamic_catalog */
extern llist *p_catalog;


void release_catalog(void)
{        
    while (p_catalog)
    {
	catalog_entry *p_entry = p_catalog->p_data;
	/* remove it from the list (free list node) */
	p_catalog = llist_remove(p_catalog);
	/* free string */
	free(p_entry->p_name);
	/* free the entry itself */
	free(p_entry);
	
/*  printf("freeing catalog entry for %s\n", p_entry->p_name); */
    }
}

void print_catalog()
{
    int i = 0;
    llist *p_current = p_catalog;
    catalog_entry *p_entry;
    
    printf("CATALOG:\n"
	   "-------\n");
    if (p_current == NULL)
    {
	printf("Catalog is Empty (i.e. no stream files were found)\n");
    }
    else
    {
	while (p_current != NULL)
	{
	    p_entry = (catalog_entry*)p_current->p_data;	    
	    printf("[%d] - %s\n", i, p_entry->p_name);
	    p_current = llist_next(p_current);
	    ++i;
	}
	printf("Please enter choice [0 - %d]:\n", i-1);
    }
}

const char *get_catalog_entry(int i)
{    
    llist *p_current = p_catalog;

    while ((p_current != NULL) && (i > 0))
    {
	p_current = llist_next(p_current);
	i--;
    }
    
    if (p_current)
    {
	return ((catalog_entry*)(p_current->p_data))->p_name;
    }
    return NULL;
}
