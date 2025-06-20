/*****************************************************************************
*  Copyright (c) 2003  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:  XUTILS
*  Task/Module Name		:
*  File Name			:  xutils_STATICLIST.c
*  Author				:  Yigal Reiss
*  Originated			:
*
*  implementation		:
*		  details		: The first element in the buffer is the head of the list (dummy).
*						: The list keeps a free list. The free list begins in the head
*						: element (in the prev_element_or_next_free).
*						: When head->prev_element_or_next_free points to ILLEGAL_ELEMENT_IDX,
*						: the list is full.
*						: When head->next_element points to ILLEGAL_ELEMENT_IDX, the list is empty.
******************************************************************************/


/******************       INCLUDES       ***********************************/
#include "xutils_staticlist.h"
#include "string.h"


/******************       DEFINITIONS       ***********************************/




#define ILLEGAL_ELEMENT_IDX (unsigned short)(-1)
#define MAX_ELEMENTS ((unsigned short)(-1) - 2) /* 1 for the head and one for illegal */
#define HEAD_ELEMENT(list) ((STATICLIST_HEADER*)list->buf_begin)

#ifdef STLIST_DEBUG
#define MAGIC_INIT 0x77 /* lucky number used to show list is initialized when accessing it */
#endif
/******************     TYPE DEFINITIONS    ***********************************/



/******************     STATIC DECLARATIONS    ***********************************/
#if (defined(BCM_MIPS32) && defined(__cplusplus)) ||((defined(ST20ICC) && defined(__cplusplus)) || (!defined(ST20ICC) && !defined(BCM_MIPS32) )) 
extern "C"
{
PRVFUNC STATICLIST_HEADER *getFirstUnused(STATICLIST * const list);
PRVFUNC void setFree(STATICLIST * const list, STATICLIST_HEADER * const hdr);
PRVFUNC unsigned short hdr2idx(STATICLIST * const list, STATICLIST_HEADER * const hdr);
PRVFUNC STATICLIST_HEADER *idx2hdr(STATICLIST * const list, unsigned short idx);
PRVFUNC STATICLIST_HEADER *getLastElement(STATICLIST * const list);

#ifdef STLIST_DEBUG
/*PRVFUNC XBOOL elementIsValid(STATICLIST * const list, void *  const element);
PRVFUNC XBOOL isInitialized(STATICLIST * const list);									Arv****************/
#endif

/******************     API FUNCTIONS    ***********************************/

#ifndef STLIST_DEBUG
/*
* initializes the list.
* set the headers of the elements
*/
PUBFUNC void STATICLIST_Init_rel(STATICLIST * const list)
{
	unsigned short element_idx;  /* used to iterate the elements of the list */
	STATICLIST_HEADER *header;	/* used to iterate the headers of the list */
	char *buf_begin = (char*)list->buf_begin; /* beginning of the buffer */
	unsigned short element_size = list->element_size; /* size of element including the header */



	for (element_idx = 0; element_idx <= list->num_elements; ++element_idx)
	{
		header = (STATICLIST_HEADER*)(buf_begin + element_idx*element_size);
		header->next_element = ILLEGAL_ELEMENT_IDX;
		header->prev_element_or_next_free = element_idx + 1;
	}
	header->prev_element_or_next_free = ILLEGAL_ELEMENT_IDX; /* overide last setting */
}

#else /* STLIST_DEBUG */
/* same thing, but for debug
* asserts that enough space was allocated and that there are not too many elements.
*/

PUBFUNC void STATICLIST_Init_dbg(STATICLIST * const list, unsigned long bufSize)
{

	unsigned short element_idx;  /* used to iterate the elements of the list */
	STATICLIST_HEADER *header;	/* used to iterate the headers of the list */
	char *buf_begin = (char*)list->buf_begin; /* beginning of the buffer */
	unsigned short element_size = list->element_size; /* size of element including the header */




	for (element_idx = 0; element_idx <= list->num_elements; ++element_idx)
	{
		header = (STATICLIST_HEADER*)(buf_begin + element_idx*element_size);
		header->next_element = ILLEGAL_ELEMENT_IDX;
		header->prev_element_or_next_free = element_idx + 1;
	}
	header->prev_element_or_next_free = ILLEGAL_ELEMENT_IDX; /* overide last setting */
	*((char*)(list->buf_begin) + sizeof(STATICLIST_HEADER)) = MAGIC_INIT;
}

#endif


/*
* Copy an element to and add it to the beginning of the list.
* Return a pointer to the new allocated element, or NULL if list is full.
* NOTE: if this code is ever changed in a way that the insertion might fail after the check
* (header==0), the element should be put back to the free list.
* if element is non-null, copies element's content to the new allocated element
* if element is null, just allocate place and return pointer.
*/
PUBFUNC void *STATICLIST_AddFirst(STATICLIST * const list, void * const element)
{

	STATICLIST_HEADER *header; /* header of new allocated element. now removed from free list */
	unsigned short hdrIdx;  /* index of new allocated element */
	STATICLIST_HEADER *firstHdr; /* header of first element (before adding) */
	unsigned short firstIdx;



	header = getFirstUnused(list);
	hdrIdx = hdr2idx(list, header);

	firstIdx = HEAD_ELEMENT(list)->next_element; /* index of first element (before adding) */

	if (header == 0) /* list is full */
		return 0;

	/* first, if element is not null, we copy the element.
	* we don't care about the current values of the header,
	* so we step them over
	*/
	if (element)
		memcpy((void*)header, element, list->element_size);

	/* now, we set the values of the header */
	header->next_element = firstIdx; /* may also be ILLEGAL_ELEMENT_IDX - OK. signals end of list */
	header->prev_element_or_next_free = 0;
	HEAD_ELEMENT(list)->next_element = hdrIdx;

	if(firstIdx != ILLEGAL_ELEMENT_IDX) { /* not last */
		firstHdr = idx2hdr(list, firstIdx);
		firstHdr->prev_element_or_next_free = hdrIdx;
	}
	return (void*)header;
}

/*
* Add the element to the end of the list
* Return a pointer to the newly entered element or 0 if add failed
* if element is null, just allocate place and return pointer.
*/
PUBFUNC void *STATICLIST_AddLast(STATICLIST * const list, void * const element)
{

	STATICLIST_HEADER *header;
	unsigned short hdrIdx;  /* index of new allocated element */
	STATICLIST_HEADER *lastHdr; /* header of last element (before adding) */
	unsigned short lastIdx;	  /* index of last element (before adding) */


	if(STATICLIST_IsEmpty(list))
	{
		return STATICLIST_AddFirst(list, element);
	}
	else if(STATICLIST_IsFull(list))
	{
		return 0;
	}

	header = getFirstUnused(list); /* header of new allocated element. now removed from free list */
	hdrIdx = hdr2idx(list, header);

	lastHdr = getLastElement(list);
	lastIdx = hdr2idx(list, lastHdr);

	/* first, if element is not null, we copy the element.
	* we don't care about the current values of the header,
	* so we step them over
	*/
	if (element)
		memcpy((void*)header, element, list->element_size);

	/* now, we set the values of the header */
	header->next_element = ILLEGAL_ELEMENT_IDX; /* signals end of list */
	header->prev_element_or_next_free = lastIdx;
	lastHdr->next_element = hdrIdx;

	return (void*)header;

}

/*
* return a pointer to the first element in the list
* null if the list is empty
*/
PUBFUNC void *STATICLIST_GetFirst(STATICLIST * const list)
{




	if(STATICLIST_IsEmpty(list))
		return 0;

	return idx2hdr(list, HEAD_ELEMENT(list)->next_element);
}

/*
* return a pointer to the element matching the keyval.
* The function cmp must return 1 if the arguments are equal and 0 if not
* the datum will be a pointer to an element of the type stored in the list
*/
PUBFUNC void *STATICLIST_Find(STATICLIST * const list,
					const void * const keyval,
					unsigned char (*cmp)(const void * const keyval, const void * const datum))
{

	STATICLIST_HEADER *header;



	header = (STATICLIST_HEADER*)(STATICLIST_GetFirst(list));

	while(header)
	{
		if(cmp(keyval, (void*)header))
			return (void*)header;
		header = (STATICLIST_HEADER*)(STATICLIST_GetNext(list, header));
	}
	return 0;
}

/*
* remove all the elemets in a list
*/
PUBFUNC void STATICLIST_Clear(STATICLIST * const list)
{




    STATICLIST_Init(list, ((unsigned long)list->element_size)*((unsigned long)list->num_elements + 1));
}

/*
* Remove an element from a list. Add element to the free list
* Assumes that element is valid
*/
PUBFUNC void STATICLIST_Remove(STATICLIST * const list, void * const element)
{

	STATICLIST_HEADER *hdr;
	unsigned short prev;
	unsigned short next;




	hdr = (STATICLIST_HEADER*)element;
	prev = hdr->prev_element_or_next_free;
	next = hdr->next_element;

	idx2hdr(list, prev)->next_element = next;
	if (next != ILLEGAL_ELEMENT_IDX) {
		idx2hdr(list, next)->prev_element_or_next_free = prev;
	}

	setFree(list, hdr); /* add element to free list */
}

/*
* receive an element and returns the next element.
* If element is last, return 0.
*/
PUBFUNC void *STATICLIST_GetNext(STATICLIST * const list, void * const element)
{

	unsigned short nextIdx;



	nextIdx = ((STATICLIST_HEADER*)element)->next_element;
	if (nextIdx == ILLEGAL_ELEMENT_IDX)
		return 0;

	return (idx2hdr(list, nextIdx));
}

/*
* is list empty
*/
PUBFUNC XBOOL STATICLIST_IsEmpty(STATICLIST * const list)
{


	return (XBOOL) (HEAD_ELEMENT(list)->next_element == ILLEGAL_ELEMENT_IDX);
}

/*
* is list full
*/
PUBFUNC XBOOL STATICLIST_IsFull(STATICLIST * const list)
{


	return (XBOOL) (HEAD_ELEMENT(list)->prev_element_or_next_free == ILLEGAL_ELEMENT_IDX);
}


/*
* get number of elements in the list
*/
PUBFUNC unsigned short STATICLIST_GetSize(STATICLIST * const list)
{

	unsigned short size = 0;
	void *element = STATICLIST_GetFirst(list);
	while (element)
	{
		size++;
		element = STATICLIST_GetNext(list, element);
	}
	return size;
}

/******************       STATIC FUNCTIONS IMPLEMENTATIONS      *************************/


/*
* returns the first element in the free list.
* removes it from the free list.
* returns 0 if there is no free element
*/
PRVFUNC STATICLIST_HEADER *getFirstUnused(STATICLIST * const list)
{

	STATICLIST_HEADER *hdr;
	if(STATICLIST_IsFull(list))
		return 0;

	hdr = idx2hdr(list, HEAD_ELEMENT(list)->prev_element_or_next_free);
	HEAD_ELEMENT(list)->prev_element_or_next_free = hdr->prev_element_or_next_free;
	return hdr;
}

/*
* return a freed element to free list.
*/
PRVFUNC void setFree(STATICLIST * const list, STATICLIST_HEADER * const hdr)
{

	hdr->next_element = ILLEGAL_ELEMENT_IDX; /* just for safety */
	hdr->prev_element_or_next_free = HEAD_ELEMENT(list)->prev_element_or_next_free;
	HEAD_ELEMENT(list)->prev_element_or_next_free = hdr2idx(list, hdr);
}

/*
* takes a pointer to the header and return the index this element is in
*/
PRVFUNC unsigned short hdr2idx(STATICLIST * const list, STATICLIST_HEADER * const hdr)
{

	return (((char*)hdr - (char*)HEAD_ELEMENT(list))/list->element_size);
}

/*
* takes an index and return a matching header
* assumes index is valid
*/
PRVFUNC STATICLIST_HEADER *idx2hdr(STATICLIST * const list, unsigned short idx)
{


	return (STATICLIST_HEADER*)((char*)list->buf_begin + idx*list->element_size);
}

PRVFUNC STATICLIST_HEADER *getLastElement(STATICLIST * const list)
{

	void *element = STATICLIST_GetFirst(list);
	void *retElement;
	while (element)
	{
		retElement = element;
		element = STATICLIST_GetNext(list, element);
	}
	return (STATICLIST_HEADER*) retElement;
}

}
#endif


/**************************** ONLY IN DEBUG ***************************/
#ifdef STLIST_DEBUG
/*
* checks that the element is probably a valid element in the list,
* by checking that the prev element points to this element
* to be used only in debug mode
*/
/*PRVFUNC XBOOL elementIsValid(STATICLIST * const list, void * const element)
{

	unsigned short thisIdx = hdr2idx(list, element);
	unsigned short prevIdx = ((STATICLIST_HEADER*)element)->prev_element_or_next_free;
	STATICLIST_HEADER *prevHdr = idx2hdr(list, prevIdx);
	return (prevHdr->next_element == thisIdx);
}


PRVFUNC XBOOL isInitialized(STATICLIST * const list)
{
	return (*((char*)list->buf_begin + sizeof(STATICLIST_HEADER)) == MAGIC_INIT);
}
																							Arv*************/

PUBFUNC void STATICLIST_PrintList(STATICLIST * const list, void (*printer)(void *element))
{
	

}

#endif /* STLIST_DEBUG */
