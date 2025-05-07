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
*  File Name			:	CList.cpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class CList.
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

#include "clist.hpp"


// Class CList

CList::CList()
{
	m_List  = List_New();
}

CList::~CList()
{
	List_Delete(m_List);
}

CList::CList (List initList)
{
	void *item;

	do {

		m_List  = List_New();

		if (NULL == initList)
			break;

		for (item = List_GetFirst (initList); item;
			 item = List_GetNext (initList)) {

			List_Append (m_List, item);
		}

	} while (FALSE);
}

void CList::Clear ()
{
	List_Clear(m_List);
}

ULONG CList::Count ()
{
	return ( List_GetNumberOfItems (m_List) );
}

void* CList::Get (ULONG index)
{
	void *vptr = List_GetDataAtIndex (m_List, index);
	return ( vptr );
}

void* CList::GetFirst ()
{
	void *vptr = List_GetFirst (m_List);
	return vptr;
}

void* CList::GetNext ()
{
	void *vptr = List_GetNext (m_List);
	return vptr;
}

void* CList::GetLast ()
{
	void *vptr = List_GetLast (m_List);
	return vptr;
}

void* CList::GetPrevious ()
{
	void *vptr = List_GetPrevious (m_List);
	return vptr;
}

ULONG CList::Add (void *item)
{
	ULONG ndx = List_Append (m_List, item);
	return ndx;
}

void CList::Delete (ULONG index)
{
	List_RemoveData (m_List, List_GetDataAtIndex (m_List, index));
}

void CList::Remove (void *item)
{
	List_RemoveData (m_List, item);
}

LONG CList::Find (void *item)
{
	LONG retval =  List_Find (m_List, item);
	return ( retval );
}

void* CList::RemoveCurrent ()
{
	void* volatile item = NULL;

	item = List_Remove (m_List);

	return item;
}

ULONG CList::Insert (void *item)
{
	ULONG ndx = List_Insert (m_List, item);
	return ( ndx );
}

ULONG CList::InsertAt (void *item, ULONG index)
{
	ULONG ndx = List_InsertAtIndex (m_List, item, index);
	return (ndx);
}

CList& CList::operator = (CList &assignList)
{
	void *item;
	List_Clear (m_List);

	for (item = assignList.GetFirst (); item;
		 item = assignList.GetNext ()) {

		List_Append (m_List, item);
	}

	return (*this);
}

CList::operator List ()
{
	return m_List;
}
