/*
	slim_coll_tree.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE

/* API */

slim_bool
TTree_Initialize(TTree *self)
{
	slim_bool result;
	
	SLIM_FROM_PUSH(SLIM_COLL_FROM_TREE);
	result = TVarBag_InitializeX(&self->fBase, SLIM_COLL_ROUNDUP(sizeof(TTreeItemHolder)));
	SLIM_FROM_POP();
	self->fRoot = slim_pix_nil;
	return result;
}

void
TTree_MakeEmpty(TTree *self)
{
	TVarBag_MakeEmpty(&self->fBase);
	self->fRoot = slim_pix_nil;
}

slim_pix
TTree_NewItem(TTree *self, slim_int in_item_size)
{
	slim_pix pix;
	TTreeItemHolder *holder;

	pix = TVarBag_AllocHolder(&self->fBase, in_item_size, (void**)&holder);
	if (pix){
		holder->fPrev = pix; holder->fNext = slim_pix_nil;
		holder->fParent = slim_pix_nil; holder->fFirstChild = slim_pix_nil;
		TVarBag_Unlocate(&self->fBase, pix);
	}
	TTree_VerifyPixOrNil(self, pix);
	return pix;
}

slim_pix
TTree_ZeroNewItem(TTree *self, slim_int in_item_size)
{
	slim_pix pix;
	TTreeItemHolder *holder;
	void *p;

	pix = TVarBag_AllocHolder(&self->fBase, in_item_size, (void**)&holder);
	if (pix){
		holder->fPrev = pix; holder->fNext = slim_pix_nil;
		holder->fParent = slim_pix_nil; holder->fFirstChild = slim_pix_nil;
		p = (slim_byte *)holder + self->fBase.fHeaderSize;
		slim_memset(p, 0, in_item_size);
		TVarBag_Unlocate(&self->fBase, pix);
	}
	TTree_VerifyPixOrNil(self, pix);
	return pix;
}

void
TTree_ChainChildAfter(TTree *self, slim_pix in_parent_pix, slim_pix in_after_this, slim_pix in_pix)
{
	TTreeItemHolder *holder_parent, *holder_prev, *holder_next, *holder, *holder_firstchild;
	
	TTree_VerifyPix(self, in_parent_pix);
	TTree_VerifyPix(self, in_pix);
	TTree_VerifyPixOrNil(self, in_after_this);

	holder = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, in_pix);
	if (holder->fParent != slim_pix_nil)
		TTree_Unchain(self, in_pix);
	holder_parent = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, in_parent_pix);
	if (holder_parent->fFirstChild == slim_pix_nil){
		SLIM_ASSERT(in_after_this == slim_pix_nil);
		holder_parent->fFirstChild = in_pix;
	}else{
		slim_pix firstchild_pix = holder_parent->fFirstChild;
		if (in_after_this == slim_pix_nil){
			holder_firstchild = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, firstchild_pix);
			in_after_this = holder_firstchild->fPrev;
			TVarBag_Unlocate(&self->fBase, firstchild_pix);
			holder_parent->fFirstChild = in_pix;
		}
		holder_prev = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, in_after_this);
		SLIM_ASSERT(in_parent_pix == holder_prev->fParent);
		if (holder_prev->fNext == slim_pix_nil) {
			holder_next = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, firstchild_pix);
			holder->fPrev = in_after_this; 
			if (holder_parent->fFirstChild == in_pix) {
				SLIM_ASSERT(holder_prev->fNext == slim_pix_nil);
				holder->fNext = firstchild_pix;
			} else {
				holder->fNext = slim_pix_nil;
				holder_prev->fNext = in_pix; 
			}
			holder_next->fPrev = in_pix;
			TVarBag_Unlocate(&self->fBase, firstchild_pix);
		} else {
			holder_next = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, holder_prev->fNext);
			holder->fPrev = in_after_this; holder->fNext = holder_prev->fNext;
			holder_prev->fNext = in_pix; holder_next->fPrev = in_pix;
			TVarBag_Unlocate(&self->fBase, holder->fNext);
		}
		TVarBag_Unlocate(&self->fBase, in_after_this);
	}
	holder->fParent = in_parent_pix;
	TVarBag_Unlocate(&self->fBase, in_pix);
	TVarBag_Unlocate(&self->fBase, in_parent_pix);
}

void
TTree_ChainChildBefore(TTree *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_pix)
{
	TTreeItemHolder *holder_parent, *holder_prev, *holder_next, *holder;
	
	TTree_VerifyPix(self, in_parent_pix);
	TTree_VerifyPix(self, in_pix);
	TTree_VerifyPixOrNil(self, in_before_this);

	holder = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, in_pix);
	if (holder->fParent != slim_pix_nil)
		TTree_Unchain(self, in_pix);
	holder_parent = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, in_parent_pix);
	if (holder_parent->fFirstChild == slim_pix_nil){
		SLIM_ASSERT(in_before_this == slim_pix_nil);
		holder_parent->fFirstChild = in_pix;
	}else{
		if (in_before_this == holder_parent->fFirstChild)
			holder_parent->fFirstChild = in_pix;
		else if (in_before_this == slim_pix_nil)
			in_before_this = holder_parent->fFirstChild;
		holder_next = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, in_before_this);
		SLIM_ASSERT(in_parent_pix == holder_next->fParent);
		holder_prev = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, holder_next->fPrev);
		holder->fPrev = holder_next->fPrev;
		holder_next->fPrev = in_pix;
		if (in_before_this == holder_parent->fFirstChild) {
			holder->fNext = slim_pix_nil;
			holder_prev->fNext = in_pix;
		} else {
			holder->fNext = in_before_this;
			if (holder_parent->fFirstChild != in_pix)
				holder_prev->fNext = in_pix;
			else {
				SLIM_ASSERT(holder_prev->fNext == slim_pix_nil);
			}
		}
		TVarBag_Unlocate(&self->fBase, in_before_this);
		TVarBag_Unlocate(&self->fBase, holder->fPrev);
	}
	holder->fParent = in_parent_pix;
	TVarBag_Unlocate(&self->fBase, in_pix);
	TVarBag_Unlocate(&self->fBase, in_parent_pix);
}

void
TTree_Unchain(TTree *self, slim_pix in_pix)
{
	TTreeItemHolder *holder, *holder_parent, *holder_prev, *holder_next;

	TTree_VerifyPix(self, in_pix);

	holder = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, in_pix);
	if (holder->fParent == slim_pix_nil){
		if (self->fRoot == in_pix)
			self->fRoot = slim_pix_nil;
		goto escape;
	}
	holder_parent = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, holder->fParent);
	if (holder_parent->fFirstChild == in_pix){
		holder_parent->fFirstChild = holder->fNext;
	} else {
		holder_prev = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, holder->fPrev);
		holder_prev->fNext = holder->fNext;
		TVarBag_Unlocate(&self->fBase, holder->fPrev);
	}
	if (holder_parent->fFirstChild != slim_pix_nil) {
		if (holder->fNext == slim_pix_nil) {
			holder_next = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, holder_parent->fFirstChild);
			holder_next->fPrev = holder->fPrev;
			TVarBag_Unlocate(&self->fBase, holder_parent->fFirstChild);
		} else {
			holder_next = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, holder->fNext);
			holder_next->fPrev = holder->fPrev;
			TVarBag_Unlocate(&self->fBase, holder->fNext);
		}
	}
	TVarBag_Unlocate(&self->fBase, holder->fParent);
	holder->fNext = slim_pix_nil; holder->fPrev = in_pix;
	holder->fParent = slim_pix_nil;
escape:
	TVarBag_Unlocate(&self->fBase, in_pix);
}

slim_bool
TTree_IsChained(TTree *self, slim_pix in_pix)
{
	TTreeItemHolder *holder;
	slim_bool chained;

	TTree_VerifyPix(self, in_pix);

	holder = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, in_pix);
	chained = holder->fParent != slim_pix_nil || self->fRoot == in_pix;
	TVarBag_Unlocate(&self->fBase, in_pix);
	return chained;
}

#ifdef SLIM_CONFIG_DEBUG
slim_pix
TTree_Parent(TTree *self, slim_pix in_pix)
{
	TTreeItemHolder *holder;
	slim_pix parent;

	TTree_VerifyPix(self, in_pix);

	holder = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, in_pix);
	parent = holder->fParent;
	TVarBag_Unlocate(&self->fBase, in_pix);
	TTree_VerifyPixOrNil(self, parent);
	return parent;
}

slim_pix
TTree_FirstChild(TTree *self, slim_pix in_pix)
{
	TTreeItemHolder *holder;
	slim_pix first_child;

	TTree_VerifyPix(self, in_pix);

	holder = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, in_pix);
	first_child = holder->fFirstChild;
	TVarBag_Unlocate(&self->fBase, in_pix);
	TTree_VerifyPixOrNil(self, first_child);
	return first_child;
}

slim_pix
TTree_Next(TTree *self, slim_pix in_pix)
{
	TTreeItemHolder *holder;
	slim_pix next;

	TTree_VerifyPix(self, in_pix);

	holder = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, in_pix);
	next = holder->fNext;
	TVarBag_Unlocate(&self->fBase, in_pix);
	TTree_VerifyPixOrNil(self, next);
	return next;
}
#endif

slim_pix
TTree_Prev(TTree *self, slim_pix in_pix)
{
	TTreeItemHolder *holder, *holder_parent;
	slim_pix prev;

	TTree_VerifyPix(self, in_pix);

	holder = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, in_pix);
	if (holder->fParent == slim_pix_nil){
		prev = slim_pix_nil;
	}else{
		holder_parent = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, holder->fParent);
		if (in_pix == holder_parent->fFirstChild)
			prev = slim_pix_nil;
		else
			prev = holder->fPrev;
		TVarBag_Unlocate(&self->fBase, holder->fParent);
	}
	TVarBag_Unlocate(&self->fBase, in_pix);
	TTree_VerifyPixOrNil(self, prev);
	return prev;
}

void
TTree_SetRoot(TTree *self, slim_pix in_pix)
{
	TTree_VerifyPix(self, in_pix);

	if (self->fRoot)
		TTree_Unchain(self, self->fRoot);
	self->fRoot = in_pix;
}

slim_pix
TTree_LastChild(TTree *self, slim_pix in_pix)
{
	TTreeItemHolder *holder, *holder_firstchild;
	slim_pix last_child;

	TTree_VerifyPix(self, in_pix);

	holder = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, in_pix);
	if (holder->fFirstChild == slim_pix_nil){
		last_child = slim_pix_nil;
	}else{
		holder_firstchild = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, holder->fFirstChild);
		last_child = holder_firstchild->fPrev;
		TVarBag_Unlocate(&self->fBase, holder->fFirstChild);
	}
	TVarBag_Unlocate(&self->fBase, in_pix);
	TTree_VerifyPixOrNil(self, last_child);
	return last_child;
}

void
TTree_Remove(TTree *self, slim_pix in_pix)
{
	slim_pix pix, next;

	TTree_VerifyPix(self, in_pix);

	pix = TTree_FirstChild(self, in_pix);
	while (pix){
		next = TTree_Next(self, pix);
		TTree_Remove(self, pix);
		pix = next;
	}
	if (TTree_IsChained(self, in_pix))
		TTree_Unchain(self, in_pix);
	TVarBag_Remove(&self->fBase, in_pix);
}

void
TTree_TidyRemove(TTree *self, slim_pix in_pix, TTreeTidyProc in_tidy_proc, slim_opaque in_arg)
{
	slim_pix pix, next;

	TTree_VerifyPix(self, in_pix);

	pix = TTree_FirstChild(self, in_pix);
	while (pix){
		next = TTree_Next(self, pix);
		TTree_TidyRemove(self, pix, in_tidy_proc, in_arg);
		pix = next;
	}
	if (TTree_IsChained(self, in_pix))
		TTree_Unchain(self, in_pix);
	(*in_tidy_proc)(self, in_pix, in_arg);
	TVarBag_Remove(&self->fBase, in_pix);
}

/*
	test if the item in_pix1 is a descendant of item in_pix2
*/
slim_bool
TTree_IsDescendant(TTree *self, slim_pix in_pix1, slim_pix in_pix2)
{
	TTreeItemHolder *holder;
	slim_pix parent;

	TTree_VerifyPix(self, in_pix1);
	TTree_VerifyPix(self, in_pix2);

	do {
		holder = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, in_pix1);
		parent = holder->fParent;
		TVarBag_Unlocate(&self->fBase, in_pix1);
		if (in_pix2 == holder->fParent)
			return slim_true;
		in_pix1 = parent;
	} while (in_pix1);
	return slim_false;
}

slim_pix
TTree_DuplicateItem(TTree *self, slim_pix in_pix)
{
	TTreeItemHolder *new_holder;
	slim_pix pix;

	TTree_VerifyPix(self, in_pix);
	
	pix = TVarBag_DuplicateItem(&self->fBase, in_pix);
	if (pix == slim_pix_nil)
		return slim_pix_nil;

	new_holder = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, pix);

	new_holder->fPrev = pix; new_holder->fNext = slim_pix_nil;
	new_holder->fParent = slim_pix_nil; new_holder->fFirstChild = slim_pix_nil;

	TVarBag_Unlocate(&self->fBase, pix);
	TTree_VerifyPixOrNil(self, pix);
	return pix;
}


#define TCOMMONTREE TTree
#define TCOMMONTREE_NodeCmp TTree_NodeCmp
#define TCOMMONTREE_NodeCmp2 TTree_NodeCmp2
#define TCOMMONTREETraverse_Visited TTreeTraverse_Visited
#define TCOMMONTREETraverse_Next TTreeTraverse_Next
#define TCOMMONTREETraverse_Initialize TTreeTraverse_Initialize
#define TCOMMONTREE_ForeachAncestor TTree_ForeachAncestor
#define TCOMMONTREE_Foreach TTree_Foreach
/* macro from the beginning . */
#define TCOMMONTREE_Parent(a, b) TTree_Parent((a), (b))
#define TCOMMONTREE_Next(a, b) TTree_Next((a), (b))
#define TCOMMONTREE_Root(a) TTree_Root(a)
#define TCOMMONTREE_LockItem(a, b) TTree_LockItem((a), (b))
#define TCOMMONTREE_UnlockItem(a, b) TTree_UnlockItem((a), (b))
#define TCOMMONTREE_Parent(a, b) TTree_Parent((a), (b))
#define TCOMMONTREETraverse TTreeTraverse
#define TCOMMONTREE_Generation TTree_Generation
#define TCOMMONTREE_RaiseBelowGen TTree_RaiseBelowGen
#define TCOMMONTREE_AdjustGen TTree_AdjustGen
#define TCOMMONTREE_SameParentNode TTree_SameParentNode

/* Include template file. */
#include "treetpl.txt"


slim_bool
TTree_BeginVisit(TTree *self, slim_pix in_pix, TTreeVisit *out_visit)
{
	TTree_VerifyPix(self, in_pix);

#ifndef SLIM_CONFIG_REDUCE_MEMSET
	slim_memset(out_visit, 0, sizeof(TTreeVisit));
#endif
	if (in_pix == slim_pix_nil)
		in_pix = TTree_Root(self);
	/* for safety */
	if (in_pix == slim_pix_nil)
		return slim_false;
	out_visit->fIndex = in_pix;
	out_visit->fItemHolder = TMemNode_Lock(&self->fBase.fBase, SLIM_VARBAG_PIX_OFFS(in_pix), &out_visit->fHandle);
	return slim_true;
}

void
TTree_EndVisit(TTree *self, TTreeVisit *in_visit)
{
	if (in_visit->fHandle) {
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Unlock(&self->fBase.fBase, SLIM_VARBAG_PIX_OFFS(in_visit->fIndex));
#else		
		/* slim_handle_unlock is faster than TMemNode_Unlock */
		slim_handle_unlock(in_visit->fHandle);
#endif		
	}
}

void *
TTree_VisitAt(TTree *self, slim_pix in_pix, TTreeVisit *inout_visit)
{
	TTree_VerifyPix(self, in_pix);

	SLIM_ASSERT(inout_visit->fIndex);
	SLIM_ASSERT(inout_visit->fHandle);
	SLIM_ASSERT(inout_visit->fItemHolder);

	if (SLIM_MEMNODE_INSAMEPAGE((slim_int)SLIM_VARBAG_PIX_OFFS(in_pix),
								(slim_int)SLIM_VARBAG_PIX_OFFS(inout_visit->fIndex))){
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Unlock(&self->fBase.fBase, SLIM_VARBAG_PIX_OFFS(inout_visit->fIndex));
#endif
		inout_visit->fItemHolder = (TTreeItemHolder *)(
			(slim_byte *)inout_visit->fItemHolder +
			((slim_int)SLIM_VARBAG_PIX_OFFS(in_pix) - (slim_int)SLIM_VARBAG_PIX_OFFS(inout_visit->fIndex)) );
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Lock(&self->fBase.fBase, SLIM_VARBAG_PIX_OFFS(in_pix), &inout_visit->fHandle);
#endif
	}else{
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Unlock(&self->fBase.fBase, SLIM_VARBAG_PIX_OFFS(inout_visit->fIndex));
#else		
		/* slim_handle_unlock is faster than TMemNode_Unlock */
		slim_handle_unlock(inout_visit->fHandle);
#endif		
		inout_visit->fItemHolder = TMemNode_Lock(&self->fBase.fBase, SLIM_VARBAG_PIX_OFFS(in_pix), &inout_visit->fHandle);
	}
	inout_visit->fIndex = in_pix;
	return (slim_byte *)inout_visit->fItemHolder + self->fBase.fHeaderSize;
}

void *
TTree_VisitRoot(TTree *self, TTreeVisit *inout_visit)
{
	return TTree_VisitAt(self, TTree_Root(self), inout_visit);
}

void *
TTree_VisitNext(TTree *self, TTreeVisit *inout_visit)
{
	slim_pix pix;
	
	pix = inout_visit->fItemHolder->fNext;
	if (pix == slim_pix_nil)
		return slim_nil;
	return TTree_VisitAt(self, pix, inout_visit);
}

void *
TTree_VisitPrev(TTree *self, TTreeVisit *inout_visit)
{
	TTreeItemHolder *holder_parent;
	slim_pix parent, pix;
	
	parent = inout_visit->fItemHolder->fParent;
	if (parent == slim_pix_nil){
		pix = slim_pix_nil;
	}else{
		holder_parent = (TTreeItemHolder *)TVarBag_Locate(&self->fBase, parent);
		if (inout_visit->fIndex == holder_parent->fFirstChild)
			pix = slim_pix_nil;
		else
			pix = inout_visit->fItemHolder->fPrev;
		TVarBag_Unlocate(&self->fBase, parent);
	}
	if (pix == slim_pix_nil)
		return slim_nil;
	return TTree_VisitAt(self, pix, inout_visit);
}

void *
TTree_VisitParent(TTree *self, TTreeVisit *inout_visit)
{
	slim_pix pix;
	
	pix = inout_visit->fItemHolder->fParent;
	if (pix == slim_pix_nil)
		return slim_nil;
	return TTree_VisitAt(self, pix, inout_visit);
}

void *
TTree_VisitFirstChild(TTree *self, TTreeVisit *inout_visit)
{
	slim_pix pix;
	
	pix = inout_visit->fItemHolder->fFirstChild;
	if (pix == slim_pix_nil)
		return slim_nil;
	return TTree_VisitAt(self, pix, inout_visit);
}

void *
TTree_VisitLastChild(TTree *self, TTreeVisit *inout_visit)
{
	slim_pix pix;

	pix = TTree_LastChild(self, inout_visit->fIndex);
	if (pix == slim_pix_nil)
		return slim_nil;
	return TTree_VisitAt(self, pix, inout_visit);
}

/* tree traverse helper */
/*   sample:
	void
	f(TTree *in_tree, slim_pix in_from_pix, slim_int in_from_dir, slim_pix in_to_pix, slim_int in_to_dir)
	{
		TTreeTraverse trav;
		slim_pix pix;
		slim_int dir;

		TTreeTraverse_Initialize(&trav, in_from_pix, in_from_dir);

		for (;;){
			if (TTreeTraverse_Visited(&trav, in_to_pix, in_to_dir))
				break;
			TTreeTraverse_Next(&trav, in_tree, &pix, &dir);

			visit pix here!
			
		}
	}
*/

void
TTreeTraverse_Initialize(TTreeTraverse *self, slim_pix in_pix, slim_int in_dir)
{
	self->fPix = in_pix;
	self->fDirection = (slim_short)in_dir;	SLIM_ASSERT_TYPE(self->fDirection, slim_short);
	self->fVisited = 0;
}

#ifndef SLIM_CONFIG_INLINE_TTreeTraverse_Visited
slim_bool
TTreeTraverse_Visited(TTreeTraverse *self, slim_pix in_pix, slim_int in_dir)
{
	if (!self->fVisited)
		return slim_false;
	else
		return in_pix == self->fPix && in_dir == self->fDirection;
}
#endif /* end SLIM_CONFIG_INLINE_TTreeTraverse_Visited */

slim_int
TTreeTraverse_Next(TTreeTraverse *self, TTree *in_tree, slim_pix *out_pix, slim_int *out_dir)
{
	slim_pix pix;
	slim_int depth;
	
	TTree_VerifyPix(in_tree, self->fPix);
	depth = 0;
	if (!self->fVisited){
		self->fVisited = 1;
		*out_pix = self->fPix;
		*out_dir = self->fDirection;
		return depth;
	}
	pix = self->fPix;
	if (self->fDirection == SLIM_DOWN){
		pix = TTree_FirstChild(in_tree, pix);
		if (pix){
			depth = 1;
		}else{
			pix = self->fPix;
			self->fDirection = SLIM_UP;
		}
	}else{
		pix = TTree_Next(in_tree, pix);
		if (pix){
			self->fDirection = SLIM_DOWN;
		}else{
			pix = TTree_Parent(in_tree, self->fPix);
			depth = -1;
		}
	}
	TTree_VerifyPix(in_tree, pix);
	self->fPix = pix;
	*out_pix = self->fPix;
	*out_dir = self->fDirection;
	return depth;
}

/*
	W A R N I N G:
		It is not yet inspected that TTreeTraverse_Prev() can be used safely with TTreeTraverse_Next().
*/
slim_int
TTreeTraverse_Prev(TTreeTraverse *self, TTree *in_tree, slim_pix *out_pix, slim_int *out_dir)
{
	slim_pix pix;
	slim_int depth;
	
	TTree_VerifyPix(in_tree, self->fPix);
	
	depth = 0;
	if (!self->fVisited){
		self->fVisited = 1;
		*out_pix = self->fPix;
		*out_dir = self->fDirection;
		return depth;
	}
	pix = self->fPix;
	if (self->fDirection == SLIM_DOWN){
		pix = TTree_LastChild(in_tree, pix);
		if (pix){
			depth = 1;
		}else{
			pix = self->fPix;
			self->fDirection = SLIM_UP;
		}
	}else{
		pix = TTree_Prev(in_tree, pix);
		if (pix){
			self->fDirection = SLIM_DOWN;
		}else{
			pix = TTree_Parent(in_tree, self->fPix);
			depth = -1;
		}
	}
	self->fPix = pix;
	TTree_VerifyPix(in_tree, self->fPix);
	*out_pix = self->fPix;
	*out_dir = self->fDirection;
	return depth;
}

void
TTreeTraverse_LastVisited(TTreeTraverse *self, slim_pix *out_pix, slim_int *out_dir)
{
	if (!self->fVisited && self->fDirection == SLIM_DOWN){
		*out_pix = slim_pix_nil;
	}else{
		*out_pix = self->fPix;
		*out_dir = self->fDirection;
	}
}

#ifndef SLIM_CONFIG_INLINE_TTreeTraverse_SkipDescendants
void
TTreeTraverse_SkipDescendants(TTreeTraverse *self)
{
	SLIM_ASSERT(self->fDirection == SLIM_DOWN && self->fVisited);
	self->fDirection = SLIM_UP;
	self->fVisited = 0;
}
#endif /* end SLIM_CONFIG_INLINE_TTreeTraverse_SkipDescendants */

void
TTreeTraverse_SkipSiblings(TTreeTraverse *self, slim_pix in_parent)
{
	SLIM_ASSERT(self->fDirection == SLIM_UP && self->fVisited && in_parent);
	self->fDirection = SLIM_UP;
	self->fPix = in_parent;
	self->fVisited = 0;
}

/**** Traverse with Visit *****/

slim_bool
TTreeTraverseVisit_Initialize(TTreeTraverseVisit *self,  TTree *in_tree, slim_pix in_pix, slim_int in_dir)
{
	TTree_VerifyPix(in_tree, in_pix);
	
	self->fTree = in_tree;
	TTreeTraverse_Initialize(&self->fTrav, in_pix, in_dir);
	return TTree_BeginVisit(self->fTree, in_pix, &self->fVisit);
}

void
TTreeTraverseVisit_Finalize(TTreeTraverseVisit *self)
{
	TTree_EndVisit(self->fTree, &self->fVisit);
	self->fTree = slim_nil;
}

slim_bool
TTreeTraverseVisit_Visited(TTreeTraverseVisit *self, slim_pix in_pix, slim_int in_dir)
{
	TTree_VerifyPix(self->fTree, in_pix);
	
	return TTreeTraverse_Visited(&self->fTrav, in_pix, in_dir);
}

slim_int
TTreeTraverseVisit_Next(TTreeTraverseVisit *self, slim_pix *out_pix, slim_int *out_dir, void **out_ptr)
{
	slim_int depth;

	depth = TTreeTraverse_Next(&self->fTrav, self->fTree, out_pix, out_dir);
	*out_ptr = TTree_VisitAt(self->fTree, *out_pix, &self->fVisit);
	TTree_VerifyPix(self->fTree, *out_pix);
	return depth;
}

void
TTreeTraverseVisit_LastVisited(TTreeTraverseVisit *self, slim_pix *out_pix, slim_int *out_dir, void **out_ptr)
{
	TTreeTraverse_LastVisited(&self->fTrav, out_pix, out_dir);
	*out_ptr = TTree_VisitAt(self->fTree, *out_pix, &self->fVisit);
	TTree_VerifyPix(self->fTree, *out_pix);
}

void
TTreeTraverseVisit_SkipDescendants(TTreeTraverseVisit *self)
{
	TTreeTraverse_SkipDescendants(&self->fTrav);
}
void
TTreeTraverseVisit_SkipSiblings(TTreeTraverseVisit *self, slim_pix in_parent)
{
	TTreeTraverse_SkipSiblings(&self->fTrav, in_parent);
}

#endif /* SLIM_CONFIG_MEMORY_ALTERNATIVE */
