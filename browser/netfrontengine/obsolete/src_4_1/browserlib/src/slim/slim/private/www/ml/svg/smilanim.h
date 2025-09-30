/*
	smilanim.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SMIL_ANIMATION_H_PRIVATE
#define SLIM_WWW_SMIL_ANIMATION_H_PRIVATE


#include <slim/libcore.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG


struct TSMILAnimationItem_ {
	slim_int fType;
	slim_int fAnimateType;
	slim_int fAdditive;
	slim_int fAccumulate;
	slim_int fCalcMode;
};
typedef struct TSMILAnimationItem_ TSMILAnimationItem;


enum {
	SLIM_SMIL_ANIMATION_TYPE_ANIMATE,
	SLIM_SMIL_ANIMATION_TYPE_SET,
	SLIM_SMIL_ANIMATION_TYPE_ANIMATECOLOR,
	SLIM_SMIL_ANIMATION_TYPE_ANIMATEMOTION,
	SLIM_SMIL_ANIMATION_TYPE_ANIMATETRANSFORM
};

#define TSMILAnimationItem_Type(self) ((self)->fType)
#define TSMILAnimationItem_SetType(self, in_type) ((self)->fType = (in_type))

enum {
	SLIM_SMIL_ANIMATION_TYPE_FROM_TO,
	SLIM_SMIL_ANIMATION_TYPE_FROM_BY,
	SLIM_SMIL_ANIMATION_TYPE_TO,
	SLIM_SMIL_ANIMATION_TYPE_BY,
	SLIM_SMIL_ANIMATION_TYPE_VALUES,
	SLIM_SMIL_ANIMATION_TYPES
};

#define TSMILAnimationItem_AnimateType(self) ((self)->fAnimateType)
#define TSMILAnimationItem_SetAnimateType(self, in_type) ((self)->fAnimateType = (in_type))

/* additive */
enum {
	SLIM_SMIL_ANIMATION_ADDITIVE_REPLACE = 0,
	SLIM_SMIL_ANIMATION_ADDITIVE_SUM
};

#define TSMILAnimationItem_Additive(self) ((self)->fAdditive)
#define TSMILAnimationItem_SetAdditive(self, in_type) ((self)->fAdditive = (in_type))

/* accumulate */
enum {
	SLIM_SMIL_ANIMATION_ACCUMULATE_NONE = 0,
	SLIM_SMIL_ANIMATION_ACCUMULATE_SUM
};

#define TSMILAnimationItem_Accumulate(self) ((self)->fAccumulate)
#define TSMILAnimationItem_SetAccumulate(self, in_type) ((self)->fAccumulate = (in_type))

/* calcMode */
enum {
	SLIM_SMIL_ANIMATION_CALCMODE_LINEAR = 0,
	SLIM_SMIL_ANIMATION_CALCMODE_DISCRETE,
	SLIM_SMIL_ANIMATION_CALCMODE_PACED,
	SLIM_SMIL_ANIMATION_CALCMODE_SPLINE
};

#define TSMILAnimationItem_CalcMode(self) ((self)->fCalcMode)
#define TSMILAnimationItem_SetCalcMode(self, in_type) ((self)->fCalcMode = (in_type))

slim_bool TSMILAnimationItem_SetTypeSS(TSMILAnimationItem* self, slim_char* in_s, slim_int in_len);
slim_bool TSMILAnimationItem_SetAdditiveSS(TSMILAnimationItem* self, slim_char* in_s, slim_int in_len);
slim_bool TSMILAnimationItem_SetAccumulateSS(TSMILAnimationItem* self, slim_char* in_s, slim_int in_len);
slim_bool TSMILAnimationItem_SetCalcModeSS(TSMILAnimationItem* self, slim_char* in_s, slim_int in_len);

#if 0
typedef TTree TSMILAnimationTree;
struct TSMILAnimation_ {
	TSMILAnimationTree fTree;
	TSMILTimingManager fTimingManager;
	slim_pix fAnimationItemList;
	slim_pix fActiveAnimationList;
};
typedef struct TSMILAnimation_ TSMILAnimation;

#define TSMILAnimation_TimingManager(self) (&(self)->fTimingManager)

#define TSMILAnimationTree_Initialize(self) (TTree_Initialize((self)))
#define TSMILAnimationTree_Finalize(self) (TTree_Finalize((self)))
#define TSMILAnimationTree_MakeEmpty(self) (TTree_MakeEmpty((self)))
#define TSMILAnimationTree_Root(self) (TTree_Root((self)))
#define TSMILAnimationTree_SetRoot(self, pix) (TTree_SetRoot((self), (pix)))
#define TSMILAnimationTree_ParentItem(self, pix) (TTree_Parent((self), (pix)))
#define TSMILAnimationTree_FirstChild(self, pix) (TTree_FirstChild((self), (pix)))
#define TSMILAnimationTree_LastChild(self, pix) (TTree_LastChild((self), (pix)))
#define TSMILAnimationTree_NextItem(self, pix) (TTree_Next((self), (pix)))
#define TSMILAnimationTree_PrevItem(self, pix) (TTree_Prev((self), (pix)))
#define TSMILAnimationTree_NewItem(self, size) (TTree_ZeroNewItem((self), (size)))
#define TSMILAnimationTree_ZeroNewItem(self, size) (TTree_ZeroNewItem((self), (size)))
#define TSMILAnimationTree_RemoveItem(self, pix) (TTree_Remove((self), (pix)))
#define TSMILAnimationTree_LockItem(self, pix) (TTree_LockItem((self), (pix)))
#define TSMILAnimationTree_UnlockItem(self, pix) (TTree_UnlockItem((self), (pix)))
#define TSMILAnimationTree_LocateItem(self, pix) (TTree_LocateItem((self), (pix)))
#define TSMILAnimationTree_UnlocateItem(self, pix) (TTree_UnlocateItem((self), (pix)))
#define TSMILAnimationTree_ChainChildLast(self, parent, pix) (TTree_ChainChildLast((self), (parent), (pix)))
#define TSMILAnimationTree_ChainChildAfter(self, parent, after, pix) (TTree_ChainChildAfter((self), (parent), (after), (pix)))
#define TSMILAnimationTree_ChainChildBefore(self, parent, before, pix) (TTree_ChainChildBefore((self), (parent), (before), (pix)))
#define TSMILAnimationTree_UnchainItem(self, pix) (TTree_Unchain((self), (pix)))


#define TSMILAnimation_ParentItem(self, pix) (TTree_Parent(&(self)->fTree, (pix)))
#define TSMILAnimation_FirstChild(self, pix) (TTree_FirstChild(&(self)->fTree, (pix)))
#define TSMILAnimation_LastChild(self, pix) (TTree_LastChild(&(self)->fTree, (pix)))
#define TSMILAnimation_NextItem(self, pix) (TTree_Next(&(self)->fTree, (pix)))
#define TSMILAnimation_PrevItem(self, pix) (TTree_Prev(&(self)->fTree, (pix)))
#define TSMILAnimation_NewItem(self, size) (TTree_ZeroNewItem(&(self)->fTree, (size)))
#define TSMILAnimation_ZeroNewItem(self, size) (TTree_ZeroNewItem(&(self)->fTree, (size)))
#define TSMILAnimation_RemoveItem(self, pix) (TTree_Remove(&(self)->fTree, (pix)))
#define TSMILAnimation_LockItem(self, pix) (TTree_LockItem(&(self)->fTree, (pix)))
#define TSMILAnimation_UnlockItem(self, pix) (TTree_UnlockItem(&(self)->fTree, (pix)))
#define TSMILAnimation_LocateItem(self, pix) (TTree_LocateItem(&(self)->fTree, (pix)))
#define TSMILAnimation_UnlocateItem(self, pix) (TTree_UnlocateItem(&(self)->fTree, (pix)))
#define TSMILAnimation_ChainChildLast(self, parent, pix) (TTree_ChainChildLast(&(self)->fTree, (parent), (pix)))
#define TSMILAnimation_ChainChildAfter(self, parent, after, pix) (TTree_ChainChildAfter(&(self)->fTree, (parent), (after), (pix)))
#define TSMILAnimation_ChainChildBefore(self, parent, before, pix) (TTree_ChainChildBefore(&(self)->fTree, (parent), (before), (pix)))
#define TSMILAnimation_UnchainItem(self, pix) (TTree_Unchain(&(self)->fTree, (pix)))

#endif



#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif /* SLIM_WWW_SMIL_ANIMATION_H_PRIVATE */
