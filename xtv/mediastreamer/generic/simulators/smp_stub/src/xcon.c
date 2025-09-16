#include <assert.h> /* for assert() */
#include <stdlib.h> /* for malloc() */
#include <stdio.h>  /* for printf() */
#include <string.h> /* for memset() */
#include <stdint.h> /* for uint32_t */
#include "llist.h"
#include "xcon.h"


/* private function declarations */
int compare_p_xcon(void *p_data1, void *p_data2);
int compare_id(void *p_data1, void *p_data2);
llist *FindNodeById(uint32_t id);
XCON *FindXconById(uint32_t id);

/* variables */
static llist *p_xcons = NULL;

static uint32_t unique_id = 1;


/* public functions */
uint32_t XCON_New(XCON_TYPE xcon_type)
{
    XCON *p_new_xcon = (XCON*)malloc(sizeof(XCON));
    if (p_new_xcon == NULL)
    {
	printf("ERROR: p_new_xcon is NULL\n");
	return INVALID_XCON_HANDLE;
    }
    /* add it to linked list */
    p_xcons = llist_add_before(p_xcons, p_new_xcon);
    if (p_xcons == NULL)
    {
	free(p_new_xcon);
	return INVALID_XCON_HANDLE;
    }
    
    memset(p_new_xcon, 0, sizeof(*p_new_xcon));
    /* set unique xcon id */
    p_new_xcon->id = unique_id;
    /* set xcon type */
    p_new_xcon->type = xcon_type;
    /* increment unique xcon id */
    unique_id++;
    
    return p_new_xcon->id;
}

void XCON_Free(uint32_t id)
{
    llist *p_llist, *p_next;

    assert(id != INVALID_XCON_HANDLE);   
    p_llist = FindNodeById(id);
    
    /* free XCON memory */
    assert(p_llist->p_data != NULL);
    free(p_llist->p_data);
    
    /* remove it from list */
    p_next = llist_remove(p_llist);
    
    /* fix header of xcon list if it was the one removed */
    if (p_llist == p_xcons)
    {
	p_xcons = p_next;
    }
}

XCON_TYPE XCON_GetType(uint32_t id)
{
    XCON *p_xcon = FindXconById(id);
    assert(p_xcon != NULL);
    return p_xcon->type; 
}


void XCON_SetPmt(uint32_t id, const TEST_PMT_DATA *p_pmt)
{
    XCON *p_xcon = FindXconById(id);

    assert(p_xcon != NULL);

    printf("setting PMT to xcon %lu\n", id);
    p_xcon->pmt = *p_pmt;
}

const TEST_PMT_DATA *XCON_GetPmt(uint32_t id)
{
    XCON *p_xcon = FindXconById(id);

    assert(p_xcon != NULL);
    return &p_xcon->pmt;
}

void XCON_SetDemuxInstance(uint32_t id, int instance)
{
    XCON *p_xcon = FindXconById(id);

    assert(p_xcon != NULL);
    p_xcon->demux_instance = instance;
}

uint32_t XCON_GetDemuxInstance(uint32_t id)
{
    XCON *p_xcon = FindXconById(id);

    assert(p_xcon != NULL);
    return p_xcon->demux_instance;
}


/* private functions */
int compare_p_xcon(void *p_data1, void *p_data2)
{   
    if (p_data1 == p_data2) return 0;
    return 1;
}

int compare_id(void *p_data1, void *p_data2)
{
    XCON *p_xcon = (XCON*)p_data1;
    uint32_t *p_id = (uint32_t*)p_data2;
    
    if (p_xcon->id == *p_id) return 0;
    return 1;
}

llist *FindNodeById(uint32_t id)
{
    llist *p_llist;

    assert(id != INVALID_XCON_HANDLE);
    
    if (id == INVALID_XCON_HANDLE)
    {
	printf("FindNodeById: id = INVALID_XCON_HANDLE\n");
	return NULL;
    }
    
    p_llist = llist_find(p_xcons, compare_id, &id);
    assert(p_llist != NULL);
    
    return p_llist;
}

XCON *FindXconById(uint32_t id)
{
    llist *p_llist = FindNodeById(id);
    
    assert(p_llist != NULL);
    
    if (p_llist != NULL)
    {
	return (XCON*)(p_llist->p_data);
    }
    return NULL;
}
