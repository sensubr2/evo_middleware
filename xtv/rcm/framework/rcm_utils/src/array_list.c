/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This file implements ArrayList.h


\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

#include <string.h>
#include <stdio.h>

/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "array_list.h"
#include "xtv1_037.h" /* For RCM errors */

/*****************************************************************************\
\Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("array_list.c", RCM)

#define ARRAY_LIST_PHASE_INIT			(1)
#define	AL_ILLEGAL_INDEX				(-1)
#define ITERATOR_IS_USED(flags)			( ((flags) & F_AL_ITERATORS_FLAGS_USED) > 0 )

#define AL_CHAR_MASK	(0xff)
#define AL_SHORT_MASK	(0xffff)
#define AL_CHAR_SIZE	(8)
#define AL_SHORT_SIZE	(16)

typedef struct _OBJECT_ENTRY{
	ARRAY_LIST_NODE_HEADER	header;
	int						obj;
}OBJECT_ENTRY;

typedef struct _AL_HANDLE_FIELDS{
	XUSHORT	index;
	XUCHAR	phase;
	XUCHAR	list_id;
} AL_HANDLE_FIELDS;

/*****************************************************************************\
\Constants
\*****************************************************************************/

/*****************************************************************************\
\Variables
\*****************************************************************************/
static XUCHAR id_generator = 0;

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/

/********************************************************************
Forward declarations of private functions
********************************************************************/


/*---------------------------------------------------------------------------*/
PRVFUNC int handle2index(
						 _in_	ARRAY_LIST const	*p_list,
						 _in_	ARRAY_LIST_HANDLE	handle,
	_out_	XBOOL				*p_validation);
/*!<
\Description:			Translates handle to list index and tells whether this
is a valid handle. A handle is valid if the phase of the
node is similar to the phase in the handle.
A handle is a XULONG combined of two XUSHORTs. The more
significant XUSHORT holds the phase. The other holds the
index.
\Parameters:
\- p_list :		The list to extract the handle from.
\- handle :		The handle to translate.
\- p_validation : Tells if the handle is valid.
\Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC int removeFromList(
						   _in_	ARRAY_LIST	*p_list,
						   _in_	int			listHead,
						   _in_	int			delNode
						   );
/*!<
\Description:		Removes item from a linked list and returns the new index
of the list's head.
\Parameters:
\- p_list :	the list within the linked list exists.
\- listHead : the index of the linked list's head.
\- delNode :	the index of the deleted item.
\Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC int addToList(
					  _in_	ARRAY_LIST	*p_list,
					  _in_	int			listHead,
					  _in_	int			newNode
					  );
/*!<
\Description:		Adds item to a linked list inside the array-list.
\Parameters:
\- p_list :	the array-list.
\- listHead : the linked list's head.
\- newNode :	the new item's index.
\Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC void * getIndex(
						_in_	const ARRAY_LIST	*p_list,
						_in_	int					array_index
						);
/*!<
\Description:		Returns pointer to the item in the given index.
	\Parameters:
		\- p_list :	array-list
		\- index :	the index of the wanted item.
	\Returns: XNULL on error.
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC AL_ITERATOR* getFreeIterator(
							_in_	ARRAY_LIST		*p_list
							);
/*!<
\Description:		Finds a free iterator slot
	\Parameters:
		\- p_iterators :	iterators set
	\Returns: AL_ILLEGAL_ITERATOR_HANDLE on error, valid value otherwise.
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC ARRAY_LIST_HANDLE moveIteratorToIndex(
							_in_	AL_ITERATOR	*p_itr,
							_in_	int			array_index
							);
/*!<
\Description: Moves the given iterator to the given position. Assuming p_list
				is not null and handle is valid. new position may be ILLEGAL.
	\Parameters:
		\- p_list :	Array list
		\- handle : Iterator handle
	\Returns:
\*---------------------------------------------------------------------------*/

#ifdef DEAD_CODE

/*---------------------------------------------------------------------------*/
PRVFUNC void initIterators(
							_in_	ARRAY_LIST					*p_list
							);
/*!<
\Description: initialize all iterators of given ArrayList.
	\Parameters:
		\- p_list :	Array list to init.
	\Returns:
\*---------------------------------------------------------------------------*/

#endif

/*---------------------------------------------------------------------------*/
PRVFUNC void NotifyIteratorItemRemoved(
	_in_ AL_ITERATOR		*p_itr,
	_in_ ARRAY_LIST_HANDLE	handle);
/*!<
\Description: notifies the iterator on the removal of the item
\Parameters:
	\- p_itr:
	\- handle:
\Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC void NotifyIteratorItemAdded(
	_in_ AL_ITERATOR		*p_itr,
	_in_ ARRAY_LIST_HANDLE	handle);
/*!<
	\Description: notifies the iterator on the addition of the item
	\Parameters:
		\- p_itr:
		\- handle:
	\Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS AL_ParseHandle(
	_in_	ARRAY_LIST_HANDLE	handle,
	_out_	AL_HANDLE_FIELDS	*p_fields);
/*!<
	\Description: Parse an ArrayList handle into fields.
	\Parameters:
		\- handle:
		\- p_fields:
	\Returns:X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC ARRAY_LIST_HANDLE AL_CreateHandle(_in_ AL_HANDLE_FIELDS *p_fields);
/*!<
	\Description: Creates a handle from given handle fields struct.
	\Parameters:
		\- p_fields:
	\Returns: The generated handle.
\*---------------------------------------------------------------------------*/


/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/********************************************************************
Implementation of h file functions
********************************************************************/

/*===========================================================================*/
PUBFUNC void AL_Init(_out_ ARRAY_LIST* p_list)
{
	XDEBUG_DEFINE_FUNC(AL_Init)

	ARRAY_LIST_NODE_HEADER *current;
	XUSHORT i;

	for (i = 0; i < p_list->capacity; i++)
	{
		current = &(p_list->headers_buffer[i]);
		current->next = (i + 1);
		current->prev = i - 1;
		current->phase = ARRAY_LIST_PHASE_INIT;
	}

	/* Fine tuning  - fixing the edges */
	current = &(p_list->headers_buffer[0]);
	current->prev += p_list->capacity;
	current = &(p_list->headers_buffer[(p_list->capacity)-1]);
	current->next = 0;

	p_list->allocHead = AL_ILLEGAL_INDEX;
	p_list->size = 0;
	p_list->freeHead = 0;

	for (i = 0; i < AL_MAX_ITERATORS ; i++){
		p_list->iterators[i].flags = F_AL_ITERATORS_FLAGS_NONE;
		p_list->iterators[i].p_al = p_list;
		p_list->iterators[i].elemHandle = AL_ILLEGAL_ITERATOR_HANDLE;
	}

	/* setting list's id and increment the generator */
	p_list->id = id_generator;
	++id_generator;
	XDEBUG_ASSERT(id_generator != 0);
}
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC void AL_Term(void)
{
	id_generator = 0;
}
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS AL_AddElem(
						   _in_		ARRAY_LIST			*p_list,
						   _in_		void				*p_element,
						   _out_	ARRAY_LIST_HANDLE	*p_handle
						   )
{
	XDEBUG_DEFINE_FUNC(AL_AddElem)

	XSTATUS					stat = X_OK;
	XUSHORT					array_index;
	int						i;
	void					*p_target = XNULL;

	/* ensuring null values */
	XDEBUG_ASSERT(p_list && p_handle);

	if(p_list->size >= p_list->capacity)
	{
		XDEBUG_ERROR_2(0u, "list is full in: 0x%x ID: %d", p_list, p_list->id);
		XERR_RAISE(stat, XRCM_ERR_CANT_ALLOCATE);
	}

	/* creating handle fields */
	array_index = p_list->freeHead;

	/* update the list size */
	++(p_list->size);
	
	/* move the slot from the free list to the allocated list */
	p_list->freeHead = removeFromList(p_list, p_list->freeHead, array_index);
	p_list->allocHead = addToList(p_list, p_list->allocHead, array_index);

	p_target = getIndex(p_list, array_index);

	if(p_element)
	{
	// copy the content to the objects buffer
	memcpy(p_target, p_element, p_list->elemSize);
	}

	stat = AL_Index2Handle(p_list, array_index, p_handle);
	XERR_AB(stat == X_OK && *p_handle != AL_ILLEGAL_HANDLE);

	/* Update iterators after the addition */
	for (i = 0; i < AL_MAX_ITERATORS; ++i)
	{
		if(p_list->iterators[i].flags & F_AL_ITERATORS_FLAGS_USED)
		{
			NotifyIteratorItemAdded(&p_list->iterators[i], *p_handle);
		}
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_handle = AL_ILLEGAL_HANDLE;
	}

	return stat;
}
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS AL_IsYourHandle(
	_in_	ARRAY_LIST			*p_list, 
	_in_	ARRAY_LIST_HANDLE	handle,
	_out_	XBOOL				*p_result)
{
	XDEBUG_DEFINE_FUNC(AL_IsYourHandle)
	
	XSTATUS				stat = X_OK;
	AL_HANDLE_FIELDS	fields;

	XDEBUG_ASSERT(p_list && p_result);

	/* return value init */
	*p_result = XFALSE;

	if(handle != AL_ILLEGAL_HANDLE)
	{
		stat = AL_ParseHandle(handle, &fields);
		XERR_OK_AB(stat);

		if(fields.list_id == p_list->id)
		{
			*p_result = XTRUE;
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS AL_GetElem(
						   _in_		const ARRAY_LIST	*p_list,
						   _in_		ARRAY_LIST_HANDLE	handle,
	_out_	void				**p_elem)
{
	XDEBUG_DEFINE_FUNC(AL_GetElem)

	XSTATUS	stat = X_OK;
	XBOOL	validation;
	int		array_index;

	array_index = handle2index(p_list, handle, &validation);

	/* if array_index is illegal it is because the handle is invalid */
    if ( (array_index == AL_ILLEGAL_INDEX) || !validation) {
        XERR_RAISE(stat, XRCM_ERR_INVALID_HANDLE);
    }

	*p_elem = getIndex(p_list, array_index);

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_elem = XNULL;
	}

	return stat;
}
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS AL_RemoveElem(
							  _in_	ARRAY_LIST			*p_list,
							  _in_	ARRAY_LIST_HANDLE	handle)
{
	XDEBUG_DEFINE_FUNC(AL_RemoveElem)

	XSTATUS	stat = X_OK;
	int		array_index;
	XBOOL	validation;
	/* Used for iteration over the Array list iterators */
	int		i;

	array_index = handle2index(p_list, handle, &validation);
	XERR_AB((array_index != AL_ILLEGAL_INDEX) && validation);

	/* Update iterators if the last returned element of any of them is the
	removed item */
	for (i = 0; i  < AL_MAX_ITERATORS; ++i)
	{
		if(p_list->iterators[i].flags & F_AL_ITERATORS_FLAGS_USED)
		{
			NotifyIteratorItemRemoved(&p_list->iterators[i], handle);
		}
	}

	/* update the phase of the slot */
	++(p_list->headers_buffer[array_index].phase);
	if (p_list->headers_buffer[array_index].phase == 0)
	{
		p_list->headers_buffer[array_index].phase = ARRAY_LIST_PHASE_INIT;
	}
	p_list->size --;

	/* removing from the allocated list */
	p_list->allocHead = removeFromList(p_list, p_list->allocHead, array_index);

	/* adding to the free list */
	p_list->freeHead = addToList(p_list, p_list->freeHead, array_index);

	XDEBUG_EXIT_POINT;

	return stat;
}
/*===========================================================================*/

#ifdef DEAD_CODE
/*===========================================================================*/
PUBFUNC void AL_PrintList(
						  _in_		ARRAY_LIST			*p_list
						  )
{
	XDEBUG_DEFINE_FUNC(AL_PrintList)
}
/*===========================================================================*/

#endif

/*===========================================================================*/
PUBFUNC XSTATUS AL_GetHandleByElem(
								   _in_		ARRAY_LIST			*p_list,
								   _in_		AL_FILTER_FUNC		filter,
								   _in_		void				*data,
								   _out_	ARRAY_LIST_HANDLE	*p_handle)
{
	XDEBUG_DEFINE_FUNC(AL_GetHandleByElem)

	XSTATUS	stat = X_OK;
	XUSHORT	array_index, i;
	XBOOL	compareResult = XFALSE;
	void	*p_obj;

	/* ensuring null values */
	XERR_AB(p_list && filter);

	/* return value init */
	*p_handle = AL_ILLEGAL_HANDLE;

	array_index = (int)p_list->allocHead;

	for (i = 0 ; i < p_list->size ; i++){

		p_obj = getIndex(p_list, array_index);

		compareResult = filter(p_obj, data);

		if (compareResult == XTRUE)
		{
			break;
		}

		array_index = p_list->headers_buffer[array_index].next;
	}

	if (compareResult == XTRUE)
	{
		stat = AL_Index2Handle(p_list, array_index, p_handle);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	if (stat != X_OK)
	{
		*p_handle = AL_ILLEGAL_HANDLE;
	}

	return stat;
}
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS AL_IsFull(
						  _in_	ARRAY_LIST	*p_list,
						  _out_	XBOOL		*p_full
						  )
{
	*p_full = ((p_list->capacity == p_list->size) ? XTRUE : XFALSE);
	return X_OK;
}
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS AL_GetIterator(
						  _in_	ARRAY_LIST			*p_list,
						  _out_	AL_ITERATOR			**p_itr
						  )
{
	XDEBUG_DEFINE_FUNC(AL_GetIterator)

	XSTATUS stat = X_OK;

	/* ensuring null values */
	XERR_AB(p_list && p_itr);

	/* Calling to find free slot */
	*p_itr = getFreeIterator(p_list);

	/* if no iterator available */
	XERR_AB(*p_itr);

	/* marking the iterator slot as captured */
	(*p_itr)->flags |= F_AL_ITERATORS_FLAGS_USED;

	/* Iterator init */
	moveIteratorToIndex(*p_itr, p_list->allocHead);

	XDEBUG_EXIT_POINT;

	return stat;
}
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS AL_CloseIterator(_in_	AL_ITERATOR	*p_itr)
{
	XDEBUG_DEFINE_FUNC(AL_CloseIterator)

	XSTATUS stat = X_OK;

	XERR_AB(p_itr);

	/* marking the iterator slot as free */
	p_itr->flags &= ~F_AL_ITERATORS_FLAGS_USED;

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS AL_Iterator_GetNext(
	_in_	AL_ITERATOR			*p_itr,
	_out_	ARRAY_LIST_HANDLE	*p_elemHandle)
{
	XDEBUG_DEFINE_FUNC(AL_Iterator_GetNext)

	XSTATUS	stat = X_OK;
	int		array_index;
	XBOOL	validation;

	/* ensuring null values */
	XERR_AB(p_itr && p_elemHandle);

	*p_elemHandle = p_itr->elemHandle;

	if (*p_elemHandle != AL_ILLEGAL_HANDLE)
	{
		array_index = handle2index(p_itr->p_al, p_itr->elemHandle, &validation);
		XERR_AB(validation && (array_index != AL_ILLEGAL_INDEX));

		array_index = p_itr->p_al->headers_buffer[array_index].next;
		if (array_index == p_itr->p_al->allocHead)
		{
			/* Reaching the end of the list */
			p_itr->elemHandle = AL_ILLEGAL_HANDLE;
		}
		else
		{
			moveIteratorToIndex(p_itr, array_index);
		}
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_elemHandle = AL_ILLEGAL_HANDLE;
	}

	return stat;
}
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS AL_Iterator_HasNext(
	_in_	AL_ITERATOR	*p_itr,
	_out_	XBOOL		*p_has_next)
{
	XDEBUG_DEFINE_FUNC(AL_Iterator_HasNext)

	XSTATUS					stat = X_OK;

	/* return value init */
	*p_has_next = XFALSE;

	/* ensuring parameters validation */
	XERR_AB(p_itr != XNULL && (p_itr->flags & F_AL_ITERATORS_FLAGS_USED) );

	/* if the iterator isn't already passed the last item */
	if (p_itr->elemHandle != AL_ILLEGAL_HANDLE)
	{
		*p_has_next = XTRUE;
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_has_next = XFALSE;
	}

	return stat;
}
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS AL_Iterator_GetPrev(
	_in_	AL_ITERATOR			*p_itr,
	_out_	ARRAY_LIST_HANDLE	*p_elemHandle)
{
	XDEBUG_DEFINE_FUNC(AL_Iterator_GetPrev)

	XSTATUS					stat = X_OK;
	int						array_index;
	XBOOL					validation;

	/* ensuring null values */
	XERR_AB(p_itr && p_elemHandle);

	array_index = handle2index(p_itr->p_al, p_itr->elemHandle, &validation);
	XDEBUG_ASSERT(validation);

	if(array_index == p_itr->p_al->allocHead)
	{
		/* if this is the first item in the list, don't move the iterator, and
		return illegal handle */
		*p_elemHandle = AL_ILLEGAL_HANDLE;
	}
	else
	{
		if(array_index == AL_ILLEGAL_INDEX)
		{
			array_index = p_itr->p_al->allocHead;
			if(array_index != AL_ILLEGAL_INDEX)
			{
				/* if there are element(s) in the list,
				point the iterator to the list's tail */
				array_index = p_itr->p_al->headers_buffer[array_index].prev;
			}
		}
		else
		{
			/* the node has previous */
			array_index = p_itr->p_al->headers_buffer[array_index].prev;
		}
		*p_elemHandle = moveIteratorToIndex(p_itr, array_index);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_elemHandle = AL_ILLEGAL_HANDLE;
	}

	return stat;
}
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS AL_Iterator_HasPrev(
	_in_	AL_ITERATOR	*p_itr,
	_out_	XBOOL		*p_has_prev)
{
	XDEBUG_DEFINE_FUNC(AL_Iterator_HasPrev)

	XSTATUS					stat = X_OK;
	int						array_index;
	XBOOL					validation;

	/* return value init */
	*p_has_prev = XTRUE;

	/* ensuring parameters validation */
	XERR_AB(p_itr != XNULL && (p_itr->flags & F_AL_ITERATORS_FLAGS_USED) );

	array_index = handle2index(p_itr->p_al, p_itr->elemHandle, &validation);
	XDEBUG_ASSERT(validation);

	/* the next if is entered if the itr points to the first element or there
	are no elements at all in the list */
	if(p_itr->p_al->allocHead == array_index)
	{
		*p_has_prev = XFALSE;
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_has_prev = XFALSE;
	}

	return stat;
}
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS AL_Index2Handle(
						  _in_		ARRAY_LIST			*p_list,
						  _in_		int					array_index,
						  _out_		ARRAY_LIST_HANDLE	*p_handle
						  )
{
	/* XDEBUG_DEFINE_FUNC(AL_Index2Handle) */

	AL_HANDLE_FIELDS fields;

	/* return value init */
	*p_handle = AL_ILLEGAL_HANDLE;

	/* fields init */
	fields.list_id = p_list->id;

	/* handle is valid only if array_index in range */
	if(array_index < p_list->capacity && array_index >= 0)
	{
		fields.phase = p_list->headers_buffer[array_index].phase;
		fields.index = (XUSHORT)array_index;
		*p_handle = AL_CreateHandle(&fields);
	}

	return X_OK;
}
/*===========================================================================*/

PUBFUNC XSTATUS AL_GetSize(
						   _in_		ARRAY_LIST			*p_list,
						   _out_	int					*p_size)
{
	/* XDEBUG_DEFINE_FUNC(AL_GetSize) */

	*p_size = p_list->size;

	return X_OK;
}

/********************************************************************
Implementation of private functions
********************************************************************/

/*===========================================================================*/
PRVFUNC void * getIndex(const ARRAY_LIST * p_list, int array_index){

	/* XDEBUG_DEFINE_FUNC(getIndex) */

	XUCHAR * ptr;

	if ( array_index < 0 || array_index >= p_list->capacity)
		return XNULL;

	ptr = (XUCHAR *)p_list->objects_buffer + array_index*(p_list->elemSize);

	return (void *)ptr;
}
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC int removeFromList(ARRAY_LIST * p_list, int listHead, int delNode){

	ARRAY_LIST_NODE_HEADER *node, *other;

	node = &p_list->headers_buffer[delNode];

	/* if the removed item is the list head */
	if (listHead == delNode)
	{
		// if delNode is the only in the list
		if (p_list->headers_buffer[delNode].next == delNode)
			return AL_ILLEGAL_INDEX;
		// else
		listHead = p_list->headers_buffer[delNode].next;
	}
	/* Stitching the list */
	other = &p_list->headers_buffer[node->next];
	other->prev = node->prev;
	other = &p_list->headers_buffer[node->prev];
	other->next = node->next;

	return listHead;
}
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC int addToList(ARRAY_LIST * p_list, int listHead, int newNode){

	ARRAY_LIST_NODE_HEADER *node, *other;

	node = &p_list->headers_buffer[newNode];

	/* if list is empty */
	if (listHead == AL_ILLEGAL_INDEX){
		node->next = node->prev = newNode;
		return newNode;
	}

	/* else adding & stitching at the end of the list */

	/*point other to the list's head */
	other = &p_list->headers_buffer[listHead];
	node->next = listHead;
	node->prev = other->prev; // points to end of list (circular)
	other->prev = newNode;

	/* point other to newNode prev */
	other = &p_list->headers_buffer[node->prev];
	other->next = newNode;

	return listHead;
}
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC int handle2index(
						 _in_	ARRAY_LIST const	*p_list,
						 _in_	ARRAY_LIST_HANDLE	handle,
						 _out_	XBOOL				*p_validation)
{
	XDEBUG_DEFINE_FUNC(handle2index)

	XSTATUS					stat = X_OK;
	AL_HANDLE_FIELDS		fields;
	ARRAY_LIST_NODE_HEADER	*p_node;
	int						result;

	/* init value for validation */
	*p_validation = XFALSE;
	result = AL_ILLEGAL_INDEX;

	if(handle != AL_ILLEGAL_HANDLE)
	{
		stat = AL_ParseHandle(handle, &fields);
		XERR_OK_AB(stat);

		/* only if the index is in range and the list_id match check 
		the phase validity */
		if(fields.index < p_list->capacity && fields.list_id == p_list->id)
	{
			p_node = &p_list->headers_buffer[fields.index];

			/* only if phase is match return the index */
			if(p_node->phase == fields.phase)
	{
	*p_validation = XTRUE;
				result = fields.index;
			}
	}
	}

	XDEBUG_EXIT_POINT;

	return result;
}
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC AL_ITERATOR* getFreeIterator(_in_ ARRAY_LIST *p_list)
{
	int result = 0;

	for ( ; result < AL_MAX_ITERATORS ; result ++)
	{
		if ( ! ITERATOR_IS_USED(p_list->iterators[result].flags) )
		{
			/* Found a free iterator */
			break;
		}
	}
	/* Make sure some free iterator was found successfully */
	if (result == AL_MAX_ITERATORS)
			return XNULL;

	return &p_list->iterators[result];
}

/*===========================================================================*/

/*===========================================================================*/
PRVFUNC ARRAY_LIST_HANDLE moveIteratorToIndex(
							_in_	AL_ITERATOR	*p_itr,
	_in_	int			array_index)
{
	ARRAY_LIST_HANDLE		result;

	if (array_index == AL_ILLEGAL_INDEX){
		result = (ARRAY_LIST_HANDLE)AL_ILLEGAL_HANDLE;
	}
	else
	{
		AL_Index2Handle(p_itr->p_al, array_index, &result);
	}

	p_itr->elemHandle = result;

	return result;
}

#ifdef DEAD_CODE

PRVFUNC void initIterators(_in_ ARRAY_LIST *p_list)
{
	int i = 0;

	for ( ; i < AL_MAX_ITERATORS ; i++){
		p_list->iterators[i].flags = F_AL_ITERATORS_FLAGS_NONE;
		p_list->iterators[i].p_al = p_list;
	}
}

#endif

/*---------------------------------------------------------------------------*/
PRVFUNC void NotifyIteratorItemRemoved(
	_in_ AL_ITERATOR		*p_itr,
	_in_ ARRAY_LIST_HANDLE	handle)
{
	XDEBUG_DEFINE_FUNC(NotifyIteratorItemRemoved)

	ARRAY_LIST_NODE_HEADER	*p_node;
	int						array_index;
	XBOOL					validation;

	if(p_itr->elemHandle == handle)
	{
		/* extract the array_index of current item */
		array_index = handle2index(p_itr->p_al, p_itr->elemHandle, &validation);
		XERR_AB(validation == XTRUE);

		/* get the next to this item */
		p_node = &p_itr->p_al->headers_buffer[array_index];
		array_index = p_node->next;
		
		/* if the new next item is the head of the list, the iterator reaches
		the end of the list. This case also happens if there's only one item in
		the list and it is removed now */
		if(array_index == p_itr->p_al->allocHead)
		{
			array_index = AL_ILLEGAL_INDEX;
		}

		/* move the iterator to next item */
		moveIteratorToIndex(p_itr, array_index);
	}

	XDEBUG_EXIT_POINT;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void NotifyIteratorItemAdded(
	_in_ AL_ITERATOR		*p_itr,
	_in_ ARRAY_LIST_HANDLE	handle)
{
	/* XDEBUG_DEFINE_FUNC(NotifyIteratorItemAdded) */

	if(p_itr->elemHandle == AL_ILLEGAL_HANDLE)
	{
		p_itr->elemHandle = handle;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS AL_ParseHandle(
	_in_	ARRAY_LIST_HANDLE	handle,
	_out_	AL_HANDLE_FIELDS	*p_fields)
/*!<
	\Description: Parse an ArrayList handle into fields.
	\Parameters:
		\- handle:
		\- p_fields:
	\Returns:X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AL_ParseHandle)

	/* ensuring null values */
	XDEBUG_ASSERT(p_fields);

	/* least short is the index */
	p_fields->index = (XUSHORT)(handle & AL_SHORT_MASK);
	handle >>= AL_SHORT_SIZE;

	/* next is the phase */
	p_fields->phase = (XUCHAR)(handle & AL_CHAR_MASK);
	handle >>= AL_CHAR_SIZE;

	/* next is the list id */
	p_fields->list_id = (XUCHAR)(handle & AL_CHAR_MASK);

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC ARRAY_LIST_HANDLE AL_CreateHandle(_in_ AL_HANDLE_FIELDS *p_fields)
/*!<
	\Description: Creates a handle from given handle fields struct.
	\Parameters:
		\- p_fields:
	\Returns: The generated handle.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AL_CreateHandle)

	/* init with zero */
	ARRAY_LIST_HANDLE	handle = 0L;

	XDEBUG_ASSERT(p_fields);

	/* first insert the list id */
	handle |= p_fields->list_id;
	handle <<= AL_CHAR_SIZE;

	/* next insert the phase */
	XDEBUG_ASSERT(p_fields->phase != 0);
	handle |= p_fields->phase;
	handle <<= AL_SHORT_SIZE;

	/* last insert the index */
	handle |= p_fields->index;

	return handle;
}

/*===========================================================================*/
/*									EOF										 */
/*===========================================================================*/
