/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Generic linked list functionality
	Created		: 19/02/2010
******************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include "util_array_list.h"

/**
 *
 */
array_list_t* 	array_list_create	(void* content, int data_type){
	array_list_t* 	a_list;

	a_list = malloc(sizeof(array_list_t));
	a_list->content 	= content;
	a_list->data_type 	= data_type;
	a_list->index		= 0;
	a_list->next		= NULL;
	return a_list;
}

/**
 *
 */
array_list_t* 	array_list_add 	(array_list_t* prev_node, void* content, int data_type){
	array_list_t* 	a_list;

	if (!prev_node){
		printf("Prev node doesn't exist! \n");
		return NULL;
	}
	a_list = malloc(sizeof(array_list_t));
	a_list->content 	= content;
	a_list->data_type 	= data_type;
	a_list->index		= prev_node->index + 1;
	prev_node->next		= a_list;
	a_list->next		= NULL;
	return a_list;
}

/**
 *
 */
void*	array_list_get_content	(array_list_t* node, int* data_type){
	if (!node){
		printf("Node doesn't exist! \n");
		return NULL;
	}
	*data_type = node->data_type;
	return node->content;
}

