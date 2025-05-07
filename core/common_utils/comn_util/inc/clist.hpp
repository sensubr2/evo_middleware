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
*  File Name			:	clist.hpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class Clist.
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

#ifndef CLIST_HPP
#define CLIST_HPP

#include "list.h"
#include "cobject.hpp"

class CList : public CObject
{
	public:

	CList ();

	CList (List initList);

	virtual ~CList();

	void Clear ();

	ULONG Count ();

	void * Get (ULONG index);

	void * GetFirst ();

	void * GetNext ();

	void * GetLast ();

	void * GetPrevious ();

	ULONG Add (void *item);

	void Delete (ULONG index);

	void Remove (void *item);

	LONG Find (void *item);

	void * RemoveCurrent ();

	ULONG Insert (void *item);

	ULONG InsertAt (void *item, ULONG index);

	CList& operator = (CList &);

	operator List ();

	private:

	List m_List;
};

#endif
