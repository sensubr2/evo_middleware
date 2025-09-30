/******************************************************************************
	Copyright 	: NDS 2009. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Memory pool utilities
	Created		: 17/02/2009
******************************************************************************/

#ifndef _UTIL_MEM_POOL_H_
#define _UTIL_MEM_POOL_H_

typedef struct mem_pool {
	char* 	mem_pool_storage;
	int		nb_elements;
	int		elem_size;
	char*	current_elem;
	int		current_pos;
}mem_pool_t;

int		mem_pool_new		(mem_pool_t* mem_pool, int nb_elems, int elem_size);
char* 	mem_pool_get_first	(mem_pool_t* mem_pool);
char* 	mem_pool_get_next	(mem_pool_t* mem_pool);
char* 	mem_pool_get_current(mem_pool_t* mem_pool);


#endif /* _UTIL_MEM_POOL_H_ */
