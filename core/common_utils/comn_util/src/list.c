/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:	PDL
*  Task/Module Name		:	Common Utils
*  File Name			:	list.c
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Linked List Implementation.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007		1.00		vijayr			Initial version
*
******************************************************************************/

#include <stdio.h>
#include "list.h"
#include "memhelper.h"

typedef struct node_ {

	struct node_ *next;
	struct node_ *prev;
	void *data;

} NODE;

typedef struct list_ {

	NODE *head;
	NODE *tail;
	int num;
	int pos;
	NODE *cur;

} LIST;

List List_New (void)
{
	LIST *list = (LIST *) malloc (sizeof(LIST));

	if (list != NULL) {

		list->tail = list->head = list->cur = (NODE *)NULL;
		list->num = 0;
		list->pos = INVALID_INDEX;
	}

	return (List) list;
}

BOOLEAN List_IsMember (List list, const void *data)
{
	LIST *ll= (LIST *)list;
	NODE *node;

	for (node = ll->head; node != NULL; node = node->next) {

		if (node->data == data)
			return TRUE;
	}

	return FALSE;
}

void* List_Remove (List list)
{
	LIST *ll= (LIST *)list;
	NODE *node;
	void *data = NULL;

	if (ll->cur) {

		node = ll->cur;
		data = node->data;

		ll->num--;

		if (node->next) {

			(node->next)->prev = node->prev;
			ll->cur = node->next;
		}
		else {

			ll->pos--;
			ll->cur = node->prev;
		}

		if (node->prev) {

			(node->prev)->next = node->next;
		}

		if (ll->head == node) {

			ll->head = node->next;
		}

		if (ll->tail == node) {

			ll->tail = node->prev;
		}

		free (node);
	}

	return data;
}

BOOLEAN List_RemoveData (List list, const void *data)
{
	if (List_Find(list, data) >= 0) {

		return List_Remove(list) == NULL ? FALSE : TRUE;
	}

	return FALSE;
}

void List_Delete (List list)
{
	List_Clear(list);

	free (list);
}

void List_Clear (List list)
{
	List_GetFirst(list);

	while (List_Remove(list)) {
		;
	}
}

ULONG List_GetNumberOfItems (List list)
{
	LIST *ll= (LIST *)list;

	return ll->num;
}

LONG List_GetIndex (List list)
{
	LIST *ll= (LIST *)list;

	return ll->pos;
}

LONG List_Find (List list, const void *data)
{
	LIST *ll= (LIST *)list;
	NODE *node;
	int index;

	for (node = ll->head, index = 0; node != NULL;
		 node = node->next, index++) {

		if (node->data == data) {

			ll->pos = index;
			ll->cur = node;
			return index;
		}
	}

	return INVALID_INDEX;
}

LONG List_FindNext (List list, const void *data)
{
	LIST *ll= (LIST *)list;
	NODE *node;
	int index;

	if (ll->cur) {

		for (node = (ll->cur)->next, index = ll->pos + 1; node != NULL;
			 node = node->next, index++) {

			if (node->data == data) {

				ll->pos = index;
				ll->cur = node;
				return index;
			}
		}
	}

	ll->pos = INVALID_INDEX;
	ll->cur = NULL;
	return INVALID_INDEX;
}

LONG List_FindPrevious (List list, const void *data)
{
	LIST *ll= (LIST *)list;
	NODE *node;
	int index;

	if (ll->cur) {

		for (node = (ll->cur)->prev, index = ll->pos - 1; node != NULL;
			 node = node->prev, index--) {

			if (node->data == data) {

				ll->pos = index;
				ll->cur = node;
				return index;
			}
		}
	}

	ll->pos = INVALID_INDEX;
	ll->cur = NULL;
	return INVALID_INDEX;
}

void* List_GetDataAtIndex (List list, ULONG index)
{
	LIST *ll= (LIST *)list;
	NODE *node;
	ULONG i;

	if ((ll->pos + 1 == index) && (ll->pos >= 0)) {

		return List_GetNext(list);
	}

	for (node = ll->head, i = 0; node != NULL;
		 node = node->next, i++) {

		if (i == index) {

			ll->pos = index;
			ll->cur = node;
			return (ll->cur)->data;
		}
	}

	ll->pos = INVALID_INDEX;
	ll->cur = NULL;
	return NULL;
}

void* List_Get (List list)
{
	LIST *ll = (LIST *)list;

	if (ll->cur) {

		return (ll->cur)->data;
	}

	ll->pos = INVALID_INDEX;
	ll->cur = NULL;
	return NULL;
}

void* List_GetNext (List list)
{
	LIST *ll = (LIST *)list;

	if (ll->cur && (ll->cur)->next) {

		ll->cur = (ll->cur)->next;
		ll->pos++;
		return (ll->cur)->data;
	}

	ll->pos = INVALID_INDEX;
	ll->cur = NULL;
	return NULL;
}

void* List_GetPrevious (List list)
{
	LIST *ll = (LIST *)list;

	if (ll->cur && (ll->cur)->prev) {

		ll->pos--;
		ll->cur = (ll->cur)->prev;
		return (ll->cur)->data;
	}

	ll->pos = INVALID_INDEX;
	ll->cur = NULL;
	return NULL;
}

void* List_GetFirst (List list)
{
	LIST *ll = (LIST *)list;

	if (ll->head) {

		ll->cur = ll->head;
		ll->pos = 0;
		return (ll->cur)->data;
	}

	ll->pos = INVALID_INDEX;
	ll->cur = NULL;
	return NULL;
}

void* List_GetLast (List list)
{
	LIST *ll = (LIST *)list;

	if (ll->tail) {

		ll->cur = ll->tail;
		ll->pos = ll->num - 1;
		return (ll->tail)->data;
	}

	ll->pos = INVALID_INDEX;
	ll->cur = NULL;
	return NULL;
}

ULONG List_Insert (List list, const void *data)
{
	LIST *ll = (LIST *)list;
	NODE *node;

    node = (NODE *) malloc (sizeof(NODE));

	node->data = (void *)data;

	ll->num++;

	if (ll->cur) {

		node->prev = (ll->cur)->prev;

		if (node->prev) {

			(node->prev)->next = node;
		}

		node->next = ll->cur;
		(node->next)->prev = node;
	}
	else {

		node->prev = ll->tail;

		if (node->prev) {

			(node->prev)->next = node;
		}

		node->next = NULL;
		ll->tail = node;
		ll->pos = ll->num - 1;
	}

	if (ll->head == ll->cur) {

		ll->head = node;
	}

	ll->cur = node;

	return ll->pos;
}

ULONG List_Append (List list, const void *data)
{
	LIST *ll = (LIST *)list;

	ll->cur = NULL;
	ll->pos = INVALID_INDEX;

	return List_Insert(list, data);
}

ULONG List_InsertAtIndex (List list, const void *data, ULONG index)
{
	LIST *ll = (LIST *)list;
	NODE *node;
	ULONG i;

	for (node = ll->head, i = 0; node != NULL; node = node->next, i++) {

		if (i == index) {

			ll->cur = node;
			ll->pos = index;
			return List_Insert(list, data);
		}
	}

	ll->cur = NULL;
	ll->pos = INVALID_INDEX;
	return List_Insert(list, data);
}

ULONG List_Prepend (List list, const void *data)
{
	LIST *ll = (LIST *)list;

	ll->cur = ll->head;
	ll->pos = 0;

	return List_Insert(list, data);
}
