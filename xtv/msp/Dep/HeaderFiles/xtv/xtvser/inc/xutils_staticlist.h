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
*  File Name			:  xutils_STATICLIST.h
*  Author				:  Yigal Reiss
*  Originated			:
*
*  PURPOSE				: A list containing a predefined number of same size elements.
*						: An element used by this list must be a structure whose
*						: first member is STATICLIST_HEADER defined bellow.
*						: Supports only elements with size up to 64K.
*						: Supports only up to 64K elements.
******************************************************************************/

#ifndef XUTILS_STATICLIST_H
#define XUTILS_STATICLIST_H

/******************       INCLUDES       ***********************************/
#include "xtvtypes.h"


/******************       DEFINITIONS       ***********************************/



/******************       TYPE DEFINITIONS       ******************************/
/*
* an element using this list must include the following structure at the beginning.
*/
typedef struct {
	unsigned short next_element;
	unsigned short prev_element_or_next_free;
} STATICLIST_HEADER;

/*
* The following structure should be defined by the user of list,
* and passed to the functions.
*/
typedef struct {
	void *buf_begin;
    unsigned short element_size; /* including header */
	unsigned short num_elements; /* not including the head element */
} STATICLIST;


/******************     API FUNCTIONS    ***********************************/
/*
* must be called before any operation on the list is done.
* May also be used to clear the list.
*/
/*
#ifdef DEBUG
#define STATICLIST_Init(list,bufSize) STATICLIST_Init_dbg(list, bufSize)
#else
#define STATICLIST_Init(list,bufSize) STATICLIST_Init_rel(list)
#endif

#ifdef DEBUG
void STATICLIST_Init_dbg(STATICLIST * const list, unsigned long bufSize);
#else
void STATICLIST_Init_rel(STATICLIST * const list);
#endif*/
void STATICLIST_Init(STATICLIST * const list, unsigned long bufSize);

/*
* Add the element to the beginning of the list
* Return a pointer to the newly entered element or 0 if add failed
* if element is non-null, copies element's content to the new allocated element
* if element is null, just allocate place and return pointer.
*/
void *STATICLIST_AddFirst(STATICLIST * const list, void * const element);

/*
* Add the element to the end of the list
* Return a pointer to the newly entered element or 0 if add failed
*/
void *STATICLIST_AddLast(STATICLIST * const list, void * const element);


/*
* Return the first element in the list. 0 if empty.
*/
void *STATICLIST_GetFirst(STATICLIST * const list);

/*
* return a pointer to the first element matching keyval.
* The function cmp must return 1 if the arguments match, and 0 if not
* the datum will be a pointer to an element of the type stored in the list
*/
void *STATICLIST_Find(STATICLIST * const list, const void * const keyval, unsigned char (*cmp)(const void * const keyval , const void * const datum));

/*
* remove an element from a list.
*/
void STATICLIST_Remove(STATICLIST * const list, void * const element);


/*
* remove all the elemets in a list
*/
void STATICLIST_Clear(STATICLIST * const list);

/*
* receive an element and returns the next element.
* If element is last, return 0.
*/
void *STATICLIST_GetNext(STATICLIST * const list, void * const element);

/*
* is list empty
*/
XBOOL STATICLIST_IsEmpty(STATICLIST * const list);

/*
* is list full
*/
XBOOL STATICLIST_IsFull(STATICLIST * const list);

/*
* get number of elements in the list
*/
unsigned short STATICLIST_GetSize(STATICLIST * const list);

/*#ifdef DEBUG*/
/*
* print the list metadata and items, useing the provided printer function
* DON'T USE DIRECTLY - USE MACRO PRINT_LIST
*/
void STATICLIST_PrintList(STATICLIST * const list, void (*printer)(void *element));
/*#else
#define STATICLIST_PrintList(x, y)
#endif*/ /* DEBUG */

#endif /* xutils_STATICLIST_H */
