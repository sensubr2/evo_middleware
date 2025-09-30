/******************************************************************************
	Copyright 	: NDS 2009. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Memory pool utilities
	Created		: 17/02/2009
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "util_mem_pool.h"
#include "snmp_os_abs.h"
#include "util_trace.h"

/**
 *
 */
int mem_pool_new(mem_pool_t* mem_pool, int nb_elems, int elem_size){
	int		mem_pool_size;

	mem_pool->nb_elements 		= nb_elems;
	mem_pool->elem_size 		= elem_size;
	mem_pool_size 				= nb_elems * elem_size;
	mem_pool->mem_pool_storage 	= abs_malloc(mem_pool_size);
	if (mem_pool->mem_pool_storage == NULL){
		TRACE(TRACE_FATAL, __FILE__, __LINE__, "No memory available");
		return -1;
	}
	TRACE(TRACE_DEBUG, __FILE__, __LINE__, "Created mempool at adr %p with size %d bytes\n",
			mem_pool->mem_pool_storage, mem_pool_size);

	memset(mem_pool->mem_pool_storage, 0, mem_pool_size);
	mem_pool->current_elem 		= mem_pool->mem_pool_storage;
	mem_pool->current_pos 		= 0;
	return 0;
}

/**
 *
 */
char* mem_pool_get_first(mem_pool_t* mem_pool){
	return mem_pool->mem_pool_storage;
}


/**
 *
 */
char* mem_pool_get_next(mem_pool_t* mem_pool){
	if (mem_pool->current_pos >= mem_pool->nb_elements) {
		return NULL;
	}
	else {
		mem_pool->current_pos++;
		mem_pool->current_elem += mem_pool->elem_size;
		return mem_pool->current_elem;
	}
}

/**
 *
 */
char* mem_pool_get_current(mem_pool_t* mem_pool){
	if (mem_pool->current_pos >= mem_pool->nb_elements) {
		return NULL;
	}
	return mem_pool->current_elem;
}

