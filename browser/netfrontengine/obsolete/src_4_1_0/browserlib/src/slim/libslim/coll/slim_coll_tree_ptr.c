/*
	slim_coll_tree_ptr.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_POINTER_MEMNODE

/* API */

slim_bool
TPtrTree_Initialize(TPtrTree *self)
{
	slim_bool result;
	
	SLIM_FROM_PUSH(SLIM_COLL_FROM_PTRTREE);
	result = TPtrVarBag_InitializeX(&self->fBase, SLIM_COLL_ROUNDUP(sizeof(TTreeItemHolder)));
	SLIM_FROM_POP();
	self->fRoot = slim_pix_nil;
	return result;
}
void
TPtrTree_MakeEmpty(TPtrTree *self)
{
	TPtrVarBag_MakeEmpty(&self->fBase);
	self->fRoot = slim_pix_nil;
}

slim_pix
TPtrTree_NewItem(TPtrTree *self, slim_int in_item_size)
{
	slim_pix pix;
	TTreeItemHolder *holder;

	pix = TPtrVarBag_AllocHolder(&self->fBase, in_item_size, (void**)&holder);
	if (pix){
		holder->fPrev = pix; holder->fNext = slim_pix_nil;
		holder->fParent = slim_pix_nil; holder->fFirstChild = slim_pix_nil;
		TPtrVarBag_Unlocate(&self->fBase, pix);
	}
	TPtrTree_VerifyPixOrNil(self, pix);
	return pix;
}

slim_pix
TPtrTree_ZeroNewItem(TPtrTree *self, slim_int in_item_size)
{
	slim_pix pix;
	TTreeItemHolder *holder;
	void *p;

	pix = TPtrVarBag_AllocHolder(&self->fBase, in_item_size, (void**)&holder);
	if (pix){
		holder->fPrev = pix; holder->fNext = slim_pix_nil;
		holder->fParent = slim_pix_nil; holder->fFirstChild = slim_pix_nil;
		p = (slim_byte *)holder + self->fBase.fHeaderSize;
		slim_memset(p, 0, in_item_size);
		TPtrVarBag_Unlocate(&self->fBase, pix);
	}
	TPtrTree_VerifyPixOrNil(self, pix);
	return pix;
}

void
TPtrTree_ChainChildAfter(TPtrTree *self, slim_pix in_parent_pix, slim_pix in_after_this, slim_pix in_pix)
{
	TTreeItemHolder *holder_parent, *holder_prev, *holder_next, *holder, *holder_firstchild;
	
	TPtrTree_VerifyPix(self, in_parent_pix);
	TPtrTree_VerifyPix(self, in_pix);
	TPtrTree_VerifyPixOrNil(self, in_after_this);

	holder = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, in_pix);
	if (holder->fParent != slim_pix_nil)
		TPtrTree_Unchain(self, in_pix);
	holder_parent = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, in_parent_pix);
	if (holder_parent->fFirstChild == slim_pix_nil){
		SLIM_ASSERT(in_after_this == slim_pix_nil);
		holder_parent->fFirstChild = in_pix;
	}else{
		slim_pix firstchild_pix = holder_parent->fFirstChild;
		if (in_after_this == slim_pix_nil){
			holder_firstchild = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, firstchild_pix);
			in_after_this = holder_firstchild->fPrev;
			TPtrVarBag_Unlocate(&self->fBase, firstchild_pix);
			holder_parent->fFirstChild = in_pix;
		}
		holder_prev = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, in_after_this);
		SLIM_ASSERT(in_parent_pix == holder_prev->fParent);
		if (holder_prev->fNext == slim_pix_nil) {
			holder_next = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, firstchild_pix);
			holder->fPrev = in_after_this; 
			if (holder_parent->fFirstChild == in_pix) {
				SLIM_ASSERT(holder_prev->fNext == slim_pix_nil);
				holder->fNext = firstchild_pix;
			} else {
				holder->fNext = slim_pix_nil;
				holder_prev->fNext = in_pix; 
			}
			holder_next->fPrev = in_pix;
			TPtrVarBag_Unlocate(&self->fBase, firstchild_pix);
		} else {
			holder_next = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, holder_prev->fNext);
			holder->fPrev = in_after_this; holder->fNext = holder_prev->fNext;
			holder_prev->fNext = in_pix; holder_next->fPrev = in_pix;
			TPtrVarBag_Unlocate(&self->fBase, holder->fNext);
		}
		TPtrVarBag_Unlocate(&self->fBase, in_after_this);
	}
	holder->fParent = in_parent_pix;
	TPtrVarBag_Unlocate(&self->fBase, in_pix);
	TPtrVarBag_Unlocate(&self->fBase, in_parent_pix);
}

void
TPtrTree_ChainChildBefore(TPtrTree *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_pix)
{
	TTreeItemHolder *holder_parent, *holder_prev, *holder_next, *holder;
	
	TPtrTree_VerifyPix(self, in_parent_pix);
	TPtrTree_VerifyPix(self, in_pix);
	TPtrTree_VerifyPixOrNil(self, in_before_this);

	holder = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, in_pix);
	if (holder->fParent != slim_pix_nil)
		TPtrTree_Unchain(self, in_pix);
	holder_parent = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, in_parent_pix);
	if (holder_parent->fFirstChild == slim_pix_nil){
		SLIM_ASSERT(in_before_this == slim_pix_nil);
		holder_parent->fFirstChild = in_pix;
	}else{
		if (in_before_this == holder_parent->fFirstChild)
			holder_parent->fFirstChild = in_pix;
		else if (in_before_this == slim_pix_nil)
			in_before_this = holder_parent->fFirstChild;
		holder_next = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, in_before_this);
		SLIM_ASSERT(in_parent_pix == holder_next->fParent);
		holder_prev = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, holder_next->fPrev);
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
		TPtrVarBag_Unlocate(&self->fBase, in_before_this);
		TPtrVarBag_Unlocate(&self->fBase, holder->fPrev);
	}
	holder->fParent = in_parent_pix;
	TPtrVarBag_Unlocate(&self->fBase, in_pix);
	TPtrVarBag_Unlocate(&self->fBase, in_parent_pix);
}

void
TPtrTree_Unchain(TPtrTree *self, slim_pix in_pix)
{
	TTreeItemHolder *holder, *holder_parent, *holder_prev, *holder_next;

	TPtrTree_VerifyPix(self, in_pix);

	holder = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, in_pix);
	if (holder->fParent == slim_pix_nil){
		if (self->fRoot == in_pix)
			self->fRoot = slim_pix_nil;
		goto escape;
	}
	holder_parent = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, holder->fParent);
	if (holder_parent->fFirstChild == in_pix){
		holder_parent->fFirstChild = holder->fNext;
	} else {
		holder_prev = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, holder->fPrev);
		holder_prev->fNext = holder->fNext;
		TPtrVarBag_Unlocate(&self->fBase, holder->fPrev);
	}
	if (holder_parent->fFirstChild != slim_pix_nil) {
		if (holder->fNext == slim_pix_nil) {
			holder_next = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, holder_parent->fFirstChild);
			holder_next->fPrev = holder->fPrev;
			TPtrVarBag_Unlocate(&self->fBase, holder_parent->fFirstChild);
		} else {
			holder_next = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, holder->fNext);
			holder_next->fPrev = holder->fPrev;
			TPtrVarBag_Unlocate(&self->fBase, holder->fNext);
		}
	}
	TPtrVarBag_Unlocate(&self->fBase, holder->fParent);
	holder->fNext = slim_pix_nil; holder->fPrev = in_pix;
	holder->fParent = slim_pix_nil;
escape:
	TPtrVarBag_Unlocate(&self->fBase, in_pix);
}

slim_bool
TPtrTree_IsChained(TPtrTree *self, slim_pix in_pix)
{
	TTreeItemHolder *holder;
	slim_bool chained;

	TPtrTree_VerifyPix(self, in_pix);

	holder = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, in_pix);
	chained = holder->fParent != slim_pix_nil || self->fRoot == in_pix;
	TPtrVarBag_Unlocate(&self->fBase, in_pix);
	return chained;
}

#ifdef SLIM_CONFIG_DEBUG
slim_pix
TPtrTree_Parent(TPtrTree *self, slim_pix in_pix)
{
	TTreeItemHolder *holder;
	slim_pix parent;

	TPtrTree_VerifyPix(self, in_pix);

	holder = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, in_pix);
	parent = holder->fParent;
	TPtrVarBag_Unlocate(&self->fBase, in_pix);
	TPtrTree_VerifyPixOrNil(self, parent);
	return parent;
}

slim_pix
TPtrTree_FirstChild(TPtrTree *self, slim_pix in_pix)
{
	TTreeItemHolder *holder;
	slim_pix first_child;

	TPtrTree_VerifyPix(self, in_pix);

	holder = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, in_pix);
	first_child = holder->fFirstChild;
	TPtrVarBag_Unlocate(&self->fBase, in_pix);
	TPtrTree_VerifyPixOrNil(self, first_child);
	return first_child;
}

slim_pix
TPtrTree_Next(TPtrTree *self, slim_pix in_pix)
{
	TTreeItemHolder *holder;
	slim_pix next;

	TPtrTree_VerifyPix(self, in_pix);

	holder = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, in_pix);
	next = holder->fNext;
	TPtrVarBag_Unlocate(&self->fBase, in_pix);
	TPtrTree_VerifyPixOrNil(self, next);
	return next;
}
#endif

slim_pix
TPtrTree_Prev(TPtrTree *self, slim_pix in_pix)
{
	TTreeItemHolder *holder, *holder_parent;
	slim_pix prev;

	TPtrTree_VerifyPix(self, in_pix);

	holder = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, in_pix);
	if (holder->fParent == slim_pix_nil){
		prev = slim_pix_nil;
	}else{
		holder_parent = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, holder->fParent);
		if (in_pix == holder_parent->fFirstChild)
			prev = slim_pix_nil;
		else
			prev = holder->fPrev;
		TPtrVarBag_Unlocate(&self->fBase, holder->fParent);
	}
	TPtrVarBag_Unlocate(&self->fBase, in_pix);
	TPtrTree_VerifyPixOrNil(self, prev);
	return prev;
}

void
TPtrTree_SetRoot(TPtrTree *self, slim_pix in_pix)
{
	TPtrTree_VerifyPix(self, in_pix);

	if (self->fRoot)
		TPtrTree_Unchain(self, self->fRoot);
	self->fRoot = in_pix;
}

slim_pix
TPtrTree_LastChild(TPtrTree *self, slim_pix in_pix)
{
	TTreeItemHolder *holder, *holder_firstchild;
	slim_pix last_child;

	TPtrTree_VerifyPix(self, in_pix);

	holder = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, in_pix);
	if (holder->fFirstChild == slim_pix_nil){
		last_child = slim_pix_nil;
	}else{
		holder_firstchild = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, holder->fFirstChild);
		last_child = holder_firstchild->fPrev;
		TPtrVarBag_Unlocate(&self->fBase, holder->fFirstChild);
	}
	TPtrVarBag_Unlocate(&self->fBase, in_pix);
	TPtrTree_VerifyPixOrNil(self, last_child);
	return last_child;
}

void
TPtrTree_Remove(TPtrTree *self, slim_pix in_pix)
{
	slim_pix pix, next;

	TPtrTree_VerifyPix(self, in_pix);

	pix = TPtrTree_FirstChild(self, in_pix);
	while (pix){
		next = TPtrTree_Next(self, pix);
		TPtrTree_Remove(self, pix);
		pix = next;
	}
	if (TPtrTree_IsChained(self, in_pix))
		TPtrTree_Unchain(self, in_pix);
	TPtrVarBag_Remove(&self->fBase, in_pix);
}

void
TPtrTree_TidyRemove(TPtrTree *self, slim_pix in_pix, TPtrTreeTidyProc in_tidy_proc, slim_opaque in_arg)
{
	slim_pix pix, next;

	TPtrTree_VerifyPix(self, in_pix);

	pix = TPtrTree_FirstChild(self, in_pix);
	while (pix){
		next = TPtrTree_Next(self, pix);
		TPtrTree_TidyRemove(self, pix, in_tidy_proc, in_arg);
		pix = next;
	}
	if (TPtrTree_IsChained(self, in_pix))
		TPtrTree_Unchain(self, in_pix);
	(*in_tidy_proc)(self, in_pix, in_arg);
	TPtrVarBag_Remove(&self->fBase, in_pix);
}

/*
	test if the item in_pix1 is a descendant of item in_pix2
*/
slim_bool
TPtrTree_IsDescendant(TPtrTree *self, slim_pix in_pix1, slim_pix in_pix2)
{
	TTreeItemHolder *holder;
	slim_pix parent;

	TPtrTree_VerifyPix(self, in_pix1);
	TPtrTree_VerifyPix(self, in_pix2);

	do {
		holder = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, in_pix1);
		parent = holder->fParent;
		TPtrVarBag_Unlocate(&self->fBase, in_pix1);
		if (in_pix2 == holder->fParent)
			return slim_true;
		in_pix1 = parent;
	} while (in_pix1);
	return slim_false;
}

slim_pix
TPtrTree_DuplicateItem(TPtrTree *self, slim_pix in_pix)
{
	TTreeItemHolder *new_holder;
	slim_pix pix;

	TPtrTree_VerifyPix(self, in_pix);
	
	pix = TPtrVarBag_DuplicateItem(&self->fBase, in_pix);
	if (pix == slim_pix_nil)
		return slim_pix_nil;

	new_holder = (TTreeItemHolder *)TPtrVarBag_Locate(&self->fBase, pix);

	new_holder->fPrev = pix; new_holder->fNext = slim_pix_nil;
	new_holder->fParent = slim_pix_nil; new_holder->fFirstChild = slim_pix_nil;

	TPtrVarBag_Unlocate(&self->fBase, pix);
	TPtrTree_VerifyPixOrNil(self, pix);
	return pix;
}

#define TCOMMONTREE TPtrTree
#define TCOMMONTREE_NodeCmp TPtrTree_NodeCmp
#define TCOMMONTREE_NodeCmp2 TPtrTree_NodeCmp2
#define TCOMMONTREETraverse_Visited TPtrTreeTraverse_Visited
#define TCOMMONTREETraverse_Next TPtrTreeTraverse_Next
#define TCOMMONTREETraverse_Initialize TPtrTreeTraverse_Initialize
#define TCOMMONTREE_ForeachAncestor TPtrTree_ForeachAncestor
#define TCOMMONTREE_Foreach TPtrTree_Foreach
/* macro from the beginning . */
#define TCOMMONTREE_Parent(a, b) TPtrTree_Parent((a), (b))
#define TCOMMONTREE_Next(a, b) TPtrTree_Next((a), (b))
#define TCOMMONTREE_Root(a) TPtrTree_Root(a)
#define TCOMMONTREE_LockItem(a, b) TPtrTree_LockItem((a), (b))
#define TCOMMONTREE_UnlockItem(a, b) TPtrTree_UnlockItem((a), (b))
#define TCOMMONTREE_Parent(a, b) TPtrTree_Parent((a), (b))
#define TCOMMONTREETraverse TPtrTreeTraverse
#define TCOMMONTREE_Generation TPtrTree_Generation
#define TCOMMONTREE_RaiseBelowGen TPtrTree_RaiseBelowGen
#define TCOMMONTREE_AdjustGen TPtrTree_AdjustGen
#define TCOMMONTREE_SameParentNode TPtrTree_SameParentNode
/* Include template file. */
#include "treetpl.txt"


slim_bool
TPtrTree_BeginVisit(TPtrTree *self, slim_pix in_pix, TPtrTreeVisit *out_visit)
{
	TPtrTree_VerifyPix(self, in_pix);
	
	slim_memset(out_visit, 0, sizeof(TPtrTreeVisit));
	if (in_pix == slim_pix_nil)
		in_pix = TPtrTree_Root(self);
	/* for safety */
	if (in_pix == slim_pix_nil)
		return slim_false;
	out_visit->fIndex = in_pix;
	return slim_true;
}

void
TPtrTree_EndVisit(TPtrTree *self, TPtrTreeVisit *in_visit)
{
}

void *
TPtrTree_VisitAt(TPtrTree *self, slim_pix in_pix, TPtrTreeVisit *inout_visit)
{
	TPtrTree_VerifyPix(self, in_pix);

	inout_visit->fIndex = in_pix;
	if (in_pix)
		return TPtrTree_LockItem(self, inout_visit->fIndex);
	return slim_nil;
}

void *
TPtrTree_VisitRoot(TPtrTree *self, TPtrTreeVisit *inout_visit)
{
	return TPtrTree_VisitAt(self, TPtrTree_Root(self), inout_visit);
}

void *
TPtrTree_VisitNext(TPtrTree *self, TPtrTreeVisit *inout_visit)
{
	slim_pix pix;
	
	pix = TPtrTree_Next(self, inout_visit->fIndex);
	if (pix == slim_pix_nil)
		return slim_nil;
	return TPtrTree_VisitAt(self, pix, inout_visit);
}

void *
TPtrTree_VisitPrev(TPtrTree *self, TPtrTreeVisit *inout_visit)
{
	slim_pix pix;
	
	pix = TPtrTree_Prev(self, inout_visit->fIndex);
	if (pix == slim_pix_nil)
		return slim_nil;
	return TPtrTree_VisitAt(self, pix, inout_visit);
}

void *
TPtrTree_VisitParent(TPtrTree *self, TPtrTreeVisit *inout_visit)
{
	slim_pix pix;
	
	pix = TPtrTree_Parent(self, inout_visit->fIndex);
	if (pix == slim_pix_nil)
		return slim_nil;
	return TPtrTree_VisitAt(self, pix, inout_visit);
}

void *
TPtrTree_VisitFirstChild(TPtrTree *self, TPtrTreeVisit *inout_visit)
{
	slim_pix pix;
	
	pix = TPtrTree_FirstChild(self, inout_visit->fIndex);
	if (pix == slim_pix_nil)
		return slim_nil;
	return TPtrTree_VisitAt(self, pix, inout_visit);
}

void *
TPtrTree_VisitLastChild(TPtrTree *self, TPtrTreeVisit *inout_visit)
{
	slim_pix pix;

	pix = TPtrTree_LastChild(self, inout_visit->fIndex);
	if (pix == slim_pix_nil)
		return slim_nil;
	return TPtrTree_VisitAt(self, pix, inout_visit);
}

/* tree traverse helper */
/*   sample:
	void
	f(TPtrTree *in_tree, slim_pix in_from_pix, slim_int in_from_dir, slim_pix in_to_pix, slim_int in_to_dir)
	{
		TPtrTreeTraverse trav;
		slim_pix pix;
		slim_int dir;

		TPtrTreeTraverse_Initialize(&trav, in_from_pix, in_from_dir);

		for (;;){
			if (TPtrTreeTraverse_Visited(&trav, in_to_pix, in_to_dir))
				break;
			TPtrTreeTraverse_Next(&trav, in_tree, &pix, &dir);

			visit pix here!
			
		}
	}
*/

void
TPtrTreeTraverse_Initialize(TPtrTreeTraverse *self, slim_pix in_pix, slim_int in_dir)
{
	self->fPix = in_pix;
	self->fDirection = (slim_short)in_dir;	SLIM_ASSERT_TYPE(self->fDirection, slim_short);
	self->fVisited = 0;
}

slim_bool
TPtrTreeTraverse_Visited(TPtrTreeTraverse *self, slim_pix in_pix, slim_int in_dir)
{
	if (!self->fVisited)
		return slim_false;
	else
		return in_pix == self->fPix && in_dir == self->fDirection;
}

slim_int
TPtrTreeTraverse_Next(TPtrTreeTraverse *self, TPtrTree *in_tree, slim_pix *out_pix, slim_int *out_dir)
{
	slim_pix pix;
	slim_int depth;
	
	TPtrTree_VerifyPix(in_tree, self->fPix);
	
	depth = 0;
	if (!self->fVisited){
		self->fVisited = 1;
		*out_pix = self->fPix;
		*out_dir = self->fDirection;
		return depth;
	}
	pix = self->fPix;
	if (self->fDirection == SLIM_DOWN){
		pix = TPtrTree_FirstChild(in_tree, pix);
		if (pix){
			depth = 1;
		}else{
			pix = self->fPix;
			self->fDirection = SLIM_UP;
		}
	}else{
		pix = TPtrTree_Next(in_tree, pix);
		if (pix){
			self->fDirection = SLIM_DOWN;
		}else{
			pix = TPtrTree_Parent(in_tree, self->fPix);
			depth = -1;
		}
	}
	self->fPix = pix;
	TPtrTree_VerifyPix(in_tree, self->fPix);
	*out_pix = self->fPix;
	*out_dir = self->fDirection;
	return depth;
}

/*
	W A R N I N G:
		It is not yet inspected that TPtrTreeTraverse_Prev() can be used safely with TPtrTreeTraverse_Next().
*/
slim_int
TPtrTreeTraverse_Prev(TPtrTreeTraverse *self, TPtrTree *in_tree, slim_pix *out_pix, slim_int *out_dir)
{
	slim_pix pix;
	slim_int depth;
	
	TPtrTree_VerifyPix(in_tree, self->fPix);
	
	depth = 0;
	if (!self->fVisited){
		self->fVisited = 1;
		*out_pix = self->fPix;
		*out_dir = self->fDirection;
		return depth;
	}
	pix = self->fPix;
	if (self->fDirection == SLIM_DOWN){
		pix = TPtrTree_LastChild(in_tree, pix);
		if (pix){
			depth = 1;
		}else{
			pix = self->fPix;
			self->fDirection = SLIM_UP;
		}
	}else{
		pix = TPtrTree_Prev(in_tree, pix);
		if (pix){
			self->fDirection = SLIM_DOWN;
		}else{
			pix = TPtrTree_Parent(in_tree, self->fPix);
			depth = -1;
		}
	}
	self->fPix = pix;
	TPtrTree_VerifyPix(in_tree, self->fPix);
	*out_pix = self->fPix;
	*out_dir = self->fDirection;
	return depth;
}

void
TPtrTreeTraverse_LastVisited(TPtrTreeTraverse *self, slim_pix *out_pix, slim_int *out_dir)
{
	if (!self->fVisited && self->fDirection == SLIM_DOWN){
		*out_pix = slim_pix_nil;
	}else{
		*out_pix = self->fPix;
		*out_dir = self->fDirection;
	}
}

void
TPtrTreeTraverse_SkipDescendants(TPtrTreeTraverse *self)
{
	SLIM_ASSERT(self->fDirection == SLIM_DOWN && self->fVisited);
	self->fDirection = SLIM_UP;
	self->fVisited = 0;
}

void
TPtrTreeTraverse_SkipSiblings(TPtrTreeTraverse *self, slim_pix in_parent)
{
	SLIM_ASSERT(self->fDirection == SLIM_UP && self->fVisited && in_parent);
	self->fDirection = SLIM_UP;
	self->fPix = in_parent;
	self->fVisited = 0;
}

/**** Traverse with Visit *****/

slim_bool
TPtrTreeTraverseVisit_Initialize(TPtrTreeTraverseVisit *self,  TPtrTree *in_tree, slim_pix in_pix, slim_int in_dir)
{
	TPtrTree_VerifyPix(in_tree, in_pix);
	
	self->fTree = in_tree;
	TPtrTreeTraverse_Initialize(&self->fTrav, in_pix, in_dir);
	return TPtrTree_BeginVisit(self->fTree, in_pix, &self->fVisit);
}

void
TPtrTreeTraverseVisit_Finalize(TPtrTreeTraverseVisit *self)
{
	TPtrTree_EndVisit(self->fTree, &self->fVisit);
	self->fTree = slim_nil;
}

slim_bool
TPtrTreeTraverseVisit_Visited(TPtrTreeTraverseVisit *self, slim_pix in_pix, slim_int in_dir)
{
	TPtrTree_VerifyPix(self->fTree, in_pix);
	
	return TPtrTreeTraverse_Visited(&self->fTrav, in_pix, in_dir);
}

slim_int
TPtrTreeTraverseVisit_Next(TPtrTreeTraverseVisit *self, slim_pix *out_pix, slim_int *out_dir, void **out_ptr)
{
	slim_int depth;

	depth = TPtrTreeTraverse_Next(&self->fTrav, self->fTree, out_pix, out_dir);
	*out_ptr = TPtrTree_VisitAt(self->fTree, *out_pix, &self->fVisit);
	TPtrTree_VerifyPix(self->fTree, *out_pix);
	return depth;
}

void
TPtrTreeTraverseVisit_LastVisited(TPtrTreeTraverseVisit *self, slim_pix *out_pix, slim_int *out_dir, void **out_ptr)
{
	TPtrTreeTraverse_LastVisited(&self->fTrav, out_pix, out_dir);
	*out_ptr = TPtrTree_VisitAt(self->fTree, *out_pix, &self->fVisit);
	TPtrTree_VerifyPix(self->fTree, *out_pix);
}

void
TPtrTreeTraverseVisit_SkipDescendants(TPtrTreeTraverseVisit *self)
{
	TPtrTreeTraverse_SkipDescendants(&self->fTrav);
}
void
TPtrTreeTraverseVisit_SkipSiblings(TPtrTreeTraverseVisit *self, slim_pix in_parent)
{
	TPtrTreeTraverse_SkipSiblings(&self->fTrav, in_parent);
}

#endif /* SLIM_CONFIG_POINTER_MEMNODE */
