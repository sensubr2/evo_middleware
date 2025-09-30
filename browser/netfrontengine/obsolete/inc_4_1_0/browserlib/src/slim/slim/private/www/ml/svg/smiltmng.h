/*
	smiltmng.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#ifndef SLIM_WWW_SMIL_TIMING_H_PRIVATE
#define SLIM_WWW_SMIL_TIMING_H_PRIVATE


#include <slim/libcore.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

enum {
	SLIM_TIMING_E_OVERFLOW   = SLIM_E_enum_tail -1,
	SLIM_TIMING_E_enum_tail  = SLIM_E_enum_tail -2
};


#define SLIM_SMIL_TIMING_PROG_MAX 0xffff

typedef struct TSMILTimingItem_ TSMILTimingItem;


/*
 * TSMILTimingCondition
 */
#define TIMING_CONDITION_MEMBER_COMMON \
	slim_int fType;				/* SLIM_SMIL_TIMING_CONDITION_* */ \
	slim_pix fTimer; \
	slim_bool fIsResolved; \
	slim_int fResolvedTime; \
	slim_int fLastMatchedTime;	/* for cycle detection */

struct TSMILTimingCondition_Object_ {
	TIMING_CONDITION_MEMBER_COMMON
};
typedef struct TSMILTimingCondition_Object_ TSMILTimingCondition_Object;

struct TSMILTimingCondition_Offset_ {
	TIMING_CONDITION_MEMBER_COMMON
	slim_int fOffset;
};
typedef struct TSMILTimingCondition_Offset_ TSMILTimingCondition_Offset;

struct TSMILTimingCondition_Syncbase_ {
	TIMING_CONDITION_MEMBER_COMMON
	slim_offlen fTarget;
	slim_int fRefTypeID;
	slim_int fOffset;
};
typedef struct TSMILTimingCondition_Syncbase_ TSMILTimingCondition_Syncbase;

struct TSMILTimingCondition_Event_ {
	TIMING_CONDITION_MEMBER_COMMON
	slim_offlen fTarget;
	slim_int fRefTypeID;
	slim_int fOffset;
};
typedef struct TSMILTimingCondition_Event_ TSMILTimingCondition_Event;

struct TSMILTimingCondition_Repeat_ {
	TIMING_CONDITION_MEMBER_COMMON
	slim_offlen fTarget;
	slim_int fIteration;
	slim_int fOffset;
};
typedef struct TSMILTimingCondition_Repeat_ TSMILTimingCondition_Repeat;

struct TSMILTimingCondition_Accesskey_ {
	TIMING_CONDITION_MEMBER_COMMON
	slim_offlen fTarget;
	slim_char fChar;
	slim_int fOffset;       /* for SMIL 2.0 compliant */
};
typedef struct TSMILTimingCondition_Accesskey_ TSMILTimingCondition_Accesskey;

struct TSMILTimingCondition_WallclockSync_ {
	TIMING_CONDITION_MEMBER_COMMON
	/* not supported yet */
};
typedef struct TSMILTimingCondition_WallclockSync_ TSMILTimingCondition_WallclockSync;

union TSMILTimingCondition_ {
	TSMILTimingCondition_Object uObject;
	TSMILTimingCondition_Offset uOffset;
	TSMILTimingCondition_Syncbase uSyncbase;
	TSMILTimingCondition_Event uEvent;
	TSMILTimingCondition_Repeat uRepeat;
	TSMILTimingCondition_Accesskey uAccesskey;
	TSMILTimingCondition_WallclockSync uWallclockSync;
};
typedef union TSMILTimingCondition_ TSMILTimingCondition;

/* type */
enum {
	SLIM_SMIL_TIMING_CONDITION_INDEFINITE,
	SLIM_SMIL_TIMING_CONDITION_EVENT,
	SLIM_SMIL_TIMING_CONDITION_ACCESSKEY,
	SLIM_SMIL_TIMING_CONDITION_OFFSET,
	SLIM_SMIL_TIMING_CONDITION_SYNCBASE,
	SLIM_SMIL_TIMING_CONDITION_REPEAT,
	SLIM_SMIL_TIMING_CONDITION_WALLCLOCK     /* not supported yet */
};

/* reference type */
enum {
	SLIM_SMIL_TIMING_REF_TYPE_UNKNOWN = 0,
	SLIM_SMIL_TIMING_REF_TYPE_BEGIN,
	SLIM_SMIL_TIMING_REF_TYPE_END,
	SLIM_SMIL_TIMING_REF_TYPE_REPEAT,
	SLIM_SMIL_TIMING_REF_TYPE_ACCESSKEY,

	SLIM_SMIL_TIMING_REF_TYPE_BEGINEVENT,
	SLIM_SMIL_TIMING_REF_TYPE_ENDEVENT,
	SLIM_SMIL_TIMING_REF_TYPE_ACTIVATEEVENT,
	SLIM_SMIL_TIMING_REF_TYPE_FOCUSINEVENT,
	SLIM_SMIL_TIMING_REF_TYPE_FOCUSOUTEVENT,
	SLIM_SMIL_TIMING_REF_TYPE_KEYDOWNEVENT,
	SLIM_SMIL_TIMING_REF_TYPE_KEYUPEVENT,
	SLIM_SMIL_TIMING_REF_TYPES
};


#define TSMILTimingCondition_Type(self)  (((TSMILTimingCondition_Object *)(self))->fType)
#define TSMILTimingCondition_IsResolved(self) (((TSMILTimingCondition_Object *)(self))->fIsResolved)
#define TSMILTimingCondition_SetUnresolved(self) (((TSMILTimingCondition_Object *)(self))->fIsResolved = slim_false, TSMILTimingCondition_SetResolvedTime((self), SLIM_INT_MAX))
#define TSMILTimingCondition_ResolvedTime(self) (((TSMILTimingCondition_Object *)(self))->fResolvedTime)
#define TSMILTimingCondition_SetResolvedTime(self, in_time) ((((TSMILTimingCondition_Object *)(self))->fResolvedTime = (in_time)), (((TSMILTimingCondition_Object *)(self))->fIsResolved = slim_true))

#define TSMILTimingCondition_IsIndefinite(self) (TSMILTimingCondition_Type((self)) == SLIM_SMIL_TIMING_CONDITION_INDEFINITE)
#define TSMILTimingCondition_IsEvent(self) (TSMILTimingCondition_Type((self)) == SLIM_SMIL_TIMING_CONDITION_EVENT)
#define TSMILTimingCondition_IsAccesskey(self) (TSMILTimingCondition_Type((self)) == SLIM_SMIL_TIMING_CONDITION_ACCESSKEY)
#define TSMILTimingCondition_IsOffset(self) (TSMILTimingCondition_Type((self)) == SLIM_SMIL_TIMING_CONDITION_OFFSET)
#define TSMILTimingCondition_IsSyncbase(self) (TSMILTimingCondition_Type((self)) == SLIM_SMIL_TIMING_CONDITION_SYNCBASE)
#define TSMILTimingCondition_IsRepeat(self) (TSMILTimingCondition_Type((self)) == SLIM_SMIL_TIMING_CONDITION_REPEAT)
#define TSMILTimingCondition_IsWallClock(self) (TSMILTimingCondition_Type((self)) == SLIM_SMIL_TIMING_CONDITION_WALLCLOCK)

#define TSMILTimingCondition_SetType(self, in_type)  ((self)->uObject.fType = in_type)
#define TSMILTimingCondition_TimerPix(self) (((TSMILTimingCondition_Object *)(self))->fTimer)
#define TSMILTimingCondition_SetTimerPix(self, in_pix) (((TSMILTimingCondition_Object *)(self))->fTimer = (in_pix))
#define TSMILTimingCondition_SetOffset(self, in_offset) (TSMILTimingCondition_SetType(self, SLIM_SMIL_TIMING_CONDITION_OFFSET), (self)->uOffset.fOffset = in_offset)
void TSMILTimingCondition_SetSyncbase(TSMILTimingCondition *self, slim_offlen *in_id, slim_int in_action, slim_int in_offset);
void TSMILTimingCondition_SetEvent(TSMILTimingCondition *self, slim_offlen *in_id, slim_int in_event, slim_int in_offset);
void TSMILTimingCondition_SetRepeat(TSMILTimingCondition *self, slim_offlen *in_id, slim_int in_iteration, slim_int in_offset);
void TSMILTimingCondition_SetAccesskey(TSMILTimingCondition *self, slim_offlen *in_target, slim_char in_char, slim_int in_offset);
#define TSMILTimingCondition_SetIndefinite(self) (TSMILTimingCondition_SetType((self), SLIM_SMIL_TIMING_CONDITION_INDEFINITE))

slim_bool TSMILTimingCondition_SetOfflen(TSMILTimingCondition *self, slim_int in_off, slim_int in_len, slim_char *in_contstr);
slim_bool TSMILTimingCondition_IsEqual(TSMILTimingCondition *self, TSMILTimingCondition *in_comp);


/*
 *  TSMILTimingDurValue
 */
enum {
	SLIM_SMIL_TIMING_DUR_VALUE_IMPLICIT = 0,     /* means not specified */
	SLIM_SMIL_TIMING_DUR_VALUE_DEFINED,
	SLIM_SMIL_TIMING_DUR_VALUE_INDEFINITE,
	SLIM_SMIL_TIMING_DUR_VALUE_MEDIA
};

struct TSMILTimingDurValue_ {
	slim_int fType;		/* SLIM_SMIL_TIMING_DUR_VALUE_* */
	slim_int fLength;
};
typedef struct TSMILTimingDurValue_ TSMILTimingDurValue;

#define TSMILTimingDurValue_Type(self) ((self)->fType)
#define TSMILTimingDurValue_IsImplicit(self) ((self)->fType == SLIM_SMIL_TIMING_DUR_VALUE_IMPLICIT)
#define TSMILTimingDurValue_IsDefined(self) ((self)->fType == SLIM_SMIL_TIMING_DUR_VALUE_DEFINED)
#define TSMILTimingDurValue_Length(self) ((self)->fLength)
#define TSMILTimingDurValue_IsIndefinite(self) ((self)->fType == SLIM_SMIL_TIMING_DUR_VALUE_INDEFINITE)
#define TSMILTimingDurValue_SetImplicit(self) (((self)->fType = SLIM_SMIL_TIMING_DUR_VALUE_IMPLICIT), ((self)->fLength = 0))
#define TSMILTimingDurValue_SetLength(self, in_len) (((self)->fType = SLIM_SMIL_TIMING_DUR_VALUE_DEFINED), ((self)->fLength = (in_len)))
#define TSMILTimingDurValue_SetIndefinite(self) (((self)->fType = SLIM_SMIL_TIMING_DUR_VALUE_INDEFINITE), ((self)->fLength = SLIM_INT_MAX))


/*
 * TSMILTimingCountValue
 */
enum {
	SLIM_SMIL_TIMING_COUNT_VALUE_IMPLICIT = 0,     /* means not specified */
	SLIM_SMIL_TIMING_COUNT_VALUE_DEFINED,
	SLIM_SMIL_TIMING_COUNT_VALUE_INDEFINITE
};

struct TSMILTimingCountValue_ {
	slim_int fType;					/* SLIM_SMIL_TIMING_COUNT_VALUE_* */
	slim_fixed_point fIteration;
};
typedef struct TSMILTimingCountValue_ TSMILTimingCountValue;

#define TSMILTimingCountValue_Type(self) ((self)->fType)
#define TSMILTimingCountValue_IsImplicit(self) ((self)->fType == SLIM_SMIL_TIMING_COUNT_VALUE_IMPLICIT)
#define TSMILTimingCountValue_IsDefined(self) ((self)->fType == SLIM_SMIL_TIMING_COUNT_VALUE_DEFINED)
#define TSMILTimingCountValue_Iteration(self) ((self)->fIteration)
#define TSMILTimingCountValue_IsIndefinite(self) ((self)->fType == SLIM_SMIL_TIMING_COUNT_VALUE_INDEFINITE)
#define TSMILTimingCountValue_SetImplicit(self) (((self)->fType = SLIM_SMIL_TIMING_COUNT_VALUE_IMPLICIT), (self)->fIteration = 0)
#define TSMILTimingCountValue_SetIteration(self, in_iteration) (((self)->fType = SLIM_SMIL_TIMING_COUNT_VALUE_DEFINED), (self)->fIteration = (in_iteration))
#define TSMILTimingCountValue_SetIndefinite(self) (((self)->fType = SLIM_SMIL_TIMING_COUNT_VALUE_INDEFINITE), (self)->fIteration = SLIM_INT_MAX)




/*
 * TSMILTimingValueDB
 */
struct TSMILTimingHashItem_ {
	slim_pix fNext;
	slim_offlen fTarget;
};
typedef struct TSMILTimingHashItem_ TSMILTimingHashItem;


struct TSMILEventListener_ {
	slim_pix fRecieverItem;
	slim_pix fRecieverCondition;
	slim_int fRefTypeID; /* begin, end, beginEvent, endEvent, ... */
	slim_int fIteration; /* repeat */
	slim_int fOffset;
};
typedef struct TSMILEventListener_ TSMILEventListener;

struct TSMILEventListener_Accesskey_ {
	TSMILEventListener fBase;
	slim_char fTargetChar;
};
typedef struct TSMILEventListener_Accesskey_ TSMILEventListener_Accesskey;

typedef struct TSMILTimingManager_ TSMILTimingManager;

#define SLIM_SMIL_TIMING_VALUE_DB_TABLE_SIZE 32
typedef TTree TSMILTimingValueTree;
struct TSMILTimingValueDB_ {
	THash fHash;
	TSMILTimingValueTree fTree;
	slim_opaque fHashTable[SLIM_SMIL_TIMING_VALUE_DB_TABLE_SIZE];
	TSMILTimingManager *fTimingManager;
};
typedef struct TSMILTimingValueDB_ TSMILTimingValueDB;

#define TSMILTimingValueDB_TimingManager(self) ((self)->fTimingManager)
#define TSMILTimingValueDB_LockContentString(self, in_off) (TSMILTimingManager_LockContentString(TSMILTimingValueDB_TimingManager((self)), (in_off)))
#define TSMILTimingValueDB_UnlockContentString(self) (TSMILTimingManager_UnlockContentString(TSMILTimingValueDB_TimingManager((self))))
#define TSMILTimingValueDB_SetRoot(self, pix) (TTree_SetRoot(&(self)->fTree, (pix)))
#define TSMILTimingValueDB_ParentItem(self, pix) (TTree_Parent(&(self)->fTree, (pix)))
#define TSMILTimingValueDB_FirstChild(self, pix) (TTree_FirstChild(&(self)->fTree, (pix)))
#define TSMILTimingValueDB_LastChild(self, pix) (TTree_LastChild(&(self)->fTree, (pix)))
#define TSMILTimingValueDB_NextItem(self, pix) (TTree_Next(&(self)->fTree, (pix)))
#define TSMILTimingValueDB_PrevItem(self, pix) (TTree_Prev(&(self)->fTree, (pix)))
#define TSMILTimingValueDB_NewItem(self, size) (TTree_ZeroNewItem(&(self)->fTree, (size)))
#define TSMILTimingValueDB_ZeroNewItem(self, size) (TTree_ZeroNewItem(&(self)->fTree, (size)))
#define TSMILTimingValueDB_RemoveItem(self, pix) (TTree_Remove(&(self)->fTree, (pix)))
#define TSMILTimingValueDB_LockItem(self, pix) (TTree_LockItem(&(self)->fTree, (pix)))
#define TSMILTimingValueDB_UnlockItem(self, pix) (TTree_UnlockItem(&(self)->fTree, (pix)))
#define TSMILTimingValueDB_LocateItem(self, pix) (TTree_LocateItem(&(self)->fTree, (pix)))
#define TSMILTimingValueDB_UnlocateItem(self, pix) (TTree_UnlocateItem(&(self)->fTree, (pix)))
#define TSMILTimingValueDB_ChainChildLast(self, parent, pix) (TTree_ChainChildLast(&(self)->fTree, (parent), (pix)))
#define TSMILTimingValueDB_ChainChildAfter(self, parent, after, pix) (TTree_ChainChildAfter(&(self)->fTree, (parent), (after), (pix)))
#define TSMILTimingValueDB_ChainChildBefore(self, parent, before, pix) (TTree_ChainChildBefore(&(self)->fTree, (parent), (before), (pix)))
#define TSMILTimingValueDB_UnchainItem(self, pix) (TTree_Unchain(&(self)->fTree, (pix)))
#define TSMILTimingValueDB_Find(self, in_ss, out_hash) ((slim_pix)THash_Find1(&(self)->fHash, (slim_opaque)(in_ss), (out_hash)))
#define TSMILTimingValueDB_Insert(self, in_pix, in_locked, in_hash) (THash_Insert1(&(self)->fHash, (slim_opaque)(in_pix), (void*)(in_locked), (in_hash)))
#define TSMILTimingValueDB_ChainValueItem(self, in_parent, in_pix) (TTree_ChainChildLast(&(self)->fTree, (in_parent), (in_pix)))


#define TSMILTimingValueTree_Initialize(self) (TTree_Initialize((self)))
#define TSMILTimingValueTree_Finalize(self) (TTree_Finalize((self)))
#define TSMILTimingValueTree_MakeEmpty(self) (TTree_MakeEmpty((self)))
#define TSMILTimingValueTree_Root(self) (TTree_Root((self)))
#define TSMILTimingValueTree_SetRoot(self, pix) (TTree_SetRoot((self), (pix)))
#define TSMILTimingValueTree_ParentItem(self, pix) (TTree_Parent((self), (pix)))
#define TSMILTimingValueTree_FirstChild(self, pix) (TTree_FirstChild((self), (pix)))
#define TSMILTimingValueTree_LastChild(self, pix) (TTree_LastChild((self), (pix)))
#define TSMILTimingValueTree_NextItem(self, pix) (TTree_Next((self), (pix)))
#define TSMILTimingValueTree_PrevItem(self, pix) (TTree_Prev((self), (pix)))
#define TSMILTimingValueTree_NewItem(self, size) (TTree_ZeroNewItem((self), (size)))
#define TSMILTimingValueTree_ZeroNewItem(self, size) (TTree_ZeroNewItem((self), (size)))
#define TSMILTimingValueTree_RemoveItem(self, pix) (TTree_Remove((self), (pix)))
#define TSMILTimingValueTree_LockItem(self, pix) (TTree_LockItem((self), (pix)))
#define TSMILTimingValueTree_UnlockItem(self, pix) (TTree_UnlockItem((self), (pix)))
#define TSMILTimingValueTree_LocateItem(self, pix) (TTree_LocateItem((self), (pix)))
#define TSMILTimingValueTree_UnlocateItem(self, pix) (TTree_UnlocateItem((self), (pix)))
#define TSMILTimingValueTree_ChainChildLast(self, parent,pix) (TTree_ChainChildLast((self), (parent), (pix)))
#define TSMILTimingValueTree_ChainChildAfter(self, parent, after, pix) (TTree_ChainChildAfter((self), (parent), (after), (pix)))
#define TSMILTimingValueTree_ChainChildBefore(self, parent, before, pix) (TTree_ChainChildBefore((self), (parent), (before), (pix)))
#define TSMILTimingValueTree_UnchainItem(self, pix) (TTree_Unchain((self), (pix)))



/*
 * TSMILTimingManager
 */
typedef TTree TSMILTimingTree;
struct TSMILTimingManager_ {
	TSMILTimingTree fTree;
	TSMILTimingValueDB fTimingValueDB;
	slim_vhandle fContentString;        /* given by host language */
	slim_pix fTimingItemList;

	slim_pix fTimerList;
	slim_pix fNextTimer;

	slim_pix fActivatedItemList;
};


#define TSMILTimingTree_Initialize(self) (TTree_Initialize((self)))
#define TSMILTimingTree_Finalize(self) (TTree_Finalize((self)))
#define TSMILTimingTree_MakeEmpty(self) (TTree_MakeEmpty((self)))
#define TSMILTimingTree_Root(self) (TTree_Root((self)))
#define TSMILTimingTree_SetRoot(self, pix) (TTree_SetRoot((self), (pix)))
#define TSMILTimingTree_ParentItem(self, pix) (TTree_Parent((self), (pix)))
#define TSMILTimingTree_FirstChild(self, pix) (TTree_FirstChild((self), (pix)))
#define TSMILTimingTree_LastChild(self, pix) (TTree_LastChild((self), (pix)))
#define TSMILTimingTree_NextItem(self, pix) (TTree_Next((self), (pix)))
#define TSMILTimingTree_PrevItem(self, pix) (TTree_Prev((self), (pix)))
#define TSMILTimingTree_NewItem(self, size) (TTree_ZeroNewItem((self), (size)))
#define TSMILTimingTree_ZeroNewItem(self, size) (TTree_ZeroNewItem((self), (size)))
#define TSMILTimingTree_RemoveItem(self, pix) (TTree_Remove((self), (pix)))
#define TSMILTimingTree_LockItem(self, pix) (TTree_LockItem((self), (pix)))
#define TSMILTimingTree_UnlockItem(self, pix) (TTree_UnlockItem((self), (pix)))
#define TSMILTimingTree_LocateItem(self, pix) (TTree_LocateItem((self), (pix)))
#define TSMILTimingTree_UnlocateItem(self, pix) (TTree_UnlocateItem((self), (pix)))
#define TSMILTimingTree_ChainChildLast(self, parent, pix) (TTree_ChainChildLast((self), (parent), (pix)))
#define TSMILTimingTree_ChainChildAfter(self, parent, after, pix) (TTree_ChainChildAfter((self), (parent), (after), (pix)))
#define TSMILTimingTree_ChainChildBefore(self, parent, before, pix) (TTree_ChainChildBefore((self), (parent), (before), (pix)))
#define TSMILTimingTree_UnchainItem(self, pix) (TTree_Unchain((self), (pix)))

#define TSMILTimingManager_LockContentString(self, in_off) ((slim_char *)slim_vhandle_lock((self)->fContentString) + (in_off))
#define TSMILTimingManager_UnlockContentString(self) (slim_vhandle_unlock((self)->fContentString))

#define TSMILTimingManager_ParentItem(self, pix) (TTree_Parent(&(self)->fTree, (pix)))
#define TSMILTimingManager_FirstChild(self, pix) (TTree_FirstChild(&(self)->fTree, (pix)))
#define TSMILTimingManager_LastChild(self, pix) (TTree_LastChild(&(self)->fTree, (pix)))
#define TSMILTimingManager_NextItem(self, pix) (TTree_Next(&(self)->fTree, (pix)))
#define TSMILTimingManager_PrevItem(self, pix) (TTree_Prev(&(self)->fTree, (pix)))
#define TSMILTimingManager_NewItem(self, size) (TTree_ZeroNewItem(&(self)->fTree, (size)))
#define TSMILTimingManager_ZeroNewItem(self, size) (TTree_ZeroNewItem(&(self)->fTree, (size)))
#define TSMILTimingManager_RemoveItem(self, pix) (TTree_Remove(&(self)->fTree, (pix)))
#define TSMILTimingManager_LockItem(self, pix) (TTree_LockItem(&(self)->fTree, (pix)))
#define TSMILTimingManager_UnlockItem(self, pix) (TTree_UnlockItem(&(self)->fTree, (pix)))
#define TSMILTimingManager_LocateItem(self, pix) (TTree_LocateItem(&(self)->fTree, (pix)))
#define TSMILTimingManager_UnlocateItem(self, pix) (TTree_UnlocateItem(&(self)->fTree, (pix)))
#define TSMILTimingManager_ChainChildLast(self, parent, pix) (TTree_ChainChildLast(&(self)->fTree, (parent), (pix)))
#define TSMILTimingManager_ChainChildAfter(self, parent, after, pix) (TTree_ChainChildAfter(&(self)->fTree, (parent), (after), (pix)))
#define TSMILTimingManager_ChainChildBefore(self, parent, before, pix) (TTree_ChainChildBefore(&(self)->fTree, (parent), (before), (pix)))
#define TSMILTimingManager_UnchainItem(self, pix) (TTree_Unchain(&(self)->fTree, (pix)))
#define TSMILTimingManager_TimingValueDB(self) (&(self)->fTimingValueDB)

/* API */
slim_bool TSMILTimingManager_Initialize(TSMILTimingManager *self, slim_vhandle in_contstr);
void TSMILTimingManager_Finalize(TSMILTimingManager *self);
void TSMILTimingManager_Reset(TSMILTimingManager *self);
slim_int TSMILTimingManager_Update(TSMILTimingManager *self, slim_int in_doc_time);
slim_pix TSMILTimingManager_NewTimingItem(TSMILTimingManager *self);
slim_bool TSMILTimingManager_AddBeginCondition(TSMILTimingManager *self, TSMILTimingItem *in_item, TSMILTimingCondition *in_cond);
slim_bool TSMILTimingManager_AddEndCondition(TSMILTimingManager *self, TSMILTimingItem *in_item, TSMILTimingCondition *in_cond);
slim_bool TSMILTimingManager_RegisterTimingItem(TSMILTimingManager *self, slim_pix in_item_pix);
#define TSMILTimingManager_ActivatedItemList(self) ((self)->fActivatedItemList)
slim_bool TSMILTimingManager_NotifyEvent(TSMILTimingManager *self, slim_pix in_target_pix, slim_int in_ref_type, slim_int in_time);
slim_bool TSMILTimingManager_NotifyEventBySS(TSMILTimingManager *self, slim_char *in_s, slim_int in_len, slim_int in_ref_type, slim_int in_time);
slim_int TSMILTimingManager_NotifyAccesskey(TSMILTimingManager *self, slim_char in_char, slim_int in_time);
slim_pix TSMILTimingManager_FirstActiveEntry(TSMILTimingManager *self);
slim_pix TSMILTimingManager_NextActiveEntry(TSMILTimingManager *self, slim_pix in_entry_pix);
slim_pix TSMILTimingManager_PeekActiveItemPix(TSMILTimingManager *self, slim_pix in_entry_pix);
slim_pix TSMILTimingManager_FindItemByID(TSMILTimingManager *self, slim_char *in_s, slim_int in_len);
slim_int TSMILTimingManager_ActivateItemByID(TSMILTimingManager* self, slim_char *in_s, slim_int in_len, slim_int in_time);
slim_int TSMILTimingManager_DeactivateItemByID(TSMILTimingManager* self, slim_char *in_s, slim_int in_len, slim_int in_time);
slim_int TSMILTimingManager_ActivateItemByPix(TSMILTimingManager* self, slim_pix in_pix, slim_int in_time);
slim_int TSMILTimingManager_DeactivateItemByPix(TSMILTimingManager* self, slim_pix in_pix, slim_int in_time);
slim_bool TSMILTimingManager_HasNextTimer(TSMILTimingManager *self);
/*
 * TSMILTimingItem
 */
struct TSMILTimingItem_ {
	slim_offlen fID;
	slim_pix fBeginValueList;
	slim_pix fEndValueList;
	TSMILTimingDurValue fDur;
	TSMILTimingCountValue fRepeatCount;
	TSMILTimingDurValue fRepeatDur;
	TSMILTimingDurValue fMin;
	TSMILTimingDurValue fMax;
	slim_int fFill;						/* SLIM_SMIL_TIMING_FILL_* */
	slim_int fRestart;					/* SLIM_SMIL_TIMING_RESTART_* */

	slim_opaque fUserData;

	slim_int fState;					/* SLIM_SMIL_TIMING_STATE_* */
	slim_int fFillState;				/* SLIM_SMIL_TIMING_FILL_STATE_* */
	slim_int fTransFlag;				/* SLIM_SMIL_TIMING_FLAG_TRANS_* */
	slim_int fBaseTime;
	slim_int fBegunTime;				/* time of last begin */
	slim_int fEndedTime;				/* time of last end */

	slim_pix fDurTimerPix;
	slim_pix fRepeatDurTimerPix;
	slim_pix fMinTimerPix;				/* not used yet */
	slim_pix fMaxTimerPix;				/* not used yet */
	slim_fixed_point fRestRepeatCounts;
	slim_pix fPartialDurTimerPix;		/* for only last repeat */

	slim_pix fFirstEndCondition;		/* nearest offset end */

	slim_int fCurrentRepeat;            /* 0 .. n */
	slim_int fCurrentDurProgress;       /* 0 .. SLIM_SMIL_TIMING_PROG_MAX */

	slim_pix fActiveListEntry;
};

/* state */
enum {
	SLIM_SMIL_TIMING_STATE_STARTUP = 0,
	SLIM_SMIL_TIMING_STATE_WAITINGBEGIN,
	SLIM_SMIL_TIMING_STATE_ACTIVE,
	SLIM_SMIL_TIMING_STATE_POSTACTIVE,
	SLIM_SMIL_TIMING_STATE_ERROR
};

#define TSMILTimingItem_State(self) ((self)->fState)
#define TSMILTimingItem_IsStateStartup(self) ((self)->fState == SLIM_SMIL_TIMING_STATE_STARTUP)
#define TSMILTimingItem_IsStateWaitingBegin(self) ((self)->fState == SLIM_SMIL_TIMING_STATE_WAITINGBEGIN)
#define TSMILTimingItem_IsStateActive(self) ((self)->fState == SLIM_SMIL_TIMING_STATE_ACTIVE)
#define TSMILTimingItem_IsStateEndOfInterval(self) ((self)->fState == SLIM_SMIL_TIMING_STATE_ENDOFINTERVAL)
#define TSMILTimingItem_IsStatePostActive(self) ((self)->fState == SLIM_SMIL_TIMING_STATE_POSTACTIVE)
#define TSMILTimingItem_IsStateError(self) ((self)->fState == SLIM_SMIL_TIMING_STATE_ERROR)
#define TSMILTimingItem_SetStateStartup(self) ((self)->fState = SLIM_SMIL_TIMING_STATE_STARTUP)
#define TSMILTimingItem_SetStateWaitingBegin(self) ((self)->fState = SLIM_SMIL_TIMING_STATE_WAITINGBEGIN)
#define TSMILTimingItem_SetStateActive(self) ((self)->fState = SLIM_SMIL_TIMING_STATE_ACTIVE)
#define TSMILTimingItem_SetStateEndOfInterval(self) ((self)->fState = SLIM_SMIL_TIMING_STATE_ENDOFINTERVAL)
#define TSMILTimingItem_SetStatePostActive(self) ((self)->fState = SLIM_SMIL_TIMING_STATE_POSTACTIVE)
#define TSMILTimingItem_SetStateError(self) ((self)->fState = SLIM_SMIL_TIMING_STATE_ERROR)

/* fill state */
enum {
	SLIM_SMIL_TIMING_FILL_STATE_UNDEFINED = 0,
	SLIM_SMIL_TIMING_FILL_STATE_REMOVED,
	SLIM_SMIL_TIMING_FILL_STATE_FROZEN
};

#define TSMILTimingItem_FillState(self) ((self)->fFillState)
#define TSMILTimingItem_SetFillState(self, in_state) ((self)->fFillState = (in_state))
#define TSMILTimingItem_IsFillStateUndefined(self) ((self)->fFillState == SLIM_SMIL_TIMING_FILL_STATE_UNDEFINED)
#define TSMILTimingItem_IsFillStateRemoved(self) ((self)->fFillState == SLIM_SMIL_TIMING_FILL_STATE_REMOVED)
#define TSMILTimingItem_IsFillStateFrozen(self) ((self)->fFillState == SLIM_SMIL_TIMING_FILL_STATE_FROZEN)


/* flag */
#define SLIM_SMIL_TIMING_FLAG_TRANS_ACTIVATED     0x00000001
#define SLIM_SMIL_TIMING_FLAG_TRANS_DEACTIVATED   0x00000002
#define SLIM_SMIL_TIMING_FLAG_TRANS_REPEATED      0x00000004
#define SLIM_SMIL_TIMING_FLAG_TRANS_MASK \
    (SLIM_SMIL_TIMING_FLAG_TRANS_ACTIVATED | SLIM_SMIL_TIMING_FLAG_TRANS_DEACTIVATED | SLIM_SMIL_TIMING_FLAG_TRANS_REPEATED)

#define TSMILTimingItem_TransFlag(self) ((self)->fTransFlag)
#define TSMILTimingItem_SetTransFlag(self, in_flag) ((self)->fTransFlag |= (in_flag))
#define TSMILTimingItem_ClearTransFlag(self, in_flag) ((self)->fTransFlag &= ~(in_flag))



#define TSMILTimingItem_ID(self) (&(self)->fID)
#define TSMILTimingItem_SetID(self, in_id) (((self)->fID.off = (in_id)->off), ((self)->fID.len = (in_id)->len))

#define TSMILTimingItem_BeginValueList(self) ((self)->fBeginValueList)
#define TSMILTimingItem_EndValueList(self) ((self)->fEndValueList)

#define TSMILTimingItem_Dur(self) (&(self)->fDur)
#define TSMILTimingItem_RepeatCount(self) (&(self)->fRepeatCount)
#define TSMILTimingItem_RepeatDur(self) (&(self)->fRepeatDur)
#define TSMILTimingItem_Min(self) (&(self)->fMin)
#define TSMILTimingItem_Max(self) (&(self)->fMax)

/* fill */
enum {
	SLIM_SMIL_TIMING_FILL_REMOVE = 0,
	SLIM_SMIL_TIMING_FILL_FREEZE
};

#define TSMILTimingItem_Fill(self) ((self)->fFill)
#define TSMILTimingItem_SetFill(self, in_val) ((self)->fFill = (in_val))

/* restart */
enum {
	SLIM_SMIL_TIMING_RESTART_ALWAYS = 0,
	SLIM_SMIL_TIMING_RESTART_WHENNOTACTIVE,
	SLIM_SMIL_TIMING_RESTART_NEVER
};

#define TSMILTimingItem_Restart(self) ((self)->fRestart)
#define TSMILTimingItem_SetRestart(self, in_val) ((self)->fRestart = (in_val))


/* dur */
#define TSMILTimingItem_IsDurImplicit(self) TSMILTimingDurValue_IsImplicit(TSMILTimingItem_Dur((self)))
#define TSMILTimingItem_IsDurDefined(self) TSMILTimingDurValue_IsDefined(TSMILTimingItem_Dur((self)))
#define TSMILTimingItem_DurLength(self) (TSMILTimingDurValue_Length(TSMILTimingItem_Dur((self))))
#define TSMILTimingItem_IsDurIndefinite(self) TSMILTimingDurValue_IsIndefinite(TSMILTimingItem_Dur((self)))
#define TSMILTimingItem_SetDurImplicit(self) (TSMILTimingDurValue_SetImplicit(TSMILTimingItem_Dur((self))))
#define TSMILTimingItem_SetDurLength(self, in_value) (TSMILTimingDurValue_SetLength(TSMILTimingItem_Dur((self)), (in_value)))
#define TSMILTimingItem_SetDurIndefinite(self) (TSMILTimingDurValue_SetIndefinite(TSMILTimingItem_Dur((self))))

/* repeatCount */
#define TSMILTimingItem_IsRepeatCountImplicit(self) TSMILTimingCountValue_IsImplicit(TSMILTimingItem_RepeatCount((self)))
#define TSMILTimingItem_IsRepeatCountDefined(self) TSMILTimingCountValue_IsDefined(TSMILTimingItem_RepeatCount((self)))
#define TSMILTimingItem_RepeatCountIteration(self) TSMILTimingCountValue_Iteration(TSMILTimingItem_RepeatCount((self)))
#define TSMILTimingItem_IsRepeatCountIndefinite(self) TSMILTimingCountValue_IsIndefinite(TSMILTimingItem_RepeatCount((self)))
#define TSMILTimingItem_SetRepeatCountImplicit(self) TSMILTimingCountValue_SetImplicit(TSMILTimingItem_RepeatCount((self)))
#define TSMILTimingItem_SetRepeatCountIteration(self, in_iteration) TSMILTimingCountValue_SetIteration(TSMILTimingItem_RepeatCount((self)), (in_iteration))
#define TSMILTimingItem_SetRepeatCountIndefinite(self) TSMILTimingCountValue_SetIndefinite(TSMILTimingItem_RepeatCount((self)))

/* repeatDur */
#define TSMILTimingItem_IsRepeatDurImplicit(self) TSMILTimingDurValue_IsImplicit(TSMILTimingItem_RepeatDur((self)))
#define TSMILTimingItem_IsRepeatDurDefined(self) TSMILTimingDurValue_IsDefined(TSMILTimingItem_RepeatDur((self)))
#define TSMILTimingItem_RepeatDurLength(self) (TSMILTimingDurValue_Length(TSMILTimingItem_RepeatDur((self))))
#define TSMILTimingItem_IsRepeatDurIndefinite(self) TSMILTimingDurValue_IsIndefinite(TSMILTimingItem_RepeatDur((self)))
#define TSMILTimingItem_SetRepeatDurImplicit(self) (TSMILTimingDurValue_SetImplicit(TSMILTimingItem_RepeatDur((self))))
#define TSMILTimingItem_SetRepeatDurLength(self, in_value) (TSMILTimingDurValue_SetLength(TSMILTimingItem_RepeatDur((self)), (in_value)))
#define TSMILTimingItem_SetRepeatDurIndefinite(self) (TSMILTimingDurValue_SetIndefinite(TSMILTimingItem_RepeatDur((self))))

/* min */
#define TSMILTimingItem_IsMinImplicit(self) TSMILTimingDurValue_IsImplicit(TSMILTimingItem_Min((self)))
#define TSMILTimingItem_IsMinDefined(self) TSMILTimingDurValue_IsDefined(TSMILTimingItem_Min((self)))
#define TSMILTimingItem_MinLength(self) (TSMILTimingDurValue_Length(TSMILTimingItem_Min((self))))
#define TSMILTimingItem_IsMinIndefinite(self) TSMILTimingDurValue_IsIndefinite(TSMILTimingItem_Min((self)))
#define TSMILTimingItem_SetMinImplicit(self) (TSMILTimingDurValue_SetImplicit(TSMILTimingItem_Min((self))))
#define TSMILTimingItem_SetMinLength(self, in_value) (TSMILTimingDurValue_SetLength(TSMILTimingItem_Min((self)), (in_value)))
#define TSMILTimingItem_SetMinIndefinite(self) (TSMILTimingDurValue_SetIndefinite(TSMILTimingItem_Min((self))))

/* max */
#define TSMILTimingItem_IsMaxImplicit(self) TSMILTimingDurValue_IsImplicit(TSMILTimingItem_Max((self)))
#define TSMILTimingItem_IsMaxDefined(self) TSMILTimingDurValue_IsDefined(TSMILTimingItem_Max((self)))
#define TSMILTimingItem_MaxLength(self) (TSMILTimingDurValue_Length(TSMILTimingItem_Max((self))))
#define TSMILTimingItem_IsMaxIndefinite(self) TSMILTimingDurValue_IsIndefinite(TSMILTimingItem_Max((self)))
#define TSMILTimingItem_SetMaxImplicit(self) (TSMILTimingDurValue_SetImplicit(TSMILTimingItem_Max((self))))
#define TSMILTimingItem_SetMaxLength(self, in_value) (TSMILTimingDurValue_SetLength(TSMILTimingItem_Max((self)), (in_value)))
#define TSMILTimingItem_SetMaxIndefinite(self) (TSMILTimingDurValue_SetIndefinite(TSMILTimingItem_Max((self))))

#define TSMILTimingItem_UserData(self) ((self)->fUserData)
#define TSMILTimingItem_SetUserData(self, in_data) ((self)->fUserData = (in_data))
#define TSMILTimingItem_BegunTime(self) ((self)->fBegunTime)
#define TSMILTimingItem_SetBegunTime(self, in_time) ((self)->fBegunTime = (in_time))
#define TSMILTimingItem_EndedTime(self) ((self)->fEndedTime)
#define TSMILTimingItem_SetEndedTime(self, in_time) ((self)->fEndedTime = (in_time))


#define TSMILTimingItem_BaseTime(self) ((self)->fBaseTime)
#define TSMILTimingItem_SetBaseTime(self, in_time) ((self)->fBaseTime = (in_time))

#define TSMILTimingItem_FirstEndCondition(self) ((self)->fFirstEndCondition)
#define TSMILTimingItem_SetFirstEndCondition(self, in_pix) ((self)->fFirstEndCondition = (in_pix))

#define TSMILTimingItem_IsEndResolved(self) (TSMILTimingItem_FirstEndCondition((self)) != slim_pix_nil)

#define TSMILTimingItem_CurrentRepeat(self) ((self)->fCurrentRepeat)
#define TSMILTimingItem_SetCurrentRepeat(self, in_value) ((self)->fCurrentRepeat = (in_value))
#define TSMILTimingItem_CurrentDurProgress(self) ((self)->fCurrentDurProgress)
#define TSMILTimingItem_SetCurrentDurProgress(self, in_value) ((self)->fCurrentDurProgress = (in_value))

#define TSMILTimingItem_DurTimerPix(self) ((self)->fDurTimerPix)
#define TSMILTimingItem_SetDurTimerPix(self, in_pix) ((self)->fDurTimerPix = (in_pix))
#define TSMILTimingItem_RepeatDurTimerPix(self) ((self)->fRepeatDurTimerPix)
#define TSMILTimingItem_SetRepeatDurTimerPix(self, in_pix) ((self)->fRepeatDurTimerPix = (in_pix))
#define TSMILTimingItem_MinTimerPix(self) ((self)->fMinTimerPix)
#define TSMILTimingItem_SetMinTimerPix(self, in_pix) ((self)->fMinTimerPix = (in_pix))
#define TSMILTimingItem_MaxTimerPix(self) ((self)->fMaxTimerPix)
#define TSMILTimingItem_SetMaxTimerPix(self, in_pix) ((self)->fMaxTimerPix = (in_pix))

#define TSMILTimingItem_RestRepeatCounts(self) ((self)->fRestRepeatCounts)
#define TSMILTimingItem_SetRestRepeatCounts(self, in_count) ((self)->fRestRepeatCounts = (in_count))
#define TSMILTimingItem_PartialDurTimerPix(self) ((self)->fPartialDurTimerPix)
#define TSMILTimingItem_SetPartialDurTimerPix(self, in_pix) ((self)->fPartialDurTimerPix = (in_pix))


slim_bool TSMILTimingItem_SetDurSS(TSMILTimingItem *self, slim_char *in_s, slim_int in_len);
slim_bool TSMILTimingItem_SetBeginListOfflen(TSMILTimingItem *self, TSMILTimingManager *in_mngr, slim_int in_off, slim_int in_len);
slim_bool TSMILTimingItem_SetEndListOfflen(TSMILTimingItem *self, TSMILTimingManager *in_mngr, slim_int in_off, slim_int in_len);
slim_bool TSMILTimingItem_SetRepeatDurSS(TSMILTimingItem *self, slim_char *in_s, slim_int in_len);
slim_bool TSMILTimingItem_SetRepeatCountSS(TSMILTimingItem *self, slim_char *in_s, slim_int in_len);
slim_bool TSMILTimingItem_SetFillSS(TSMILTimingItem *self, slim_char *in_s, slim_int in_len);
slim_bool TSMILTimingItem_SetRestartSS(TSMILTimingItem *self, slim_char *in_s, slim_int in_len);


/*
 * TSMILTimingTimer
 */
enum {
	SLIM_SMIL_TIMING_TIMER_OFFSET_BEGIN,
	SLIM_SMIL_TIMING_TIMER_OFFSET_END,
	SLIM_SMIL_TIMING_TIMER_EVENT_BEGIN,
	SLIM_SMIL_TIMING_TIMER_EVENT_END,
	SLIM_SMIL_TIMING_TIMER_SYNCBASE_BEGIN,
	SLIM_SMIL_TIMING_TIMER_SYNCBASE_END,
	SLIM_SMIL_TIMING_TIMER_DUR,
	SLIM_SMIL_TIMING_TIMER_REPEATDUR,
	SLIM_SMIL_TIMING_TIMER_PARTIALDUR,
	SLIM_SMIL_TIMING_TIMER_MIN,
	SLIM_SMIL_TIMING_TIMER_MAX
};

struct TSMILTimingTimer_ {
	slim_int fType;				/* SLIM_SMIL_TIMING_TIMER_* */
	slim_int fExpireTime;	    /* absolute doc time */
	slim_pix fTimingCondition;	/* pix of TSMILTimingCondition for begin and end */
	slim_pix fTimingItem;
};
typedef struct TSMILTimingTimer_ TSMILTimingTimer;

#define TSMILTimingTimer_IsOffsetBegin(self) ((self)->fType == SLIM_SMIL_TIMING_TIMER_OFFSET_BEGIN)
#define TSMILTimingTimer_IsOffsetEnd(self) ((self)->fType == SLIM_SMIL_TIMING_TIMER_OFFSET_END)

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif /* SLIM_WWW_SMIL_TIMING_H_PRIVATE */
