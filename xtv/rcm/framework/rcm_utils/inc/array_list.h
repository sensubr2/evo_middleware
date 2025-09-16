/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose: Container used in RCM files.

\IMPLEMENTATION DETAILS: The array list is actually a linked list within
an array, so that no memory is allocated dynamically. As an obvious result,
the list is of restricted size.
The use of a linked list instead of an array enables us to insert and delete
elements in O(1). 

Additional functionalities were added to the list for future QC use, mainly
the ability to print the list contents by providing a printing function,
and finding an element's handle based on element attributes and comparator.

The Array List iterator behaves like Java's ListIterator 
i.e. When an iterator is not at the list boundaries, OBC_Iterator_GetNext 
followed by OBC_Iterator_GetPrev return the same object.
When an element is removed and and was the last element rerieved by some iterator 
than according to iteration direction and proximity to list boundaries, the 
iterator moves either to the next or previous element.

\*****************************************************************************/

#ifndef _ARRAYLIST_H_
#define _ARRAYLIST_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "xtvtypes.h"
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT 
#include "xmalloc.h"
#endif
/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define AL_ILLEGAL_HANDLE			(0)
#define AL_ILLEGAL_ITERATOR_HANDLE	(0xffffffff)
#define AL_MAX_ITERATORS			(30)

#define AL_GET_ELEM(list, handle, elem) AL_GetElem(list, handle, (void**)(elem))

/* Handle to an array list element */
typedef XULONG ARRAY_LIST_HANDLE;
/* forward declaration of ARRAY_LIST */
typedef struct _ARRAY_LIST ARRAY_LIST;

/* A function that tells whether a list's element fulfills requirements
defined by the function and the payload */
typedef XBOOL (* AL_FILTER_FUNC)(
								 _in_		void		*elem , 
								 _in_		void		*payload
								 );

/* Prototype of a function that prints given element */
typedef void (*PRINT_ELEM)(_in_		void	*elem);

typedef enum _F_AL_ITERATORS_FLAGS{
	F_AL_ITERATORS_FLAGS_NONE = 0,
	/* Flag for marking the iterator was assigned */
	F_AL_ITERATORS_FLAGS_USED = 0x1
} F_AL_ITERATORS_FLAGS;
/* Bit mask of iterator flags */
typedef XUCHAR AL_ITERATOR_FLAGS;

/* Array List Iterator */
typedef struct _AL_ITERATOR{
	ARRAY_LIST				*p_al;
	ARRAY_LIST_HANDLE		elemHandle;
	AL_ITERATOR_FLAGS		flags;
} AL_ITERATOR;

/* Array list node header has the indices to the next and previous nodes
on its list, i.e. allocated and free */
typedef struct _ARRAY_LIST_NODE_HEADER{
	XUSHORT				next;
	XUSHORT				prev;
	XUCHAR				phase;
}ARRAY_LIST_NODE_HEADER;

/* Array list structure */
struct _ARRAY_LIST{
	ARRAY_LIST_NODE_HEADER		*headers_buffer;
	void						*objects_buffer;
	XUSHORT						elemSize;
	XSHORT						freeHead;
	XSHORT						allocHead;
	int							size;
	int							capacity;
	AL_ITERATOR					iterators[AL_MAX_ITERATORS];
	XUCHAR						id;
};

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void AL_Init(ARRAY_LIST	*p_list);
/*!<
\Description: Initializes the array list.
Initializations of elemSize, capacity and listStart are done by the caller.
\Parameters: 
\- list : Array list to initialize.
\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS AL_AddElem(
						   _in_	ARRAY_LIST			*p_list, 
						   _in_	void				*p_element,
	_out_	ARRAY_LIST_HANDLE	*p_handle);
/*!<
	\Description: Adds given element to given Array list or allocates new 
	place in the list.
\Parameters: 
\- p_list:		element added to given list.
		\- p_element:	element added to list or XNULL if only a free place is
		required.
\- p_handle:	handle of the new element in the list.
\Returns: X_OK on success, X_ERROR if element is null, or list is full.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS AL_IsYourHandle(
	_in_	ARRAY_LIST			*p_list, 
	_in_	ARRAY_LIST_HANDLE	handle,
	_out_	XBOOL				*p_result);
/*!<
	\Description: Tells whether the given handle was issued by the given AL.
	It tells nothing about the validity of the handle.
	\Parameters:
		\- p_list:
		\- handle:
		\- p_result:
	\Returns: X_OK on success or X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS AL_GetElem(
						   _in_		const ARRAY_LIST	*p_list, 
						   _in_		ARRAY_LIST_HANDLE	handle,
	_out_	void				**p_elem);
/*!<
\Description: This function returns a pointer to the element with the given
handle.
\Parameters: 
\- list :		pointer to the ARRAY_LIST object.
\- handle :	handle of the element.
\- p_elem :	pointer to the element, XNULL if handle is not valid.
\Returns: X_OK if element found, X_ERROR if handle invalid.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS AL_RemoveElem(
							  _in_	ARRAY_LIST			*p_list, 
	_in_	ARRAY_LIST_HANDLE	handle);
/*!<
\Description: Removes element at given handle from the Array list.
In case of error, fails quietly and returns.
\Parameters: 
\- p_list: list to remove element from.
\- handle: handle to element being removed.
\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS AL_GetHandleByElem(
								   _in_		ARRAY_LIST			*p_list,
								   _in_		AL_FILTER_FUNC		filter,
								   _in_		void				*data,
								   _out_		ARRAY_LIST_HANDLE	*p_handle);
/*!<
\Description:		Retrieves the handle of an element pointed by the filter 
function. The first pointed element is returned.
\Parameters: 
\- p_list :	The list to search in.
\- filter :	Filter function.
\- data :		Extra data needed by the filter function.
\- p_handle :	The element's handle, AL_ILLEGAL_HANDLE if not found.
\Returns: X_OK on success, X_ERROR if not found or error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS AL_IsFull(
						  _in_	ARRAY_LIST	*p_list,
	_out_	XBOOL		*p_full);
/*!<
	\Description: Tells whether the given list is full. This function is to be 
	used instead of reading the size and capacity fields of the AL structure.
\Parameters: 
\- p_list :	A list
\- p_full :	return value
\Returns: X_OK on success, X_ERROR on error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS AL_GetIterator(
							   _in_		ARRAY_LIST		*p_list,
	_out_	AL_ITERATOR		**p_itr);
/*!<
\Description:		Provides an iterator.
\Parameters: 
\- p_list   :	A list
\- p_handle :	pointer to the new iterator. XNULL if error.
Possible errors:
-	p_list is null
-	iterators number exceeds AL_MAX_ITERATORS
-	p_list is an empty list.
\Returns: X_OK on success, X_ERROR on error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS AL_CloseIterator(_in_ AL_ITERATOR *p_itr);
/*!<
\Description:		Closes already opened iterator.
\Parameters: 
\- p_itr :	pointer to iterator.
\Returns: X_OK on success, X_ERROR on error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS AL_Iterator_GetNext(
	_in_	AL_ITERATOR			*p_itr,
	_out_	ARRAY_LIST_HANDLE	*p_elemHandle);
/*!<
	\Description: Returns handle to the next item.
	\Parameters: 
		\- p_itr			: pointer to the iterator.
		\- p_elemHandle	: Handle of the next element. 
		AL_ILLEGAL_HANDLE if error.	Possible errors:
			- null parameters
			- iterator is invalid
			- iterator has no next element
	\Returns: X_OK on success, X_ERROR on error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS AL_Iterator_HasNext(
	_in_	AL_ITERATOR	*p_itr,
	_out_	XBOOL		*p_has_next);
/*!<
	\Description: Tells whether the iterator can be moved forward.
	\Parameters:
		\- p_itr		:
		\- p_has_next	:
	\Returns: X_OK on success, X_ERROR on error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS AL_Iterator_GetPrev(
	_in_	AL_ITERATOR			*p_itr,
	_out_	ARRAY_LIST_HANDLE	*p_elemHandle);
/*!<
	\Description:		Returns handle to the next item.
	\Parameters: 
		\- p_itr			: pointer to the iterator.
		\- p_elemHandle	: Handle of the next element. 
		AL_ILLEGAL_HANDLE if error.	Possible errors:
			- null parameters
			- iterator is invalid
			- iterator has no previous element
	\Returns: X_OK on success, X_ERROR on error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS AL_Iterator_HasPrev(
	_in_	AL_ITERATOR	*p_itr,
	_out_	XBOOL		*p_has_prev);
/*!<
	\Description: Tells whether the iterator can be moved backwards.
	\Parameters:
		\- p_itr		:
		\- p_has_prev	:
	\Returns: X_OK on success, X_ERROR on error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void AL_PrintList(_in_ ARRAY_LIST *p_list);
/*!<
\Description: Prints contents of given list, head to tail.
\Parameters: 
\- list : Given list to print.
\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS AL_Index2Handle(
						  _in_		ARRAY_LIST			*p_list,
						  _in_		int					arr_index,
	_out_	ARRAY_LIST_HANDLE	*p_handle);
/*!<
\Description: A function used in OBC. Translates the given index to a handle.
	\Parameters: 
		\- p_list : pointer to list.
		\- index  : index to translate.
		\- p_handle : the desired handle.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS AL_GetSize(
						   _in_		ARRAY_LIST			*p_list,
						   _out_	int					*p_size);
/*!<
  \Description: Returns the size of the array list, i.e. the number of elements 
  it contains.
  \Parameters: 
      \- p_list : List whose size is queried.
      \- p_size : List size.
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void AL_Term(void);
						   
/*!<
  \Description: Terminates all array lists. 
  it contains.
  \Parameters: 
      \- void
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
/* Macros for array-list initialization */
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
#define AL_PRE_INIT_NEW_MACRO(TYPE, CAPACITY, BUFFER) \
	static ARRAY_LIST_NODE_HEADER*	headers_##BUFFER=NULL;\
	static TYPE*						objects_##BUFFER =NULL;
#endif

/* pre-init macro, need to be called outside function, defines global buffer
for the array list of the given type. The buffer's name is BUFFER. */
#define AL_PRE_INIT_MACRO(TYPE, CAPACITY, BUFFER) \
	static ARRAY_LIST_NODE_HEADER	headers_##BUFFER[CAPACITY]; \
	static TYPE						objects_##BUFFER[CAPACITY];

/* init macro needs to be called at init time.
AL is an ARRAY_LIST struct.
the other parameteres must be the same as the pre-init stage. */
#define AL_INIT_MACRO(AL, TYPE, CAPACITY, BUFFER) \
	(AL).headers_buffer = headers_##BUFFER; \
	(AL).objects_buffer = objects_##BUFFER; \
	(AL).elemSize = sizeof (TYPE); \
	(AL).capacity = CAPACITY; \
	AL_Init(&(AL)); \

/*===========================================================================*/

#endif /* _ARRAY_LIST_H_ */

	
