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
*  Project Name			:  MS
*  Task/Module Name		:
*  File Name			:  ms_staticlist.c
*  Author				:  Yigal Reiss
*  Originated			:
*
*  implementation		:
*		  details		: The first element in the buffer is the head of the list (dummy).
*						: The list keeps a free list. The free list begins in the head
*						: element (in the prevElementOrNextFree).
*						: When head->prevElementOrNextFree points to ILLEGAL_ELEMENT_IDX,
*						: the list is full.
*						: When head->nextElement points to ILLEGAL_ELEMENT_IDX, the list is empty.
******************************************************************************/


/******************       INCLUDES       ***********************************/
#include "ms_staticlist.h"
#include "string.h"
#include "ms_utils.hpp"

/******************       DEFINITIONS       ***********************************/

#define ILLEGAL_ELEMENT_IDX (unsigned short)(-1)
#define MAX_ELEMENTS ((unsigned short)(-1) - 2) /* 1 for the head and one for illegal */
#define HEAD_ELEMENT(list) ((ms_staticlist_header*)(list)->bufBegin)

#ifdef STATICLIST_DEBUG
#define MAGIC_INIT 0x77 /* lucky number used to show list is initialized when accessing it */
#endif

/******************     TYPE DEFINITIONS    ***********************************/


/******************     STATIC DECLARATIONS    ***********************************/
static ms_staticlist_header *getFirstUnused(ms_staticlist * const list);
static void setFree(ms_staticlist * const list, ms_staticlist_header * const hdr);
static unsigned short hdr2idx(ms_staticlist * const list, ms_staticlist_header * const hdr);
static ms_staticlist_header *idx2hdr(ms_staticlist * const list, unsigned short idx);
static ms_staticlist_header *getLastElement(ms_staticlist * const list);

#ifdef STATICLIST_DEBUG
static XBOOL elementIsValid(ms_staticlist * const list, void *  const element);
static XBOOL isInitialized(ms_staticlist * const list);
#endif

/******************     API FUNCTIONS    ***********************************/

#ifndef STATICLIST_DEBUG
/*
* initializes the list.
* set the headers of the elements
*/
void ms_staticlist_init_rel(ms_staticlist * const list)
{
	unsigned short elementIdx;  /* used to iterate the elements of the list */
	ms_staticlist_header *header = XNULL;	/* used to iterate the headers of the list */
	char *bufBegin = (char*)list->bufBegin; /* beginning of the buffer */
	uint32_t elementSize = list->elementSize; /* size of element including the header */

	TMPASSERT((list->numElements <= MAX_ELEMENTS));

	for (elementIdx = 0; elementIdx <= list->numElements; ++elementIdx)
	{
		header = (ms_staticlist_header*)(bufBegin + (elementIdx*elementSize));
		header->nextElement = ILLEGAL_ELEMENT_IDX;
		header->prevElementOrNextFree = elementIdx + 1;
	}	
        header->prevElementOrNextFree = ILLEGAL_ELEMENT_IDX; /* overide last setting */
}

#else /* staticlist_debug */
/* same thing, but for staticlist_debug
* asserts that enough space was allocated and that there are not too many elements.
*/
void ms_staticlist_init_dbg(ms_staticlist * const list, unsigned long bufSize)
{
	unsigned short elementIdx;  /* used to iterate the elements of the list */
	ms_staticlist_header *header;	/* used to iterate the headers of the list */
	char *bufBegin = (char*)list->bufBegin; /* beginning of the buffer */
	uint32_t elementSize = list->elementSize; /* size of element including the header */

	TMPASSERT((list->numElements <= MAX_ELEMENTS));
    TMPASSERT(bufSize == ((unsigned long)list->elementSize)*((unsigned long)list->numElements+1));

	for (elementIdx = 0; elementIdx <= list->numElements; ++elementIdx)
	{
		header = (ms_staticlist_header*)(bufBegin + elementIdx*elementSize);
		header->nextElement = ILLEGAL_ELEMENT_IDX;
		header->prevElementOrNextFree = elementIdx + 1;
	}
	header->prevElementOrNextFree = ILLEGAL_ELEMENT_IDX; /* overide last setting */
	*((char*)(list->bufBegin) + sizeof(ms_staticlist_header)) = MAGIC_INIT;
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
void *ms_staticlist_addFirst(ms_staticlist * const list, void * const element)
{
	ms_staticlist_header *header; /* header of new allocated element. now removed from free list */
	unsigned short hdrIdx;  /* index of new allocated element */
	ms_staticlist_header *firstHdr; /* header of first element (before adding) */
	unsigned short firstIdx;

	TMPASSERT(isInitialized(list));

	header = getFirstUnused(list);
	hdrIdx = hdr2idx(list, header);

	firstIdx = HEAD_ELEMENT(list)->nextElement; /* index of first element (before adding) */

	if (header == 0) /* list is full */
	{
	    return 0;
	}

	/* first, if element is not null, we copy the element.
	* we don't care about the current values of the header,
	* so we step them over
	*/
	if (element)
	{
	    memcpy((void*)header, element, list->elementSize);
	}

	/* now, we set the values of the header */
	header->nextElement = firstIdx; /* may also be ILLEGAL_ELEMENT_IDX - OK. signals end of list */
	header->prevElementOrNextFree = 0;
	HEAD_ELEMENT(list)->nextElement = hdrIdx;

	if(firstIdx != ILLEGAL_ELEMENT_IDX) { /* not last */
		firstHdr = idx2hdr(list, firstIdx);
		firstHdr->prevElementOrNextFree = hdrIdx;
	}
	return (void*)header;
}

/*
* Add the element to the end of the list
* Return a pointer to the newly entered element or 0 if add failed
* if element is null, just allocate place and return pointer.
*/ 
void *ms_staticlist_addLast(ms_staticlist * const list, void * const element)
{
	ms_staticlist_header *header;
	unsigned short hdrIdx;  /* index of new allocated element */
	ms_staticlist_header *lastHdr; /* header of last element (before adding) */
	unsigned short lastIdx;	  /* index of last element (before adding) */

	TMPASSERT(isInitialized(list));

	if(ms_staticlist_isEmpty(list))
	{
	    return ms_staticlist_addFirst(list, element);
	}
	else 
	{
	    if(ms_staticlist_isFull(list))
	    {
		return 0;
	    }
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
	{
	    memcpy((void*)header, element, list->elementSize);
	}

	/* now, we set the values of the header */
	header->nextElement = ILLEGAL_ELEMENT_IDX; /* signals end of list */
	header->prevElementOrNextFree = lastIdx;
	lastHdr->nextElement = hdrIdx;

	return (void*)header;

}

/*
* return a pointer to the first element in the list
* null if the list is empty
*/
void *ms_staticlist_getFirst(ms_staticlist * const list)
{

	TMPASSERT(isInitialized(list));

	if(ms_staticlist_isEmpty(list))
	{
	    return 0;
	}
	return idx2hdr(list, HEAD_ELEMENT(list)->nextElement);
}

/*
* return a pointer to the element matching the keyval.
* The function cmp must return 1 if the arguments are equal and 0 if not
* the datum will be a pointer to an element of the type stored in the list
*/
void *ms_staticlist_find(ms_staticlist * const list,
					const void * const keyval,
					unsigned char (*cmp)(const void * const keyval, const void * const datum))
{
	ms_staticlist_header *header;

	TMPASSERT(isInitialized(list));

	header = (ms_staticlist_header*)(ms_staticlist_getFirst(list));

	while(header)
	{
		if(cmp(keyval, (void*)header))
		{
		    return (void*)header;
		}
		header = (ms_staticlist_header*)(ms_staticlist_getNext(list, header));
	}
	return 0;
}

/*
* remove all the elemets in a list
*/
void ms_staticlist_clear(ms_staticlist * const list)
{

	TMPASSERT(isInitialized(list));

    ms_staticlist_init(list, ((unsigned long)list->elementSize)*((unsigned long)list->numElements + 1));
}

/*
* Remove an element from a list. Add element to the free list
* Assumes that element is valid
*/
void ms_staticlist_remove(ms_staticlist * const list, void * const element)
{
	ms_staticlist_header *hdr;
	unsigned short prev;
	unsigned short next;

	TMPASSERT(isInitialized(list));
	TMPASSERT((elementIsValid(list, element)));

	hdr = (ms_staticlist_header*)element;
	prev = hdr->prevElementOrNextFree;
	next = hdr->nextElement;

	idx2hdr(list, prev)->nextElement = next;
	if (next != ILLEGAL_ELEMENT_IDX) {
		idx2hdr(list, next)->prevElementOrNextFree = prev;
	}

	setFree(list, hdr); /* add element to free list */
}

/*
* receive an element and returns the next element.
* If element is last, return 0.
*/
void *ms_staticlist_getNext(ms_staticlist * const list, void * const element)
{
	unsigned short nextIdx;

	TMPASSERT(isInitialized(list));

	nextIdx = ((ms_staticlist_header*)element)->nextElement;
	if (nextIdx == ILLEGAL_ELEMENT_IDX)
	{
	    return 0;
	}
	return (idx2hdr(list, nextIdx));
}

/*
* is list empty
*/
XBOOL ms_staticlist_isEmpty(ms_staticlist * const list)
{
	TMPASSERT(isInitialized(list));
	return XBOOLIFY(HEAD_ELEMENT(list)->nextElement == ILLEGAL_ELEMENT_IDX);
}

/*
* is list full
*/
XBOOL ms_staticlist_isFull(ms_staticlist * const list)
{
	TMPASSERT(isInitialized(list));
	return XBOOLIFY(HEAD_ELEMENT(list)->prevElementOrNextFree == ILLEGAL_ELEMENT_IDX);
}


/*
* get number of elements in the list
*/
unsigned short ms_staticlist_getSize(ms_staticlist * const list)
{
	unsigned short size = 0;
	void *element = ms_staticlist_getFirst(list);
	while (element)
	{
		size++;
		element = ms_staticlist_getNext(list, element);
	}
	return size;
}

/******************       STATIC FUNCTIONS IMPLEMENTATIONS      *************************/


/*
* returns the first element in the free list.
* removes it from the free list.
* returns 0 if there is no free element
*/
static ms_staticlist_header *getFirstUnused(ms_staticlist * const list)
{
	ms_staticlist_header *hdr;
	if(ms_staticlist_isFull(list))
	{
	    return 0;
	}

	hdr = idx2hdr(list, HEAD_ELEMENT(list)->prevElementOrNextFree);
	HEAD_ELEMENT(list)->prevElementOrNextFree = hdr->prevElementOrNextFree;
	return hdr;
}

/*
* return a freed element to free list.
*/
static void setFree(ms_staticlist * const list, ms_staticlist_header * const hdr)
{
	hdr->nextElement = ILLEGAL_ELEMENT_IDX; /* just for safety */
	hdr->prevElementOrNextFree = HEAD_ELEMENT(list)->prevElementOrNextFree;
	HEAD_ELEMENT(list)->prevElementOrNextFree = hdr2idx(list, hdr);
}

/*
* takes a pointer to the header and return the index this element is in
*/
static unsigned short hdr2idx(ms_staticlist * const list, ms_staticlist_header * const hdr)
{
	return (((char*)hdr - (char*)HEAD_ELEMENT(list))/list->elementSize);
}

/*
* takes an index and return a matching header
* assumes index is valid
*/
static ms_staticlist_header *idx2hdr(ms_staticlist * const list, unsigned short idx)
{
	TMPASSERT((idx >= 0 && idx <= list->numElements));
	return (ms_staticlist_header*)((char*)list->bufBegin + (idx*list->elementSize));
}

static ms_staticlist_header *getLastElement(ms_staticlist * const list)
{
	void *element = ms_staticlist_getFirst(list);
	void *retElement = XNULL;
	while (element)
	{
		retElement = element;
		element = ms_staticlist_getNext(list, element);
	}
	return retElement;
}



/**************************** ONLY IN STATICLIST_DEBUG ***************************/
#ifdef STATICLIST_DEBUG
/*
* checks that the element is probably a valid element in the list,
* by checking that the prev element points to this element
* to be used only in staticlist_debug mode
*/
static XBOOL elementIsValid(ms_staticlist * const list, void * const element)
{
	unsigned short thisIdx = hdr2idx(list, element);
	unsigned short prevIdx = ((ms_staticlist_header*)element)->prevElementOrNextFree;
	ms_staticlist_header *prevHdr = idx2hdr(list, prevIdx);
	return (prevHdr->nextElement == thisIdx);
}

static XBOOL isInitialized(ms_staticlist * const list)
{
	return (*((char*)list->bufBegin + sizeof(ms_staticlist_header)) == MAGIC_INIT);
}

void ms_staticlist_printList(ms_staticlist * const list, void (*printer)(void *element))
{

}

#endif /* STATICLIST_DEBUG */
