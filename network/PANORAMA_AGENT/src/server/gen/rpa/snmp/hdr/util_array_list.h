/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Generic array list functionality
	Created		: 19/02/2010
******************************************************************************/

#ifndef _UTIL_ARRAY_LIST_H_
#define _UTIL_ARRAY_LIST_H_

typedef struct array_list {
	void* 	content;
	int 	data_type;
	int		index;
	struct array_list*	next;
} array_list_t;

#endif /* _UTIL_ARRAY_LIST_H_ */
