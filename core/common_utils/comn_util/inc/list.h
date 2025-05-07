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
*  File Name			:	list.h
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Linked List I/F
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

#ifndef LIST_H
#define LIST_H

#ifdef __cplusplus
extern "C" {
#endif

#include "basictypes.h"

#define INVALID_INDEX	(-1)

typedef void* List;

/*===========================================================================*/

List List_New (void);

/*!<
  \Description Creates a new linked list capable of storing void pointers 
			   and returns handle to the same.
  \Parameters
	  None
  \Returns
	  - Handle to the list on successful completion.
	  - Returns NULL on error.
*/
/*===========================================================================*/
/*===========================================================================*/

void List_Delete (List list);

/*!<
  \Description Clears all elements in the list & deletes the linked list
  \Parameters
	  \in	list		Handle to the list
  \Returns
	  - None
*/
/*===========================================================================*/
/*===========================================================================*/

ULONG List_GetNumberOfItems (List list);

/*!<
  \Description Gets number of items stored in the list
  \Parameters
	  \in	list		Handle to the list
  \Returns
	  - Number of items present in the list
*/
/*===========================================================================*/
/*===========================================================================*/

BOOLEAN List_IsMember (List list, const void *data);

/*!<
  \Description Checks whether a particular item is an member of the list
  \Parameters
	  \in	list		Handle to the list
	  \in	data		Item/Element to be searched for
  \Returns
	  - TRUE if present.
	  - FALSE if not present.
*/
/*===========================================================================*/
/*===========================================================================*/

LONG List_Find (List list, const void *data);

/*!<
  \Description Find out the position of an element in the list.
  \Parameters
	  \in	list		Handle to the list
	  \in	data		Item/Element to be searched for
  \Returns
	  - The index of the first occurence of an element in list if it is present.
	  - INVALID_INDEX if it is not present.
*/
/*===========================================================================*/
/*===========================================================================*/

LONG List_FindNext (List list, const void *data);

/*!<
  \Description Find out subsequent occurences of an element in the list.
  \Parameters
	  \in	list		Handle to the list
	  \in	data		Item/Element to be searched for
  \Returns
	  - The index of the next occurence of an element in list if it is present.
	  - INVALID_INDEX if it is not present.
*/
/*===========================================================================*/
/*===========================================================================*/

LONG List_FindPrevious (List list, const void *data);

/*!<
  \Description Find out previous occurences of an element in the list
  \Parameters
	  \in	list		Handle to the list
	  \in	data		Item/Element to be searched for
  \Returns
	  - The index of the previous occurence of an element in list if it is present.
	  - INVALID_INDEX if it is not present.
*/
/*===========================================================================*/
/*===========================================================================*/

void* List_Get (List list);

/*!<
  \Description Returns the item pointed to by the current internal pointer of the list.
			   In most cases, this returns the last retrieved item of the list.
  \Parameters
	  \in	list		Handle to the list
  \Returns
	  - The item pointed to by the current internal pointer.
	  - NULL if the current pointer was reset or if there are no elements in the list.
*/
/*===========================================================================*/
/*===========================================================================*/

void* List_GetNext (List list);

/*!<
  \Description Returns the next item in the linked list
  \Parameters
	  \in	list		Handle to the list
  \Returns
	  - The next item in the list
	  - NULL, if there are no more items in the list.
*/
/*===========================================================================*/
/*===========================================================================*/

void* List_GetPrevious (List list);

/*!<
  \Description Returns the previous item in the linked list
  \Parameters
	  \in	list		Handle to the list
  \Returns
	  - Previous item in the list
	  - NULL if the the current pointer is positioned on the head node (first element)
*/
/*===========================================================================*/
/*===========================================================================*/

void* List_GetFirst (List list);

/*!<
  \Description Returns the first item in the linked list
  \Parameters
	  \in	list		Handle to the list
  \Returns
	  - First item in the list
	  - NULL if there are no items in the list.
*/
/*===========================================================================*/
/*===========================================================================*/

void* List_GetLast (List list);

/*!<
  \Description Returns the last item in the linked list
  \Parameters
	  \in	list		Handle to the list
  \Returns
	  - Last item in the list
	  - NULL if there are no items in the list.
*/
/*===========================================================================*/
/*===========================================================================*/

void* List_GetDataAtIndex (List list, ULONG index);

/*!<
  \Description Returns the item in the linked list at the specifed index
  \Parameters
	  \in	list		Handle to the list
	  \in	index		Index (0 - numElements-1) of the item to be retrieved.
  \Returns
	  - Item in the specified index
	  - NULL in case of an invalid index.
*/
/*===========================================================================*/
/*===========================================================================*/

LONG List_GetIndex (List list);

/*!<
  \Description Returns the index of the item pointed to by the current internal
			   pointer of the linked list.
  \Parameters
	  \in	list		Handle to the list
  \Returns
	  - Index of item pointed to by current internal pointer of list specified.
	  - INVALID_INDEX if no items in list or if current pointer was reset.
*/
/*===========================================================================*/
/*===========================================================================*/

ULONG List_Prepend (List list, const void *data);

/*!<
  \Description Prepend an item to the list (i.e. Make new item the first element
			   of the list.)
  \Parameters
	  \in	list		Handle to the list
	  \in	data		Item/Element to be prepended.
  \Returns
	  - Index of item inserted into the list. Always 0 in this case.
*/
/*===========================================================================*/
/*===========================================================================*/

ULONG List_Append (List list, const void *data);

/*!<
  \Description Append an item to the list (i.e. Make new item the last element
			   of the list.)
  \Parameters
	  \in	list		Handle to the list
	  \in	data		Item/Element to be appended
  \Returns
	  - Index of item inserted into the list. Always numElements-1 in this case.
*/
/*===========================================================================*/
/*===========================================================================*/

ULONG List_Insert (List list, const void *data);

/*!<
  \Description Insert an item to the list at the current position.
  \Parameters
	  \in	list		Handle to the list
	  \in	data		Item/Element to be inserted
  \Returns
	  - Index of item inserted into the list.
*/
/*===========================================================================*/
/*===========================================================================*/

ULONG List_InsertAtIndex (List list, const void *data, ULONG index);

/*!<
  \Description Insert an item at the specified index.
  \Parameters
	  \in	list		Handle to the list
	  \in	data		Item/Element to be inserted
	  \in	index		Position to be inserted at
  \Returns
	  - Index of item inserted into the list.
*/
/*===========================================================================*/
/*===========================================================================*/

void* List_Remove (List list);

/*!<
  \Description Remove the current element of the list
  \Parameters
	  \in	list		Handle to the list
  \Returns
	  - Item removed from the list.
	  - NULL if no items in list or if current pointer was reset.
*/
/*===========================================================================*/
/*===========================================================================*/

BOOLEAN List_RemoveData (List list, const void *data);

/*!<
  \Description Remove the first occurence of an element in the list
  \Parameters
	  \in	list		Handle to the list
	  \in	data		Item/Element to be removed
  \Returns
	  - TRUE - If item was present and removed from list
	  - FALSE - If item was not present
*/
/*===========================================================================*/
/*===========================================================================*/

void List_Clear (List list);

/*!<
  \Description Clears the list of all elements present.
  \Parameters
	  \in	list		Handle to the list
  \Returns
	  - None
*/
/*===========================================================================*/

#ifdef __cplusplus
}
#endif

#endif
