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
*  File Name			:  ms_staticList.h
*  Author				:  Yigal Reiss
*  Originated			:  
*
*  PURPOSE				: A list containing a predefined number of same size elements.
*						: An element used by this list must be a structure whose
*						: first member is staticlist_header defined bellow.
*						: Supports only elements with size up to 64K.
*						: Supports only up to 64K elements.
******************************************************************************/

#ifndef MS_STATICLIST_H
#define MS_STATICLIST_H

/******************       INCLUDES       ***********************************/
#include "xtvtypes.h"
#include <stdint.h> /* for uint32_t*/

#ifndef STATICLIST_HEADER
#define TMPASSERT(arg) 
#endif

/******************       DEFINITIONS       ***********************************/



/******************       TYPE DEFINITIONS       ******************************/
/*
* an element using this list must include the following structure at the beginning.
*/
typedef struct {
	unsigned short nextElement;
	unsigned short prevElementOrNextFree;
} ms_staticlist_header;

/*
* The following structure should be defined by the user of list,
* and passed to the functions.
*/
typedef struct {
    void *bufBegin;
    uint32_t elementSize; /* including header */
    unsigned short numElements; /* not including the head element */
} ms_staticlist;


/******************     API FUNCTIONS    ***********************************/
/*
* must be called before any operation on the list is done.
* May also be used to clear the list.
*/

#ifdef STATICLIST_DEBUG
#define ms_staticlist_init(list,bufSize) ms_staticlist_init_dbg(list, bufSize)
#else
#define ms_staticlist_init(list,bufSize) ms_staticlist_init_rel(list)
#endif

#ifdef STATICLIST_DEBUG
void ms_staticlist_init_dbg(ms_staticlist * const list, unsigned long bufSize);
#else
void ms_staticlist_init_rel(ms_staticlist * const list);
#endif

/*
* Add the element to the beginning of the list
* Return a pointer to the newly entered element or 0 if add failed
* if element is non-null, copies element's content to the new allocated element
* if element is null, just allocate place and return pointer.
*/
void *ms_staticlist_addFirst(ms_staticlist * const list, void * const element);

/*
* Add the element to the end of the list
* Return a pointer to the newly entered element or 0 if add failed
*/
void *ms_staticlist_addLast(ms_staticlist * const list, void * const element);


/*
* Return the first element in the list. 0 if empty.
*/
void *ms_staticlist_getFirst(ms_staticlist * const list);

/*
* return a pointer to the first element matching keyval.
* The function cmp must return 1 if the arguments match, and 0 if not
* the datum will be a pointer to an element of the type stored in the list
*/
void *ms_staticlist_find(ms_staticlist * const list, const void * const keyval, unsigned char (*cmp)(const void * const keyval , const void * const datum));

/*
* remove an element from a list.
*/
void ms_staticlist_remove(ms_staticlist * const list, void * const element);


/*
* remove all the elemets in a list
*/
void ms_staticlist_clear(ms_staticlist * const list);

/*
* receive an element and returns the next element.
* If element is last, return 0.
*/
void *ms_staticlist_getNext(ms_staticlist * const list, void * const element);

/*
* is list empty
*/
XBOOL ms_staticlist_isEmpty(ms_staticlist * const list);

/*
* is list full
*/
XBOOL ms_staticlist_isFull(ms_staticlist * const list);

/*
* get number of elements in the list
*/
unsigned short ms_staticlist_getSize(ms_staticlist * const list);

#ifdef STATICLIST_DEBUG
/*
* print the list metadata and items, useing the provided printer function
* DON'T USE DIRECTLY - USE MACRO PRINT_LIST
*/
void ms_staticlist_printList(ms_staticlist * const list, void (*printer)(void *element));
#else
#define ms_staticlist_printList(x, y)
#endif /* STATICLIST_DEBUG */

#endif /* ms_staticlist_H */
