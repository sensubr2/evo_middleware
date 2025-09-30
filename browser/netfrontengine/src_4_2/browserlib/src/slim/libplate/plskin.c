/*
	plskin.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>

#ifdef SLIM_CONFIG_USE_PLATE

/*
 * PLSKIN_CONFIG_USE_HANDLE_TPLSKINMANAGER
 * defined:
 *  use handle. lock/unlock.
 * not defined:
 *  use memory. direct access.
 */
/*#define PLSKIN_CONFIG_USE_HANDLE_TPLSKINMANAGER*/

/*
 * PLSKIN_CONFIG_USE_PIXARRAY
 * defined:
 *  create pix-array for fast search.
 * not defined:
 *  traverse list serach.
 */
#define PLSKIN_CONFIG_USE_PIXARRAY


/*#define PLSKIN_CONFIG_DEBUG*/

#ifdef PLSKIN_CONFIG_DEBUG
#define PLSKIN_DP SLIM_DP
#else
#define PLSKIN_DP(arg) ((void)0)
#endif

#define PLSKINMANAGER_DEFAULT_STATE_SIZE (PWS_STATEFLAG_ALL)


/*
 * Tree-structure:
 *
 *                       [Root]                       ... RootClass
 *                       /     \
 *                   [Compo]   [Compo]                ... CompoClass
 *                   /      \        \
 *               [State]   [State]   [State]          ... StateClass
 *              /                \          \
 *           [Id]               [Id]        [Id]      ... IdClass
 *         /  |   \             /  \           \
 *   [Skin] [Skin] [Skin]  [Skin] [Skin]       [Skin] ... SkinClass
 *
 */


#define TPLSkin_Lock(self) ((iTPLSkin *)slim_handle_lock((self)))
#define TPLSkin_Unlock(self) (slim_handle_unlock((self)))
#define TPLSkin_Locate(self) ((iTPLSkin *)slim_handle_locate((self)))
#define TPLSkin_Unlocate(self) (slim_handle_unlocate((self)))
#define TPLSkin_PeekPtr(self,member) (slim_handle_peek_ptr((self), SLIM_OFFSETOF(iTPLSkin,member)))
#define TPLSkin_PeekOpaque(self,member) (slim_handle_peek_opaque((self), SLIM_OFFSETOF(iTPLSkin,member)))
#define TPLSkin_PeekPix(self,member) (slim_handle_peek_pix((self), SLIM_OFFSETOF(iTPLSkin,member)))

#ifdef PLSKIN_CONFIG_USE_HANDLE_TPLSKINMANAGER
#define TPLSkinManager_Lock(self) ((iTPLSkinManager *)slim_handle_lock((self)))
#define TPLSkinManager_Unlock(self) (slim_handle_unlock((self)))
#define TPLSkinManager_Locate(self) ((iTPLSkinManager *)slim_handle_locate((self)))
#define TPLSkinManager_Unlocate(self) (slim_handle_unlocate((self)))
#else
#define TPLSkinManager_Lock(self) ((iTPLSkinManager *)(self))
#define TPLSkinManager_Unlock(self) ((void)0)
#define TPLSkinManager_Locate(self) ((iTPLSkinManager *)(self))
#define TPLSkinManager_Unlocate(self) ((void)0)
#endif


enum {
	PLSKINMANAGER_CLASS_ID_ROOT,
	PLSKINMANAGER_CLASS_ID_COMPO,
	PLSKINMANAGER_CLASS_ID_STATE,
	PLSKINMANAGER_CLASS_ID_ID,
	PLSKINMANAGER_CLASS_ID_SKIN,
	PLSKINMANAGER_CLASS_IDS
};

/* pre typedef */
typedef struct TPLSkinManager_NodeItem_ TPLSkinManager_NodeItem;
typedef struct TPLSkinManagerClass_ TPLSkinManagerClass;


struct iTPLSkinManager_ {
	TTree fTree;
	slim_bool fTreeInitialized;
	TPLSkinManagerClass *fClass[PLSKINMANAGER_CLASS_IDS];
};
typedef struct iTPLSkinManager_ iTPLSkinManager;


enum {
	PLSKINMANAGER_OPERATION_REGISTERSKIN = 0,
	PLSKINMANAGER_OPERATION_UNREGISTERSKIN,
	PLSKINMANAGER_OPERATION_GETSKIN,
	PLSKINMANAGER_OPERATIONS
};

struct TPLSkinManager_Argument_ {		/* internal protocol object */
	TPLSkinManager fSkinManager;
	slim_int fOperationCode;
	slim_int fCompoType;
	slim_int fStateSize;
	slim_int fStateFlag;
	slim_int fId;
	slim_int fSizeFrom;
	slim_int fSizeTo;
	slim_pix fPix;
	TPLSkin fSkin;
};
typedef struct TPLSkinManager_Argument_ TPLSkinManager_Argument;

struct TPLSkinManagerClassInterface_ {
	/* Register/Get: if (return==true) then finish traverse */
	slim_bool (*fGetProc)(TPLSkinManager_NodeItem  *self, TPLSkinManager_Argument *in_arg); /* can be null */
	slim_bool (*fRegisterProc)(TPLSkinManager_NodeItem  *self, TPLSkinManager_Argument *in_arg); /* can be null */
	slim_pix (*fSearchChildProc)(TPLSkinManager_NodeItem  *self, TPLSkinManager_Argument *in_arg, TTree *in_tree, slim_pix in_self_pix);
	slim_bool (*fInitializeChildProc)(TPLSkinManager_NodeItem  *self, TPLSkinManager_Argument *in_arg);
	slim_bool (*fCompareProc)(TPLSkinManager_NodeItem  *self, TPLSkinManager_Argument *in_arg);
	slim_bool (*fSetPixArrayProc)(TPLSkinManager_NodeItem  *self, TPLSkinManager_Argument *in_arg); /* can be null */
	slim_pix (*fGetPixArrayProc)(TPLSkinManager_NodeItem  *self, TPLSkinManager_Argument *in_arg); /* can be null */
	slim_bool (*fRemovePixArrayProc)(TPLSkinManager_NodeItem  *self, TPLSkinManager_Argument *in_arg); /* can be null */
	void (*fTidyProc)(TPLSkinManager_NodeItem  *self); /* can be null */
	void (*fFinalizeProc)(TPLSkinManager_NodeItem  *self);
};
typedef struct TPLSkinManagerClassInterface_ TPLSkinManagerClassInterface;

struct TPLSkinManagerClass_ {
	TPLSkinManagerClassInterface fInterface;
	slim_int fClassId;
	TPLSkinManager *fSkinManager;
};

/* Node item */
struct TPLSkinManager_NodeItem_ {
	TPLSkinManagerClass *fClass;
	union {
		struct {
			slim_byte fDummy;
		} fRoot;
		struct {
			slim_int fCompoType;
			slim_int fStateSize;
			slim_vhandle fStatePixArray;	/* for fast serach by index */
		} fCompo;
		struct {
			slim_int fStateFlag;
		} fState;
		struct {
			slim_int fId;
		} fId;
		struct {
			slim_int fSizeFrom;
			slim_int fSizeTo;
			TPLSkin fSkin;
		} fSkin;
	} u;
};

/* new/delete */
static TPLSkinManager PLSkinManager_New0(void);
static void TPLSkinManager_Delete0(TPLSkinManager self);
static slim_bool TPLSkinManager_Initialize(TPLSkinManager self);
static void TPLSkinManager_Finalize(TPLSkinManager self);
/* Traverser */
static slim_bool TPLSkinManager_Traverser_RegisterSkin(TPLSkinManager self, TPLSkinManager_Argument *in_arg, slim_pix in_self_pix);
static slim_bool TPLSkinManager_Traverser_UnregisterSkin(TPLSkinManager self, TPLSkinManager_Argument *in_arg, slim_pix in_self_pix);
static slim_bool TPLSkinManager_Traverser_GetSkin(TPLSkinManager self, TPLSkinManager_Argument *in_arg, slim_pix in_self_pix);
/* Class */
static TPLSkinManagerClass *PLSkinManagerClass_New(void);
static void TPLSkinManagerClass_Delete(TPLSkinManagerClass *self);
static slim_bool TPLSkinManagerClass_Initialize(TPLSkinManagerClass *self, TPLSkinManager in_skinmanager, slim_int in_class_id);
static void TPLSkinManagerClass_Finalize(TPLSkinManagerClass *self);
/* Argument */
static void TPLSkinManager_Argument_Initialize(TPLSkinManager_Argument *self, TPLSkinManager in_skinmanager);
static void TPLSkinManager_Argument_Finalize(TPLSkinManager_Argument *self);
static void TPLSkinManager_Argument_SetRegisterSkin(TPLSkinManager_Argument *self, slim_int in_compo_type, slim_int in_state_flag, slim_int in_id, slim_int in_size_from, slim_int in_size_to, slim_int in_state_size, TPLSkin in_skin);
static void TPLSkinManager_Argument_SetUnregisterSkin(TPLSkinManager_Argument *self, TPLSkin in_skin);
static void TPLSkinManager_Argument_SetGetSkin(TPLSkinManager_Argument *self, slim_int in_compo_type, slim_int in_state_flag, slim_int in_id, slim_int in_size);
static void TPLSkinManager_Argument_SetPix(TPLSkinManager_Argument *self, slim_pix in_pix);


/* -- SkinManager */

static void PLSkinManager_Node_Tidy(TTree *self, slim_pix in_pix, slim_opaque in_arg);
static slim_pix TPLSkinManager_Node_NewRootItem(TPLSkinManager self);
static slim_bool TPLSkinManager_NodeItem_Root_Initialize(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg);
static void TPLSkinManager_NodeItem_Tidy(TPLSkinManager_NodeItem *self);


TPLSkinManager
PLSkinManager_New(void)
{
	TPLSkinManager self;

	self = PLSkinManager_New0();
	if (!self){
		return slim_nil;
	}
	if (!TPLSkinManager_Initialize(self)){
		TPLSkinManager_Delete0(self);
		return slim_nil;
	}
	return self;
}

void
TPLSkinManager_Delete(TPLSkinManager self)
{
	TPLSkinManager_Finalize(self);
	TPLSkinManager_Delete0(self);
}

static TPLSkinManager
PLSkinManager_New0(void)
{
#ifdef PLSKIN_CONFIG_USE_HANDLE_TPLSKINMANAGER
	return slim_handle_zeroalloc(sizeof(iTPLSkinManager));
#else
	return slim_memory_zeroalloc(sizeof(iTPLSkinManager));
#endif
}

static void
TPLSkinManager_Delete0(TPLSkinManager self)
{
	if (self){
#ifdef PLSKIN_CONFIG_USE_HANDLE_TPLSKINMANAGER
		slim_handle_free(self);
#else
		slim_memory_free(self);
#endif
	}
}

static slim_bool
TPLSkinManager_Initialize(TPLSkinManager self)
{
	iTPLSkinManager *iskinmanager;
	slim_bool ret;
	slim_pix pix;
	slim_int i, class_initialized_index;

	iskinmanager = TPLSkinManager_Lock(self);
	iskinmanager->fTreeInitialized = slim_false;
	class_initialized_index = 0;

	ret = TTree_Initialize(&iskinmanager->fTree);
	if (!ret){
		goto error;
	}else{
		iskinmanager->fTreeInitialized = slim_true;
	}

	for (i = 0; i < PLSKINMANAGER_CLASS_IDS; i++){
		iskinmanager->fClass[i] = PLSkinManagerClass_New();
		if (!iskinmanager->fClass[i]){
			goto error;
		}
	}
	for (i = 0; i < PLSKINMANAGER_CLASS_IDS; i++){
		if (TPLSkinManagerClass_Initialize(iskinmanager->fClass[i], self, i)){
			class_initialized_index += 1;
		}else{
			goto error;
		}
	}

	pix = TPLSkinManager_Node_NewRootItem(self);
	if (!pix){
		goto error;
	}
	TTree_SetRoot(&iskinmanager->fTree, pix);

	TPLSkinManager_Unlock(self);
	return slim_true;

error:
	for (i = 0; i < class_initialized_index; i++){
		SLIM_ASSERT(iskinmanager->fClass[i]);
		TPLSkinManagerClass_Finalize(iskinmanager->fClass[i]);
	}
	for (i = 0; i < PLSKINMANAGER_CLASS_IDS; i++){
		if (iskinmanager->fClass[i]){
			TPLSkinManagerClass_Delete(iskinmanager->fClass[i]);
			iskinmanager->fClass[i] = slim_nil;
		}
	}
	if (iskinmanager->fTreeInitialized){
		TTree_Finalize(&iskinmanager->fTree);
		iskinmanager->fTreeInitialized = slim_false;
	}
	TPLSkinManager_Unlock(self);
	return slim_false;
}

static void
TPLSkinManager_Finalize(TPLSkinManager self)
{
	iTPLSkinManager *iskinmanager;
	slim_int i;

	iskinmanager = TPLSkinManager_Lock(self);

	SLIM_ASSERT(iskinmanager->fTreeInitialized);
	if (iskinmanager->fTreeInitialized){
		SLIM_ASSERT(TTree_Root(&iskinmanager->fTree) != slim_pix_nil);
		TTree_TidyRemove(&iskinmanager->fTree, TTree_Root(&iskinmanager->fTree), PLSkinManager_Node_Tidy, slim_nil);
		TTree_Finalize(&iskinmanager->fTree);
		iskinmanager->fTreeInitialized = slim_false;
	}
	for (i = 0; i < PLSKINMANAGER_CLASS_IDS; i++){
		SLIM_ASSERT(iskinmanager->fClass[i]);
		if (iskinmanager->fClass[i]){
			TPLSkinManagerClass_Finalize(iskinmanager->fClass[i]);
			TPLSkinManagerClass_Delete(iskinmanager->fClass[i]);
			iskinmanager->fClass[i] = slim_nil;
		}
	}

	TPLSkinManager_Unlock(self);
}

slim_bool
TPLSkinManager_Reset(TPLSkinManager self)
{
	TPLSkinManager_Finalize(self);
	return TPLSkinManager_Initialize(self);
}

slim_bool
TPLSkinManager_RegisterSkin(TPLSkinManager self, slim_int in_compo_type, slim_int in_state_flag,
							slim_int in_id, slim_int in_size_from, slim_int in_size_to, TPLSkin in_skin)
{
	iTPLSkinManager *iskinmanager;
	TPLSkinManager_Argument arg;
	slim_bool ret;
	slim_pix root_pix;

	iskinmanager = TPLSkinManager_Locate(self);
	root_pix = TTree_Root(&iskinmanager->fTree);
	SLIM_ASSERT(root_pix != slim_pix_nil);
	TPLSkinManager_Unlocate(self);

	TPLSkinManager_Argument_Initialize(&arg, self);
	TPLSkinManager_Argument_SetRegisterSkin(&arg, in_compo_type, in_state_flag, in_id,
											 in_size_from, in_size_to, PLSKINMANAGER_DEFAULT_STATE_SIZE, in_skin);
	ret = TPLSkinManager_Traverser_RegisterSkin(self, &arg, root_pix);
	TPLSkinManager_Argument_Finalize(&arg);
	return ret;
}

slim_bool
TPLSkinManager_UnregisterSkin(TPLSkinManager self, TPLSkin in_skin)
{
	TPLSkinManager_Argument arg;
	slim_pix pix;
	slim_bool ret;

	SLIM_ASSERT(TPLSkin_GetPix(in_skin) != slim_pix_nil);

	pix = TPLSkin_GetPix(in_skin);

	TPLSkinManager_Argument_Initialize(&arg, self);
	TPLSkinManager_Argument_SetUnregisterSkin(&arg, in_skin);
	ret = TPLSkinManager_Traverser_UnregisterSkin(self, &arg, pix);
	TPLSkinManager_Argument_Finalize(&arg);
	return ret;
}

TPLSkin
TPLSkinManager_GetSkin(TPLSkinManager self, slim_int in_compo_type, slim_int in_state_flag,
					   slim_int in_id, slim_int in_size)
{
	TPLSkinManager_Argument arg;
	iTPLSkinManager *iskinmanager;
	slim_pix root_pix;
	slim_bool ret;

	iskinmanager = TPLSkinManager_Locate(self);
	root_pix = TTree_Root(&iskinmanager->fTree);
	SLIM_ASSERT(root_pix != slim_pix_nil);
	SLIM_ASSERT(iskinmanager->fTreeInitialized);
	TPLSkinManager_Unlocate(self);

	TPLSkinManager_Argument_Initialize(&arg, self);
	TPLSkinManager_Argument_SetGetSkin(&arg, in_compo_type, in_state_flag, in_id, in_size);
	ret = TPLSkinManager_Traverser_GetSkin(self, &arg, root_pix);
	TPLSkinManager_Argument_Finalize(&arg);
	return (ret) ? arg.fSkin : slim_nil;
}

static TPLSkinManagerClass *
TPLSkinManager_GetClassById(TPLSkinManager self, slim_int in_class_id)
{
	iTPLSkinManager *iskinmanager;
	TPLSkinManagerClass *cls;

	SLIM_ASSERT(in_class_id >= 0 && in_class_id < PLSKINMANAGER_CLASS_IDS);

	iskinmanager = TPLSkinManager_Locate(self);
	cls = iskinmanager->fClass[in_class_id];
	TPLSkinManager_Unlocate(self);
	return cls;
}

/* -- Node */

static void
PLSkinManager_Node_Tidy(TTree *self, slim_pix in_pix, slim_opaque in_arg)
{
	TPLSkinManager_NodeItem *item;

	item = TTree_LockItem(self, in_pix);
	TPLSkinManager_NodeItem_Tidy(item);
	TTree_UnlockItem(self, in_pix);
}

static slim_pix
TPLSkinManager_Node_NewRootItem(TPLSkinManager self)
{
	iTPLSkinManager *iskinmanager;
	TPLSkinManager_Argument arg;
	TPLSkinManager_NodeItem *item;
	slim_pix pix;

	iskinmanager = TPLSkinManager_Lock(self);
	pix = TTree_NewItem(&iskinmanager->fTree, sizeof(TPLSkinManager_NodeItem));
	if (pix){
		TPLSkinManager_Argument_Initialize(&arg, self);
		item = TTree_LocateItem(&iskinmanager->fTree, pix);
		TPLSkinManager_NodeItem_Root_Initialize(item, &arg);
		TTree_UnlocateItem(&iskinmanager->fTree, pix);
		TPLSkinManager_Argument_Finalize(&arg);
	}
	TPLSkinManager_Unlock(self);
	return pix;
}


/* -- Tree Traverser */

/* Node methods */
static slim_bool TPLSkinManager_NodeItem_Get(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg);
static slim_bool TPLSkinManager_NodeItem_Register(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg);
static slim_pix TPLSkinManager_NodeItem_SearchChild(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg, TTree *in_tree, slim_pix in_self_pix);
static slim_bool TPLSkinManager_NodeItem_InitializeChild(TPLSkinManager_NodeItem *self, TPLSkinManager_NodeItem *in_node, TPLSkinManager_Argument *in_arg);
static slim_bool TPLSkinManager_NodeItem_Compare(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg);
static slim_bool TPLSkinManager_NodeItem_SetPixArray(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg);
static slim_pix TPLSkinManager_NodeItem_GetPixArray(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg);
static slim_bool TPLSkinManager_NodeItem_RemovePixArray(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg);
static void TPLSkinManager_NodeItem_Finalize(TPLSkinManager_NodeItem *self);
#ifdef SLIM_CONFIG_DEBUG
static slim_int TPLSkinManager_NodeItem_GetClassId(TPLSkinManager_NodeItem *self);
#endif

static slim_bool
TPLSkinManager_Traverser_RegisterSkin(TPLSkinManager self, TPLSkinManager_Argument *in_arg, slim_pix in_self_pix)
{
	iTPLSkinManager *iskinmanager;
	TPLSkinManager_NodeItem *item;
	TPLSkinManager_NodeItem *self_item;
	slim_bool ret;
	slim_pix child_pix;

	ret = slim_false;
	iskinmanager = TPLSkinManager_Lock(self);
	self_item = TTree_LockItem(&iskinmanager->fTree, in_self_pix);

	SLIM_ASSERT(in_arg->fOperationCode == PLSKINMANAGER_OPERATION_REGISTERSKIN);
	SLIM_ASSERT(iskinmanager->fTreeInitialized);
	SLIM_ASSERT(in_self_pix != slim_pix_nil);

	/* register */
	TPLSkinManager_Argument_SetPix(in_arg, in_self_pix);
	ret = TPLSkinManager_NodeItem_Register(self_item, in_arg);
	if (ret){
		goto finish;
	}

	child_pix = TPLSkinManager_NodeItem_SearchChild(self_item, in_arg, &iskinmanager->fTree, in_self_pix);

	if (!child_pix){
		/* create new child */
		child_pix = TTree_NewItem(&iskinmanager->fTree, sizeof(TPLSkinManager_NodeItem));
		if (child_pix){
			item = TTree_LockItem(&iskinmanager->fTree, child_pix);
			if (!TPLSkinManager_NodeItem_InitializeChild(self_item, item, in_arg)){
				/* allocation failed */
				TTree_UnlockItem(&iskinmanager->fTree, child_pix);
				TTree_Remove(&iskinmanager->fTree, child_pix);
				goto finish;
			}
			TTree_UnlockItem(&iskinmanager->fTree, child_pix);
			TTree_ChainChildLast(&iskinmanager->fTree, in_self_pix, child_pix);
			TPLSkinManager_Argument_SetPix(in_arg, child_pix);
			TPLSkinManager_NodeItem_SetPixArray(self_item, in_arg);
		}else{
			/* allocation failed */
			goto finish;
		}
	}

	/* go to child */
	SLIM_ASSERT(child_pix != slim_pix_nil);
	ret = TPLSkinManager_Traverser_RegisterSkin(self, in_arg, child_pix);
	if (!ret){
		/* failed: cleanup */
		if (TTree_FirstChild(&iskinmanager->fTree, child_pix) == slim_pix_nil){ /* no child? */
			/* remove child from self pix-array */
			TPLSkinManager_Argument_SetPix(in_arg, child_pix);
			TPLSkinManager_NodeItem_RemovePixArray(self_item, in_arg);
			/* remove self */
			TPLSkinManager_NodeItem_Finalize(self_item);
			TTree_Remove(&iskinmanager->fTree, child_pix);
		}
	}

finish:
	TTree_UnlockItem(&iskinmanager->fTree, in_self_pix);
	TPLSkinManager_Unlock(self);
	return ret;
}

static slim_bool
TPLSkinManager_Traverser_UnregisterSkin(TPLSkinManager self, TPLSkinManager_Argument *in_arg, slim_pix in_self_pix)
{
	iTPLSkinManager *iskinmanager;
	TPLSkinManager_NodeItem *self_item;
	TPLSkinManager_NodeItem *parent_item;
	slim_pix parent_pix;
	slim_pix root_pix;

	iskinmanager = TPLSkinManager_Lock(self);
	parent_pix = TTree_Parent(&iskinmanager->fTree, in_self_pix);
	SLIM_ASSERT(in_arg->fOperationCode == PLSKINMANAGER_OPERATION_UNREGISTERSKIN);
	SLIM_ASSERT(iskinmanager->fTreeInitialized);
	SLIM_ASSERT(parent_pix != slim_pix_nil);

	if (TTree_FirstChild(&iskinmanager->fTree, in_self_pix) == slim_pix_nil){ /* no child? */
		/* remove self from parent pix-array */
		parent_item = TTree_LocateItem(&iskinmanager->fTree, parent_pix);
		TPLSkinManager_Argument_SetPix(in_arg, in_self_pix);
		TPLSkinManager_NodeItem_RemovePixArray(parent_item, in_arg);
		TTree_UnlocateItem(&iskinmanager->fTree, parent_pix);

		/* remove self */
		TPLSkinManager_Argument_SetPix(in_arg, in_self_pix);
		self_item = TTree_LockItem(&iskinmanager->fTree, in_self_pix);
		TPLSkinManager_NodeItem_Finalize(self_item);
		TTree_UnlockItem(&iskinmanager->fTree, in_self_pix);
		TTree_Remove(&iskinmanager->fTree, in_self_pix);
	}

	root_pix = TTree_Root(&iskinmanager->fTree);
	TPLSkinManager_Unlock(self);
	if (parent_pix == root_pix){
		/* end point */
		return slim_true;
	}else{
		/* go to parent */
		return TPLSkinManager_Traverser_UnregisterSkin(self, in_arg, parent_pix);
	}
}

static slim_bool
TPLSkinManager_Traverser_GetSkin(TPLSkinManager self, TPLSkinManager_Argument *in_arg, slim_pix in_self_pix)
{
	iTPLSkinManager *iskinmanager;
	TPLSkinManager_NodeItem *self_item;
	slim_bool ret;
	slim_pix child_pix;

	ret = slim_false;
	iskinmanager = TPLSkinManager_Lock(self);
	self_item = TTree_LockItem(&iskinmanager->fTree, in_self_pix);

	SLIM_ASSERT(in_arg->fOperationCode == PLSKINMANAGER_OPERATION_GETSKIN);
	SLIM_ASSERT(iskinmanager->fTreeInitialized);
	SLIM_ASSERT(in_self_pix != slim_pix_nil);

	/* get */
	TPLSkinManager_Argument_SetPix(in_arg, in_self_pix);
	ret = TPLSkinManager_NodeItem_Get(self_item, in_arg);
	if (ret){
		goto finish;
	}

	/* search child */
	child_pix = TPLSkinManager_NodeItem_SearchChild(self_item, in_arg, &iskinmanager->fTree, in_self_pix);

	/* goto child */
	if (child_pix){
		ret = TPLSkinManager_Traverser_GetSkin(self, in_arg, child_pix);
	}

finish:
	TTree_UnlockItem(&iskinmanager->fTree, in_self_pix);
	TPLSkinManager_Unlock(self);
	return ret;
}

/* -- Node */
static slim_bool
TPLSkinManager_NodeItem_Get(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	TPLSkinManagerClass *cls;
	cls = self->fClass;
	SLIM_ASSERT(cls != slim_nil);
	if (cls->fInterface.fGetProc){
		return cls->fInterface.fGetProc(self, in_arg);
	}else{
		return slim_false;
	}
}

static slim_bool
TPLSkinManager_NodeItem_Register(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	TPLSkinManagerClass *cls;
	cls = self->fClass;
	SLIM_ASSERT(cls != slim_nil);
	if (cls->fInterface.fRegisterProc){
		return cls->fInterface.fRegisterProc(self, in_arg);
	}else{
		return slim_false;
	}
}

static slim_pix
TPLSkinManager_NodeItem_SearchChild(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg, TTree *in_tree, slim_pix in_self_pix)
{
	TPLSkinManagerClass *cls;
	cls = self->fClass;
	SLIM_ASSERT(cls != slim_nil);
	if (cls->fInterface.fSearchChildProc){
		return cls->fInterface.fSearchChildProc(self, in_arg, in_tree, in_self_pix);
	}else{
		return slim_pix_nil;
	}
}

static slim_bool
TPLSkinManager_NodeItem_InitializeChild(TPLSkinManager_NodeItem *self, TPLSkinManager_NodeItem *in_node, TPLSkinManager_Argument *in_arg)
{
	TPLSkinManagerClass *cls;
	cls = self->fClass;
	SLIM_ASSERT(cls != slim_nil);
	if (cls->fInterface.fInitializeChildProc){
		return cls->fInterface.fInitializeChildProc(in_node, in_arg);
	}else{
		return slim_false;
	}
}

static slim_bool
TPLSkinManager_NodeItem_Compare(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	TPLSkinManagerClass *cls;
	cls = self->fClass;
	SLIM_ASSERT(cls != slim_nil);
	if (cls->fInterface.fCompareProc){
		return cls->fInterface.fCompareProc(self, in_arg);
	}else{
		return slim_false;
	}
}

static slim_bool
TPLSkinManager_NodeItem_SetPixArray(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	TPLSkinManagerClass *cls;
	cls = self->fClass;
	SLIM_ASSERT(cls != slim_nil);
	if (cls->fInterface.fSetPixArrayProc){
		return cls->fInterface.fSetPixArrayProc(self, in_arg);
	}else{
		return slim_false;
	}
}

static slim_pix
TPLSkinManager_NodeItem_GetPixArray(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	TPLSkinManagerClass *cls;
	cls = self->fClass;
	SLIM_ASSERT(cls != slim_nil);
	if (cls->fInterface.fGetPixArrayProc){
		return cls->fInterface.fGetPixArrayProc(self, in_arg);
	}else{
		return slim_pix_nil;
	}
}

static slim_bool
TPLSkinManager_NodeItem_RemovePixArray(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	TPLSkinManagerClass *cls;
	cls = self->fClass;
	SLIM_ASSERT(cls != slim_nil);
	if (cls->fInterface.fRemovePixArrayProc){
		return cls->fInterface.fRemovePixArrayProc(self, in_arg);
	}else{
		return slim_false;
	}
}

static void
TPLSkinManager_NodeItem_Tidy(TPLSkinManager_NodeItem *self)
{
	TPLSkinManagerClass *cls;
	cls = self->fClass;
	SLIM_ASSERT(cls != slim_nil);
	if (cls->fInterface.fTidyProc){
		cls->fInterface.fTidyProc(self);
	}else if (cls->fInterface.fFinalizeProc){
		cls->fInterface.fFinalizeProc(self);
	}
}

static void
TPLSkinManager_NodeItem_Finalize(TPLSkinManager_NodeItem *self)
{
	TPLSkinManagerClass *cls;
	cls = self->fClass;
	SLIM_ASSERT(cls != slim_nil);
	if (cls->fInterface.fFinalizeProc){
		cls->fInterface.fFinalizeProc(self);
	}
}

#ifdef SLIM_CONFIG_DEBUG
static slim_int
TPLSkinManager_NodeItem_GetClassId(TPLSkinManager_NodeItem *self)
{
	SLIM_ASSERT(self->fClass != slim_nil);
	return self->fClass->fClassId;
}
#endif

/* -- Default method */
static slim_pix
TPLSkinManager_NodeItem_Default_SearchChild(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg, TTree *in_tree, slim_pix in_self_pix)
{
	TPLSkinManager_NodeItem *item;
	slim_pix pix, child_pix;

	child_pix = TPLSkinManager_NodeItem_GetPixArray(self, in_arg);

	if (!child_pix){
		pix = TTree_FirstChild(in_tree, in_self_pix);
		while (pix && !child_pix){
			item = TTree_LocateItem(in_tree, pix);
			if (TPLSkinManager_NodeItem_Compare(item, in_arg)){
				/* found */
				child_pix = pix;
			}
			TTree_UnlocateItem(in_tree, pix);
			pix = TTree_Next(in_tree, pix);
		}
		SLIM_ASSERT(child_pix == slim_pix_nil || self->u.fCompo.fStatePixArray == slim_nil);
	}
	return child_pix;
}

static void
TPLSkinManager_NodeItem_Default_Finalize(TPLSkinManager_NodeItem *self)
{
	/* DO NOTHING */
}


/* Node Initializers and other */
static slim_bool TPLSkinManager_NodeItem_Compo_Initialize(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg);
static slim_bool TPLSkinManager_NodeItem_State_Initialize(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg);
static slim_bool TPLSkinManager_NodeItem_Id_Initialize(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg);
static slim_bool TPLSkinManager_NodeItem_Skin_Initialize(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg);
static slim_int TPLSkinManager_NodeItem_Skin_GetDistance(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg);


/* -- Root Node */
static slim_bool
TPLSkinManager_NodeItem_Root_Compare(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	SLIM_ASSERT(slim_false);
	return slim_true;
}

static void
TPLSkinManager_NodeItem_Root_Finalize(TPLSkinManager_NodeItem *self)
{
	SLIM_ASSERT(TPLSkinManager_NodeItem_GetClassId(self) == PLSKINMANAGER_CLASS_ID_ROOT);
}

static slim_bool
TPLSkinManager_NodeItem_Root_Initialize(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	self->fClass = TPLSkinManager_GetClassById(in_arg->fSkinManager, PLSKINMANAGER_CLASS_ID_ROOT);
	return slim_true;
}

static void
TPLSkinManagerClass_Node_Root_SetInterface(TPLSkinManagerClass *self)
{
	TPLSkinManagerClassInterface *cls_interface;

	cls_interface = &self->fInterface;
	cls_interface->fCompareProc = TPLSkinManager_NodeItem_Root_Compare;
	cls_interface->fSearchChildProc = TPLSkinManager_NodeItem_Default_SearchChild;
	cls_interface->fFinalizeProc = TPLSkinManager_NodeItem_Root_Finalize;
	cls_interface->fInitializeChildProc = TPLSkinManager_NodeItem_Compo_Initialize;
}

/* -- Compo Node */
static slim_bool
TPLSkinManager_NodeItem_Compo_Compare(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	SLIM_ASSERT(TPLSkinManager_NodeItem_GetClassId(self) == PLSKINMANAGER_CLASS_ID_COMPO);
	return (self->u.fCompo.fCompoType == in_arg->fCompoType) ? slim_true : slim_false;
}

static slim_bool
TPLSkinManager_NodeItem_Compo_SetPixArray(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	slim_pix *pix_array;
	slim_int new_size;

	if (!self->u.fCompo.fStatePixArray){
		return slim_false;
	}
	SLIM_ASSERT(TPLSkinManager_NodeItem_GetClassId(self) == PLSKINMANAGER_CLASS_ID_COMPO);
	SLIM_ASSERT(self->u.fCompo.fStatePixArray != slim_nil);
	SLIM_ASSERT(in_arg->fStateFlag < self->u.fCompo.fStateSize);

	if (in_arg->fStateFlag >= self->u.fCompo.fStateSize){
		new_size = sizeof(slim_pix) * in_arg->fStateFlag;
		if (slim_vhandle_realloc(self->u.fCompo.fStatePixArray, new_size)){
			self->u.fCompo.fStateSize = in_arg->fStateFlag;
		}else{
			return slim_false;
		}
	}
	pix_array = slim_vhandle_locate(self->u.fCompo.fStatePixArray);
	pix_array[in_arg->fStateFlag] = in_arg->fPix;
	slim_vhandle_unlocate(self->u.fCompo.fStatePixArray);
	return slim_true;
}

static slim_pix 
TPLSkinManager_NodeItem_Compo_GetPixArray(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	slim_vhandle pix_array_handle;

	SLIM_ASSERT(TPLSkinManager_NodeItem_GetClassId(self) == PLSKINMANAGER_CLASS_ID_COMPO);

	pix_array_handle = self->u.fCompo.fStatePixArray;
	if (pix_array_handle){
		SLIM_ASSERT(in_arg->fStateFlag < self->u.fCompo.fStateSize);
		return slim_vhandle_peek_pix(pix_array_handle, sizeof(slim_pix) * in_arg->fStateFlag);
	}else{
		return slim_nil;
	}
}

static slim_bool
TPLSkinManager_NodeItem_Compo_RemovePixArray(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	slim_int i;
	slim_pix *pix_array;
	slim_bool ret;

	SLIM_ASSERT(TPLSkinManager_NodeItem_GetClassId(self) == PLSKINMANAGER_CLASS_ID_COMPO);

	ret = slim_false;
	if (!self->u.fCompo.fStatePixArray){
		return ret;
	}
	pix_array = slim_vhandle_locate(self->u.fCompo.fStatePixArray);
	for (i = 0; i < self->u.fCompo.fStateSize; i++){
		if (pix_array[i] == in_arg->fPix){
			pix_array[i] = slim_pix_nil;
			ret = slim_true;
			break;
		}
	}
	slim_vhandle_unlocate(self->u.fCompo.fStatePixArray);

	return ret;
}

static void
TPLSkinManager_NodeItem_Compo_Finalize(TPLSkinManager_NodeItem *self)
{
	SLIM_ASSERT(TPLSkinManager_NodeItem_GetClassId(self) == PLSKINMANAGER_CLASS_ID_COMPO);
	if (self->u.fCompo.fStatePixArray){
		slim_vhandle_free(self->u.fCompo.fStatePixArray);
		self->u.fCompo.fStatePixArray = slim_nil;
	}
}

static slim_bool
TPLSkinManager_NodeItem_Compo_Initialize(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	self->fClass = TPLSkinManager_GetClassById(in_arg->fSkinManager, PLSKINMANAGER_CLASS_ID_COMPO);
	self->u.fCompo.fCompoType = in_arg->fCompoType;
	self->u.fCompo.fStateSize = in_arg->fStateSize;

#ifdef PLSKIN_CONFIG_USE_PIXARRAY
	self->u.fCompo.fStatePixArray = slim_vhandle_zeroalloc(sizeof(slim_pix) * PLSKINMANAGER_DEFAULT_STATE_SIZE);
	return (self->u.fCompo.fStatePixArray) ? slim_true : slim_false;
#else
	self->u.fCompo.fStatePixArray = slim_nil;
	return slim_true;
#endif
}

static void
TPLSkinManagerClass_Node_Compo_SetInterface(TPLSkinManagerClass *self)
{
	TPLSkinManagerClassInterface *cls_interface;

	cls_interface = &self->fInterface;
	cls_interface->fCompareProc = TPLSkinManager_NodeItem_Compo_Compare;
	cls_interface->fSetPixArrayProc = TPLSkinManager_NodeItem_Compo_SetPixArray;
	cls_interface->fGetPixArrayProc = TPLSkinManager_NodeItem_Compo_GetPixArray;
	cls_interface->fRemovePixArrayProc = TPLSkinManager_NodeItem_Compo_RemovePixArray;
	cls_interface->fSearchChildProc = TPLSkinManager_NodeItem_Default_SearchChild;
	cls_interface->fFinalizeProc = TPLSkinManager_NodeItem_Compo_Finalize;
	cls_interface->fInitializeChildProc = TPLSkinManager_NodeItem_State_Initialize;
}

/* -- State Node */
static slim_bool
TPLSkinManager_NodeItem_State_Compare(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	SLIM_ASSERT(TPLSkinManager_NodeItem_GetClassId(self) == PLSKINMANAGER_CLASS_ID_STATE);
	return (self->u.fState.fStateFlag == in_arg->fStateFlag) ? slim_true : slim_false;
}

static slim_bool
TPLSkinManager_NodeItem_State_Initialize(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	self->fClass = TPLSkinManager_GetClassById(in_arg->fSkinManager, PLSKINMANAGER_CLASS_ID_STATE);
	self->u.fState.fStateFlag = in_arg->fStateFlag;
	return slim_true;
}

static void
TPLSkinManagerClass_Node_State_SetInterface(TPLSkinManagerClass *self)
{
	TPLSkinManagerClassInterface *cls_interface;

	cls_interface = &self->fInterface;
	cls_interface->fCompareProc = TPLSkinManager_NodeItem_State_Compare;
	cls_interface->fSearchChildProc = TPLSkinManager_NodeItem_Default_SearchChild;
	cls_interface->fFinalizeProc = TPLSkinManager_NodeItem_Default_Finalize;
	cls_interface->fInitializeChildProc = TPLSkinManager_NodeItem_Id_Initialize;
}

/* -- Id Node */
static slim_bool
TPLSkinManager_NodeItem_Id_Compare(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	SLIM_ASSERT(TPLSkinManager_NodeItem_GetClassId(self) == PLSKINMANAGER_CLASS_ID_ID);
	return (self->u.fId.fId == in_arg->fId) ? slim_true : slim_false;
}

static slim_pix
TPLSkinManager_NodeItem_Id_SearchChild(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg, TTree *in_tree, slim_pix in_self_pix)
{
	TPLSkinManager_NodeItem *item;
	slim_pix pix, most_nearly_pix, child_pix;
	slim_int most_nearly_distance, nearly_distance;
	slim_bool get_nealy;

	child_pix = slim_pix_nil;	
	pix = TTree_FirstChild(in_tree, in_self_pix);
	most_nearly_pix = pix;
	most_nearly_distance = SLIM_INT_MAX;
	get_nealy = (in_arg->fOperationCode == PLSKINMANAGER_OPERATION_GETSKIN) ? slim_true : slim_false;
	while (pix && !child_pix){
		item = TTree_LocateItem(in_tree, pix);
		if (TPLSkinManager_NodeItem_Compare(item, in_arg)){
			/* found */
			child_pix = pix;
		}else if (get_nealy) {
			nearly_distance = TPLSkinManager_NodeItem_Skin_GetDistance(item, in_arg);
			if (nearly_distance < most_nearly_distance){
				most_nearly_distance = nearly_distance;
				most_nearly_pix = pix;
			}
		}
		TTree_UnlocateItem(in_tree, pix);
		pix = TTree_Next(in_tree, pix);
	}
	if (!child_pix && get_nealy){
		child_pix = most_nearly_pix;
	}
	return child_pix;
}

static slim_bool
TPLSkinManager_NodeItem_Id_Initialize(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	self->fClass = TPLSkinManager_GetClassById(in_arg->fSkinManager, PLSKINMANAGER_CLASS_ID_ID);
	self->u.fId.fId = in_arg->fId;
	return slim_true;
}

static void
TPLSkinManagerClass_Node_Id_SetInterface(TPLSkinManagerClass *self)
{
	TPLSkinManagerClassInterface *cls_interface;

	cls_interface = &self->fInterface;
	cls_interface->fCompareProc = TPLSkinManager_NodeItem_Id_Compare;
	cls_interface->fSearchChildProc = TPLSkinManager_NodeItem_Id_SearchChild;
	cls_interface->fFinalizeProc = TPLSkinManager_NodeItem_Default_Finalize;
	cls_interface->fInitializeChildProc = TPLSkinManager_NodeItem_Skin_Initialize;
}

/* Skin Node */
static slim_int
TPLSkinManager_NodeItem_Skin_GetDistance(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	slim_int require_size;
	slim_int sizefrom, sizeto;

	SLIM_ASSERT(TPLSkinManager_NodeItem_GetClassId(self) == PLSKINMANAGER_CLASS_ID_SKIN);
	SLIM_ASSERT(in_arg->fSizeFrom == in_arg->fSizeTo);

	require_size = in_arg->fSizeFrom;
	sizefrom = self->u.fSkin.fSizeFrom;
	sizeto = self->u.fSkin.fSizeTo;
	if (require_size < sizefrom){
		return sizefrom - require_size;
	}else if (require_size > sizeto){
		return require_size - sizeto;
	}else{
		return 0;
	}
}

static slim_bool
TPLSkinManager_NodeItem_Skin_Register(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	SLIM_ASSERT(TPLSkinManager_NodeItem_GetClassId(self) == PLSKINMANAGER_CLASS_ID_SKIN);
	TPLSkin_SetPix(self->u.fSkin.fSkin, in_arg->fPix);	
	return slim_true;
}

static slim_bool
TPLSkinManager_NodeItem_Skin_Get(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *inout_arg)
{
	SLIM_ASSERT(TPLSkinManager_NodeItem_GetClassId(self) == PLSKINMANAGER_CLASS_ID_SKIN);
	inout_arg->fSkin = self->u.fSkin.fSkin;
	return slim_true;
}

static slim_bool
TPLSkinManager_NodeItem_Skin_Compare(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	SLIM_ASSERT(TPLSkinManager_NodeItem_GetClassId(self) == PLSKINMANAGER_CLASS_ID_SKIN);
	switch (in_arg->fOperationCode){
	case PLSKINMANAGER_OPERATION_REGISTERSKIN:
	case PLSKINMANAGER_OPERATION_UNREGISTERSKIN: /* FALL THROUGH */
		return (self->u.fSkin.fSkin == in_arg->fSkin) ? slim_true : slim_false;
	case PLSKINMANAGER_OPERATION_GETSKIN:
		if (in_arg->fSizeFrom >= self->u.fSkin.fSizeFrom && in_arg->fSizeTo <= self->u.fSkin.fSizeTo){
			return slim_true;
		}else{
			return slim_false;
		}
	default:
		SLIM_ASSERT(slim_false);
	}
	return slim_false;
}

static void
TPLSkinManager_NodeItem_Skin_Tidy(TPLSkinManager_NodeItem *self)
{
	SLIM_ASSERT(TPLSkinManager_NodeItem_GetClassId(self) == PLSKINMANAGER_CLASS_ID_SKIN);
	if (self->u.fSkin.fSkin){
		TPLSkin_Delete(self->u.fSkin.fSkin);
	}
}

static slim_bool
TPLSkinManager_NodeItem_Skin_Initialize(TPLSkinManager_NodeItem *self, TPLSkinManager_Argument *in_arg)
{
	self->fClass = TPLSkinManager_GetClassById(in_arg->fSkinManager, PLSKINMANAGER_CLASS_ID_SKIN);
	self->u.fSkin.fSizeFrom = in_arg->fSizeFrom;
	self->u.fSkin.fSizeTo = in_arg->fSizeTo;
	self->u.fSkin.fSkin = in_arg->fSkin;
	return slim_true;
}

static void
TPLSkinManagerClass_Node_Skin_SetInterface(TPLSkinManagerClass *self)
{
	TPLSkinManagerClassInterface *cls_interface;

	cls_interface = &self->fInterface;
	cls_interface->fRegisterProc = TPLSkinManager_NodeItem_Skin_Register;
	cls_interface->fGetProc = TPLSkinManager_NodeItem_Skin_Get;
	cls_interface->fCompareProc = TPLSkinManager_NodeItem_Skin_Compare;
	cls_interface->fSearchChildProc = TPLSkinManager_NodeItem_Default_SearchChild;
	cls_interface->fTidyProc = TPLSkinManager_NodeItem_Skin_Tidy;
	cls_interface->fFinalizeProc = TPLSkinManager_NodeItem_Default_Finalize;
	cls_interface->fInitializeChildProc = slim_nil;
}

/* -- Class */
static TPLSkinManagerClass *
PLSkinManagerClass_New(void)
{
	return slim_memory_alloc(sizeof(TPLSkinManagerClass));
}

static void
TPLSkinManagerClass_Delete(TPLSkinManagerClass *self)
{
	slim_memory_free(self);
}

static slim_bool
TPLSkinManagerClass_Initialize(TPLSkinManagerClass *self, TPLSkinManager in_skinmanager, slim_int in_class_id)
{
	self->fClassId = in_class_id;
	self->fSkinManager = in_skinmanager;
	slim_memset(&self->fInterface, 0, sizeof(self->fInterface));

	switch (in_class_id){
	case PLSKINMANAGER_CLASS_ID_ROOT:
		TPLSkinManagerClass_Node_Root_SetInterface(self);
		break;
	case PLSKINMANAGER_CLASS_ID_COMPO:
		TPLSkinManagerClass_Node_Compo_SetInterface(self);
		break;
	case PLSKINMANAGER_CLASS_ID_STATE:
		TPLSkinManagerClass_Node_State_SetInterface(self);
		break;
	case PLSKINMANAGER_CLASS_ID_ID:
		TPLSkinManagerClass_Node_Id_SetInterface(self);
		break;
	case PLSKINMANAGER_CLASS_ID_SKIN:
		TPLSkinManagerClass_Node_Skin_SetInterface(self);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
}

static void
TPLSkinManagerClass_Finalize(TPLSkinManagerClass *self)
{
	/* DO NOTHING */
}

/* -- Argument */
static void
TPLSkinManager_Argument_Initialize(TPLSkinManager_Argument *self, TPLSkinManager in_skinmanager)
{
#ifdef PLSKIN_CONFIG_DEBUG
	slim_memset(self, 0xcc, sizeof(*self)); /* uninitialized value: 0xcc */
#endif
	self->fSkinManager = in_skinmanager;
}

static void
TPLSkinManager_Argument_SetRegisterSkin(TPLSkinManager_Argument *self, slim_int in_compo_type,
										slim_int in_state_flag, slim_int in_id,
										slim_int in_size_from, slim_int in_size_to,
										slim_int in_state_size, TPLSkin in_skin)
{
	self->fOperationCode = PLSKINMANAGER_OPERATION_REGISTERSKIN;
	self->fCompoType = in_compo_type;
	self->fStateFlag = in_state_flag;
	self->fId = in_id;
	self->fSizeFrom = in_size_from;
	self->fSizeTo = in_size_to;
	self->fStateSize = in_state_size;
	self->fSkin = in_skin;
}

static void
TPLSkinManager_Argument_SetUnregisterSkin(TPLSkinManager_Argument *self, TPLSkin in_skin)
{
	self->fOperationCode = PLSKINMANAGER_OPERATION_UNREGISTERSKIN;
	self->fSkin = in_skin;
}

static void
TPLSkinManager_Argument_SetGetSkin(TPLSkinManager_Argument *self, slim_int in_compo_type, slim_int in_state_flag,
								   slim_int in_id, slim_int in_size)
{
	self->fOperationCode = PLSKINMANAGER_OPERATION_GETSKIN;
	self->fCompoType = in_compo_type;
	self->fStateFlag = in_state_flag;
	self->fId = in_id;
	self->fSizeFrom = in_size;
	self->fSizeTo = in_size;
}

static void
TPLSkinManager_Argument_SetPix(TPLSkinManager_Argument *self, slim_pix in_pix)
{
	self->fPix = in_pix;
}

static void
TPLSkinManager_Argument_Finalize(TPLSkinManager_Argument *self)
{
	/* DO NOTHING */
}


/* -- TPLSkin */

#define TPLSkinSeparateInfo_Lock(self) ((iTPLSkinSeparateInfo *)slim_handle_lock((self)))
#define TPLSkinSeparateInfo_Unlock(self) (slim_handle_unlock((self)))
#define TPLSkinSeparateInfo_Locate(self) ((iTPLSkinSeparateInfo *)slim_handle_locate((self)))
#define TPLSkinSeparateInfo_Unlocate(self) (slim_handle_unlocate((self)))
#define TPLSkinSeparateInfo_PeekInt(self,member) (slim_handle_peek_int((self), SLIM_OFFSETOF(iTPLSkinSeparateInfo,member)))

struct iTPLSkinSeparateInfo_ {
	slim_int fX1, fX2;
	slim_int fY1, fY2;
	slim_int fCenterType;
	TColor fCenterColor;
};
typedef struct iTPLSkinSeparateInfo_ iTPLSkinSeparateInfo;
typedef slim_handle TPLSkinSeparateInfo;

enum {
	TPLSKIN_PIXELMAPCACHE_TYPE_PARTIAL = 0,
	TPLSKIN_PIXELMAPCACHE_TYPE_STRETCH,
	TPLSKIN_PIXELMAPCACHE_TYPE_CUSTOM,
	TPLSKIN_PIXELMAPCACHE_TYPES
};

struct iTPLSkinPixelMapCacheInfo_ {
	TWWWPixelMap *fPixelMap;
	slim_int fType;
	union {
		struct {
			TRect fRect;
		} fPartial;
		struct {
			slim_int fWidth;
			slim_int fHeight;
		} fStretch;
		struct {
			slim_int fId;
			slim_int fWidth;
			slim_int fHeight;
		} fCustom;
	} u;
};
typedef struct iTPLSkinPixelMapCacheInfo_ iTPLSkinPixelMapCacheInfo;
typedef slim_vhandle TPLSkinPixelMapCacheInfo;

struct iTPLSkin_ {
	slim_int fType;
	TWWWPixelMap *fPixelMap;
	slim_int fWidth, fHeight;
	TPLSkinSeparateInfo fSeparateInfo;
	slim_pix fPix;
	slim_bool fPixelMapCacheEnabled;
	slim_int fPixelMapCacheInfoArraySize;
	TPLSkinPixelMapCacheInfo fPixelMapCacheInfoArray;
	slim_opaque fAuxData;
	void (*fPixelMapFinalizeProc)(TWWWPixelMap *in_pixelmap);
	void (*fAuxDataFinalizeProc)(slim_opaque in_aux_data);
};
typedef struct iTPLSkin_ iTPLSkin;


TPLSkin
PLSkin_New(void)
{
	TPLSkin skin;
	iTPLSkin *iskin;

	skin = slim_handle_alloc(sizeof(iTPLSkin));
	if (skin){
		iskin = TPLSkin_Locate(skin);
		iskin->fType = PLATE_SKIN_TYPE_NORMAL;
		iskin->fPixelMap = slim_nil;
		iskin->fWidth = 0;
		iskin->fHeight = 0;
		iskin->fSeparateInfo = slim_nil;
		iskin->fPix = slim_pix_nil;
		iskin->fPixelMapCacheEnabled = slim_false;
		iskin->fPixelMapCacheInfoArraySize = 0;
		iskin->fPixelMapCacheInfoArray = slim_nil;
		iskin->fAuxData = slim_nil;
		iskin->fPixelMapFinalizeProc = slim_nil;
		iskin->fAuxDataFinalizeProc = slim_nil;
		TPLSkin_Unlocate(skin);
	}
	return skin;
}

void
TPLSkin_Delete(TPLSkin self)
{
	iTPLSkin *iskin;

	iskin = TPLSkin_Lock(self);
	if (iskin->fSeparateInfo){
		slim_handle_free(iskin->fSeparateInfo);
	}
	if (iskin->fPixelMapCacheInfoArray){
		TPLSkin_Cache_Clear(self);
	}
	if (iskin->fPixelMapFinalizeProc){
		iskin->fPixelMapFinalizeProc(iskin->fPixelMap);
	}
	if (iskin->fAuxDataFinalizeProc){
		iskin->fAuxDataFinalizeProc(iskin->fAuxData);
	}
	TPLSkin_Unlock(self);

	slim_handle_free(self);
}

slim_bool
TPLSkin_SetSeparate(TPLSkin self, slim_int in_x1, slim_int in_x2, slim_int in_y1, slim_int in_y2)
{
	iTPLSkin *iskin;
	iTPLSkinSeparateInfo *iseparateinfo;
	slim_bool ret;

	ret = slim_false;
	iskin = TPLSkin_Lock(self);
	if (!iskin->fSeparateInfo){
		iskin->fSeparateInfo = slim_handle_alloc(sizeof(iTPLSkinSeparateInfo));
	}
	if (iskin->fSeparateInfo){
		iskin->fType = PLATE_SKIN_TYPE_SEPARATE;
		iseparateinfo = TPLSkinSeparateInfo_Locate(iskin->fSeparateInfo);
		iseparateinfo->fX1 = in_x1;
		iseparateinfo->fX2 = iskin->fWidth - in_x2;
		iseparateinfo->fY1 = in_y1;
		iseparateinfo->fY2 = iskin->fHeight - in_y2;
		iseparateinfo->fCenterType = PWS_SKIN_CENTERTYPE_DRAWSKIN;
		iseparateinfo->fCenterColor = SLIM_COLOR_RGB(0, 0, 0);
		TPLSkinSeparateInfo_Unlocate(iskin->fSeparateInfo);
		ret = slim_true;
	}
	TPLSkin_Unlock(self);
	return ret;
}

slim_bool
TPLSkin_SetCenterType(TPLSkin self, slim_int in_center_type, TColor in_center_color)
{
	iTPLSkin *iskin;
	iTPLSkinSeparateInfo *iseparateinfo;
	slim_bool ret;

	ret = slim_false;
	iskin = TPLSkin_Locate(self);
	if (iskin->fSeparateInfo){
		iseparateinfo = TPLSkinSeparateInfo_Locate(iskin->fSeparateInfo);
		iseparateinfo->fCenterType = in_center_type;
		iseparateinfo->fCenterColor = in_center_color;
		TPLSkinSeparateInfo_Unlocate(iskin->fSeparateInfo);
		ret = slim_true;
	}else{
		SLIM_ASSERT_MSG(slim_false, ("TPLSkin_SetCenterType(): this function call after TPLSkin_SetSeparate()"));
	}
	TPLSkin_Unlocate(self);
	return ret;
}

TWWWPixelMap *
TPLSkin_GetPixelMap(TPLSkin self)
{
	return TPLSkin_PeekPtr(self, fPixelMap);
}

void
TPLSkin_SetPixelMap(TPLSkin self, TWWWPixelMap *in_pixmap)
{
	iTPLSkin *iskin;

	iskin = TPLSkin_Locate(self);
	iskin->fPixelMap = in_pixmap;
	if (in_pixmap){
		iskin->fWidth = in_pixmap->fWidth;
		iskin->fHeight = in_pixmap->fHeight;
	}else{
		iskin->fWidth = 0;
		iskin->fHeight = 0;
	}
	TPLSkin_Unlocate(self);
}

void
TPLSkin_GetSrcRect(TPLSkin self, slim_int in_position, TRect *out_rect)
{
	iTPLSkin *iskin;
	iTPLSkinSeparateInfo *iseparateinfo;
	slim_int width, height;
	slim_int x1, x2, y1, y2;
	slim_int x1_width, x2_width, y1_width, y2_width;

	SLIM_ASSERT(out_rect != slim_nil);

	iskin = TPLSkin_Locate(self);
	if (!iskin->fSeparateInfo){
		SLIM_ASSERT(slim_false);
		TPLSkin_Unlocate(self);
		return;
	}
	width = iskin->fWidth;
	height = iskin->fHeight;
	iseparateinfo = TPLSkinSeparateInfo_Locate(iskin->fSeparateInfo);
	x1 = iseparateinfo->fX1;
	x2 = iseparateinfo->fX2;
	y1 = iseparateinfo->fY1;
	y2 = iseparateinfo->fY2;
	TPLSkinSeparateInfo_Unlocate(iskin->fSeparateInfo);
	x1_width = x1;
	x2_width = width - x2;
	y1_width = y1;
	y2_width = height - y2;

	/*
	 *    x1       x2
	 * *----------------*
	 * |  |        |    |
	 * +--+--------+----+ y1
	 * |  |        |    |
	 * |  |        |    |
	 * |  |        |    |
	 * +--+--------+----+ y2
	 * |  |        |    |
	 * |  |        |    |
	 * *----------------*
	 * >--<        >----<
	 * x1_width    x2_width
	 */
	switch (in_position){
	case PLATE_SKIN_POSITION_NORTH_WEST:
		out_rect->fX = 0;
		out_rect->fY = 0;
		out_rect->fHeight = y1_width;
		out_rect->fWidth = x1_width;
		break;
	case PLATE_SKIN_POSITION_NORTH:
		out_rect->fY = 0;
		out_rect->fX = x1;
		out_rect->fWidth = width - (x1_width + x2_width);
		out_rect->fHeight = y1_width;
		break;
	case PLATE_SKIN_POSITION_NORTH_EAST:
		out_rect->fX = x2;
		out_rect->fY = 0;
		out_rect->fWidth = x2_width;
		out_rect->fHeight = y1_width;
		break;
	case PLATE_SKIN_POSITION_WEST:
		out_rect->fX = 0;
		out_rect->fY = y1;
		out_rect->fWidth = x1_width;
		out_rect->fHeight = height - (y1_width + y2_width);
		break;
	case PLATE_SKIN_POSITION_EAST:
		out_rect->fX = x2;
		out_rect->fY = y1;
		out_rect->fWidth = x2_width;
		out_rect->fHeight = height - (y1_width + y2_width);
		break;
	case PLATE_SKIN_POSITION_SOUTH_WEST:
		out_rect->fX = 0;
		out_rect->fY = y2;
		out_rect->fWidth = x1_width;
		out_rect->fHeight = y2_width;
		break;
	case PLATE_SKIN_POSITION_SOUTH:
		out_rect->fY = y2;
		out_rect->fX = x1;
		out_rect->fHeight = y2_width;
		out_rect->fWidth = width - (x1_width + x2_width);
		break;
	case PLATE_SKIN_POSITION_SOUTH_EAST:
		out_rect->fX = x2;
		out_rect->fY = y2;
		out_rect->fWidth = x2_width;
		out_rect->fHeight = y2_width;
		break;
	case PLATE_SKIN_POSITION_WHOLE:
		out_rect->fX = out_rect->fY = 0;
		out_rect->fWidth = width;
		out_rect->fHeight = height;
		break;
	case PLATE_SKIN_POSITION_CENTER:
		out_rect->fX = x1;
		out_rect->fY = y1;
		out_rect->fWidth = width - (x1_width + x2_width);
		out_rect->fHeight = height - (y1_width + y2_width);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	TPLSkin_Unlocate(self);
}

void
TPLSkin_GetDestRect(TPLSkin self, slim_int in_position, TRect *in_bound_rect, TRect *out_rect)
{
	TRect bound;
	iTPLSkin *iskin;
	iTPLSkinSeparateInfo *iseparateinfo;
	slim_int x1, x2, y1, y2;
	slim_int x1_width, x2_width, y1_width, y2_width;

	iskin = TPLSkin_Locate(self);
	if (!iskin->fSeparateInfo){
		SLIM_ASSERT(slim_false);
		TPLSkin_Unlocate(self);
		return;
	}
	iseparateinfo = TPLSkinSeparateInfo_Locate(iskin->fSeparateInfo);
	x1 = iseparateinfo->fX1;
	x2 = iseparateinfo->fX2;
	y1 = iseparateinfo->fY1;
	y2 = iseparateinfo->fY2;
	TPLSkinSeparateInfo_Unlocate(iskin->fSeparateInfo);
	x1_width = x1;
	x2_width = iskin->fWidth - x2;
	y1_width = y1;
	y2_width = iskin->fHeight - y2;
	TRect_SetRect(&bound, in_bound_rect);

	switch (in_position){
	case PLATE_SKIN_POSITION_NORTH_WEST:
		out_rect->fX = bound.fX;
		out_rect->fY = bound.fY;
		out_rect->fWidth = x1_width;
		out_rect->fHeight = y1_width;
		break;
	case PLATE_SKIN_POSITION_NORTH:
		out_rect->fX = bound.fX + x1;
		out_rect->fY = bound.fY;
		out_rect->fWidth = bound.fWidth - (x1_width + x2_width);
		out_rect->fHeight = y1_width;
		break;
	case PLATE_SKIN_POSITION_WEST:
		out_rect->fX = bound.fX;
		out_rect->fY = bound.fY + y1;
		out_rect->fWidth = x1_width;
		out_rect->fHeight = bound.fHeight - (y1_width + y2_width);
		break;
	case PLATE_SKIN_POSITION_NORTH_EAST:
		out_rect->fX = bound.fX + bound.fWidth - x2_width;
		out_rect->fY = bound.fY;
		out_rect->fWidth = x2_width;
		out_rect->fHeight = y1_width;
		break;
	case PLATE_SKIN_POSITION_SOUTH_WEST:
		out_rect->fX = bound.fX;
		out_rect->fY = bound.fY + bound.fHeight - y2_width;
		out_rect->fWidth = x1_width;
		out_rect->fHeight = y2_width;
		break;
	case PLATE_SKIN_POSITION_EAST:
		out_rect->fX = bound.fX + bound.fWidth - x2_width;
		out_rect->fY = bound.fY + y1;
		out_rect->fWidth = x2_width;
		out_rect->fHeight = bound.fHeight - (y1_width + y2_width);
		break;
	case PLATE_SKIN_POSITION_SOUTH:
		out_rect->fX = bound.fX + x1;
		out_rect->fY = bound.fY + bound.fHeight - y2_width;
		out_rect->fWidth = bound.fWidth - (x1_width + x2_width);
		out_rect->fHeight = y2_width;
		break;
	case PLATE_SKIN_POSITION_SOUTH_EAST:
		out_rect->fX = bound.fX + bound.fWidth - x2_width;
		out_rect->fY = bound.fY + bound.fHeight - y2_width;
		out_rect->fWidth = x2_width;
		out_rect->fHeight = y2_width;
		break;
	case PLATE_SKIN_POSITION_CENTER:
		out_rect->fX = bound.fX + x1;
		out_rect->fY = bound.fY + y1;
		out_rect->fWidth = bound.fWidth - (x1_width + x2_width);
		out_rect->fHeight = bound.fHeight - (y1_width + y2_width);
		break;
	case PLATE_SKIN_POSITION_WHOLE:
		TRect_SetRect(out_rect, in_bound_rect);
		break;
	case PLATE_SKIN_POSITION_SKINWHOLE:
		TRect_SetXYWH(out_rect, bound.fX, bound.fY, iskin->fWidth, iskin->fHeight);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	TPLSkin_Unlocate(self);
}

void
TPLSkin_SetType(TPLSkin self, slim_int in_type)
{
	iTPLSkin *iskin;

	iskin = TPLSkin_Locate(self);
	iskin->fType = in_type;
	TPLSkin_Unlocate(self);
}

slim_int
TPLSkin_GetType(TPLSkin self)
{
	iTPLSkin *iskin;
	slim_int type;

	iskin = TPLSkin_Locate(self);
	type = iskin->fType;
	TPLSkin_Unlocate(self);
	return type;
}

void
TPLSkin_GetSkinSize(TPLSkin self, slim_int *out_width, slim_int *out_height)
{
	iTPLSkin *iskin;

	iskin = TPLSkin_Locate(self);
	*out_width = iskin->fWidth;
	*out_height = iskin->fHeight;
	TPLSkin_Unlocate(self);
}

slim_bool
TPLSkin_GetCenterType(TPLSkin self)
{
	iTPLSkin *iskin;
	slim_int center_type;

	iskin = TPLSkin_Locate(self);
	SLIM_ASSERT(iskin->fType == PLATE_SKIN_TYPE_SEPARATE);
	if (iskin->fSeparateInfo){
		center_type = TPLSkinSeparateInfo_PeekInt(iskin->fSeparateInfo, fCenterType);
	}else{
		SLIM_ASSERT(slim_false);
		center_type = -1;
	}
	TPLSkin_Unlocate(self);
	return center_type;
}

TColor
TPLSkin_GetCenterColor(TPLSkin self)
{
	TColor color;
	iTPLSkin *iskin;
	iTPLSkinSeparateInfo *iseparateinfo;

	iskin = TPLSkin_Locate(self);
	SLIM_ASSERT(iskin->fType == PLATE_SKIN_TYPE_SEPARATE);
	if (iskin->fSeparateInfo){
		iseparateinfo = TPLSkinSeparateInfo_Locate(iskin->fSeparateInfo);
		color = iseparateinfo->fCenterColor;
		TPLSkinSeparateInfo_Unlocate(iskin->fSeparateInfo);
	}else{
		SLIM_ASSERT(slim_false);
		color = SLIM_COLOR_RGB(0, 0, 0);
	}
	TPLSkin_Unlocate(self);
	return color;
}

void
TPLSkin_SetAuxData(TPLSkin self, slim_opaque in_aux_data)
{
	iTPLSkin *iskin;

	iskin = TPLSkin_Locate(self);
	iskin->fAuxData = in_aux_data;
	TPLSkin_Unlocate(self);
}

slim_opaque
TPLSkin_GetAuxData(TPLSkin self)
{
	return TPLSkin_PeekOpaque(self, fAuxData);
}

void
TPLSkin_SetPix(TPLSkin self, slim_pix in_pix)
{
	iTPLSkin *iskin;

	iskin = TPLSkin_Locate(self);
	iskin->fPix = in_pix;
	TPLSkin_Unlocate(self);
}

slim_pix
TPLSkin_GetPix(TPLSkin self)
{
	return TPLSkin_PeekPix(self, fPix);
}


/* -- pixelmap cache */

void
TPLSkin_Cache_SetEnabled(TPLSkin self, slim_bool in_cache_enable)
{
	iTPLSkin *iskin;
	slim_bool need_clear;

	iskin = TPLSkin_Locate(self);
	need_clear = (iskin->fPixelMapCacheEnabled && !in_cache_enable) ? slim_true : slim_false;
	iskin->fPixelMapCacheEnabled = in_cache_enable;
	TPLSkin_Unlocate(self);

	if (need_clear){
		TPLSkin_Cache_Clear(self);
	}
}

slim_bool
TPLSkin_Cache_GetEnabled(TPLSkin self)
{
	iTPLSkin *iskin;
	slim_bool enabled;

	iskin = TPLSkin_Locate(self);
	enabled = iskin->fPixelMapCacheEnabled;
	TPLSkin_Unlocate(self);
	return enabled;
}

static slim_bool
TPLSkin_Cache_ExpandInfo(TPLSkin self)
{
	iTPLSkin *iskin;
	slim_bool ret;
	slim_int new_size;

	ret = slim_false;
	iskin = TPLSkin_Lock(self);
	if (iskin->fPixelMapCacheInfoArray){
		SLIM_ASSERT(iskin->fPixelMapCacheInfoArraySize > 0);
		new_size = sizeof(iTPLSkinPixelMapCacheInfo) * (iskin->fPixelMapCacheInfoArraySize + 1);
		ret = slim_vhandle_realloc(iskin->fPixelMapCacheInfoArray, new_size);
	}else{
		SLIM_ASSERT(iskin->fPixelMapCacheInfoArraySize == 0);
		iskin->fPixelMapCacheInfoArray = slim_vhandle_alloc(sizeof(iTPLSkinPixelMapCacheInfo));
		if (iskin->fPixelMapCacheInfoArray){
			ret = slim_true;
		}
	}
	if (ret){
		iskin->fPixelMapCacheInfoArraySize += 1;
	}
	TPLSkin_Unlock(self);
	return ret;
}

slim_bool
TPLSkin_Cache_MakePixelMapPartial(TPLSkin self, TRect *in_partial_rect)
{
	iTPLSkin *iskin;
	iTPLSkinPixelMapCacheInfo *icache_info_head, *icache_info;
	slim_bool ret;
	TWWWPixelMap *pixmap;

	SLIM_ASSERT(TPLSkin_Cache_GetEnabled(self));

	ret = slim_false;
	iskin = TPLSkin_Lock(self);
	SLIM_ASSERT(iskin->fWidth > 0 && iskin->fHeight > 0);
	SLIM_ASSERT(in_partial_rect->fWidth > 0 && in_partial_rect->fHeight > 0);
	SLIM_ASSERT((in_partial_rect->fX + in_partial_rect->fWidth) <= iskin->fWidth);
	SLIM_ASSERT((in_partial_rect->fY + in_partial_rect->fHeight) <= iskin->fHeight);

	pixmap = slim_memory_alloc(sizeof(TWWWPixelMap));
	if (pixmap){
		TWWWPixelMap_Initialize(pixmap, iskin->fPixelMap->fPixelMapClassPool);
		TWWWPixelMap_SetType(pixmap, iskin->fPixelMap->fPixelMapType);
		TWWWPixelMap_SetSize(pixmap, in_partial_rect->fWidth, in_partial_rect->fHeight);
		ret = TWWWPixelMap_AllocPixels(pixmap);
		if (ret){
			TWWWPixelMap_CopyPartialToSameType(iskin->fPixelMap, in_partial_rect->fX, in_partial_rect->fY, pixmap);
		}else{
			TWWWPixelMap_Finalize(pixmap);
			slim_memory_free(pixmap);
			pixmap = slim_nil;
		}
	}
	if (pixmap){
		if (TPLSkin_Cache_ExpandInfo(self)){
			icache_info_head = slim_vhandle_locate(iskin->fPixelMapCacheInfoArray);
			icache_info = &icache_info_head[iskin->fPixelMapCacheInfoArraySize - 1];
			icache_info->fPixelMap = pixmap;
			icache_info->fType = TPLSKIN_PIXELMAPCACHE_TYPE_PARTIAL;
			TRect_SetRect(&icache_info->u.fPartial.fRect, in_partial_rect);
			slim_vhandle_unlocate(iskin->fPixelMapCacheInfoArray);
		}else{
			TWWWPixelMap_Finalize(pixmap);
			slim_memory_free(pixmap);
		}
	}
	TPLSkin_Unlock(self);
	return ret;
}

slim_bool
TPLSkin_Cache_MakePixelMapStretch(TPLSkin self, slim_int in_width, slim_int in_height)
{
	TRect dest_rect, clip_rect;
	TWWWPixelMap *pixmap;
	iTPLSkin *iskin;
	iTPLSkinPixelMapCacheInfo *icache_info_head, *icache_info;
	slim_bool ret;

	SLIM_ASSERT(in_width > 0);
	SLIM_ASSERT(in_height > 0);
	SLIM_ASSERT(TPLSkin_Cache_GetEnabled(self));

	ret = slim_false;
	iskin = TPLSkin_Lock(self);
	if (iskin->fWidth == in_width && iskin->fHeight == in_height){
		TPLSkin_Unlock(self);
		return slim_false;
	}

	pixmap = slim_memory_alloc(sizeof(TWWWPixelMap));
	if (pixmap){
		TWWWPixelMap_Initialize(pixmap, iskin->fPixelMap->fPixelMapClassPool);
		TWWWPixelMap_SetType(pixmap, PLPlate_GetPixelMapSameType(iskin->fPixelMap));
		TWWWPixelMap_SetSize(pixmap, in_width, in_height);
		pixmap->fValidLines = pixmap->fHeight;
		ret = TWWWPixelMap_AllocPixels(pixmap);
		if (ret){
			TRect_SetXYWH(&dest_rect, 0, 0, in_width, in_height);
			TRect_SetRect(&clip_rect, &dest_rect);
			TWWWPixelMap_StretchBltToSameType(iskin->fPixelMap, pixmap, &dest_rect, &clip_rect);
		}else{
			TWWWPixelMap_Finalize(pixmap);
			slim_memory_free(pixmap);
			pixmap = slim_nil;
		}
	}
	if (pixmap){
		if (TPLSkin_Cache_ExpandInfo(self)){
			icache_info_head = slim_vhandle_locate(iskin->fPixelMapCacheInfoArray);
			icache_info = &icache_info_head[iskin->fPixelMapCacheInfoArraySize - 1];
			icache_info->fPixelMap = pixmap;
			icache_info->fType = TPLSKIN_PIXELMAPCACHE_TYPE_STRETCH;
			icache_info->u.fStretch.fWidth = in_width;
			icache_info->u.fStretch.fHeight = in_height;
			slim_vhandle_unlocate(iskin->fPixelMapCacheInfoArray);
		}else{
			TWWWPixelMap_Finalize(pixmap);
			slim_memory_free(pixmap);
		}
	}
	TPLSkin_Unlock(self);
	return slim_false;
}

slim_bool
TPLSkin_Cache_MakePixelMapCustom(TPLSkin self, TWWWPixelMap *in_pixmap, slim_int in_id,
								 slim_int in_width, slim_int in_height)
{
	iTPLSkin *iskin;
	iTPLSkinPixelMapCacheInfo *icache_info_head, *icache_info;

	SLIM_ASSERT(TPLSkin_Cache_GetEnabled(self));

	if (TPLSkin_Cache_ExpandInfo(self)){
		iskin = TPLSkin_Locate(self);
		SLIM_ASSERT(iskin->fWidth > 0 && iskin->fHeight > 0);
		SLIM_ASSERT(in_pixmap->fPixelMapType == iskin->fPixelMap->fPixelMapType
					|| in_pixmap->fPixelMapType == PLPlate_GetPixelMapSameType(iskin->fPixelMap));
		icache_info_head = slim_vhandle_locate(iskin->fPixelMapCacheInfoArray);
		icache_info = &icache_info_head[iskin->fPixelMapCacheInfoArraySize - 1];
		icache_info->fPixelMap = in_pixmap;
		icache_info->fType = TPLSKIN_PIXELMAPCACHE_TYPE_CUSTOM;
		icache_info->u.fCustom.fId = in_id;
		icache_info->u.fCustom.fWidth = in_width;
		icache_info->u.fCustom.fHeight = in_height;
		slim_vhandle_unlocate(iskin->fPixelMapCacheInfoArray);
		TPLSkin_Unlocate(self);
		return slim_true;
	}else{
		return slim_false;
	}
}

TWWWPixelMap *
TPLSkin_Cache_GetPixelMapPartial(TPLSkin self, TRect *in_partial_rect)
{
	TWWWPixelMap *pixmap;
	iTPLSkin *iskin;
	iTPLSkinPixelMapCacheInfo *icache_info;
	slim_int i;

	pixmap = slim_nil;
	iskin = TPLSkin_Locate(self);
	if (iskin->fPixelMapCacheInfoArray){
		icache_info = slim_vhandle_locate(iskin->fPixelMapCacheInfoArray);
		for (i = 0; i < iskin->fPixelMapCacheInfoArraySize; i++){
			if (icache_info->fType == TPLSKIN_PIXELMAPCACHE_TYPE_PARTIAL){
				if (TRect_IsEqual(&icache_info->u.fPartial.fRect, in_partial_rect)){
					pixmap = icache_info->fPixelMap;
					break;
				}
			}
			icache_info += 1;
		}
		slim_vhandle_unlocate(iskin->fPixelMapCacheInfoArray);
	}
	TPLSkin_Unlocate(self);
	return pixmap;
}

TWWWPixelMap *
TPLSkin_Cache_GetPixelMapStretch(TPLSkin self, slim_int in_width, slim_int in_height)
{
	TWWWPixelMap *pixmap;
	iTPLSkin *iskin;
	iTPLSkinPixelMapCacheInfo *icache_info;
	slim_int i;

	pixmap = slim_nil;
	iskin = TPLSkin_Locate(self);
	if (iskin->fPixelMapCacheInfoArray){
		icache_info = slim_vhandle_locate(iskin->fPixelMapCacheInfoArray);
		for (i = 0; i < iskin->fPixelMapCacheInfoArraySize; i++){
			if (icache_info->fType == TPLSKIN_PIXELMAPCACHE_TYPE_STRETCH){
				if (icache_info->u.fStretch.fWidth == in_width
					&& icache_info->u.fStretch.fHeight == in_height){
					pixmap = icache_info->fPixelMap;
					break;
				}
			}
			icache_info += 1;
		}
		slim_vhandle_unlocate(iskin->fPixelMapCacheInfoArray);
	}
	TPLSkin_Unlocate(self);
	return pixmap;
}

TWWWPixelMap *
TPLSkin_Cache_GetPixelMapCustom(TPLSkin self, slim_int in_id, slim_int in_width, slim_int in_height)
{
	TWWWPixelMap *pixmap;
	iTPLSkin *iskin;
	iTPLSkinPixelMapCacheInfo *icache_info;
	slim_int i;

	pixmap = slim_nil;
	iskin = TPLSkin_Locate(self);
	if (iskin->fPixelMapCacheInfoArray){
		icache_info = slim_vhandle_locate(iskin->fPixelMapCacheInfoArray);
		for (i = 0; i < iskin->fPixelMapCacheInfoArraySize; i++){
			if (icache_info->fType == TPLSKIN_PIXELMAPCACHE_TYPE_CUSTOM){
				if (icache_info->u.fCustom.fId == in_id
					&& icache_info->u.fCustom.fWidth == in_width
					&& icache_info->u.fCustom.fHeight == in_height){
					pixmap = icache_info->fPixelMap;
					break;
				}
			}
			icache_info += 1;
		}
		slim_vhandle_unlocate(iskin->fPixelMapCacheInfoArray);
	}
	TPLSkin_Unlocate(self);
	return pixmap;
}

void
TPLSkin_Cache_Clear(TPLSkin self)
{
	iTPLSkin *iskin;
	iTPLSkinPixelMapCacheInfo *icache_info;
	slim_int i;

	iskin = TPLSkin_Lock(self);
	if (iskin->fPixelMapCacheInfoArray){
		icache_info = slim_vhandle_lock(iskin->fPixelMapCacheInfoArray);
		for (i = 0; i < iskin->fPixelMapCacheInfoArraySize; i++){
			TWWWPixelMap_Finalize(icache_info->fPixelMap);
			slim_memory_free(icache_info->fPixelMap);
			icache_info->fPixelMap = slim_nil;
			icache_info += 1;
		}
		slim_vhandle_unlock(iskin->fPixelMapCacheInfoArray);
		slim_vhandle_free(iskin->fPixelMapCacheInfoArray);
	}
	iskin->fPixelMapCacheInfoArray = slim_nil;
	iskin->fPixelMapCacheInfoArraySize = 0;
	TPLSkin_Unlock(self);
}


/* -- finalize proc */

void
TPLSkin_SetPixelMapFinalizeProc(TPLSkin self, void (*in_pixelmap_finalize_proc)(TWWWPixelMap *in_pixmap))
{
	iTPLSkin *iskin;

	iskin = TPLSkin_Locate(self);
	iskin->fPixelMapFinalizeProc = in_pixelmap_finalize_proc;
	TPLSkin_Unlocate(self);
}

void
TPLSkin_SetAuxDataFinalizeProc(TPLSkin self, void (*in_aux_data_finalize_proc)(slim_opaque in_aux_data))
{
	iTPLSkin *iskin;

	iskin = TPLSkin_Locate(self);
	iskin->fAuxDataFinalizeProc = in_aux_data_finalize_proc;
	TPLSkin_Unlocate(self);
}


/* -- Unit test */

#ifdef SLIM_CONFIG_DEBUG

slim_bool
PLSkinManager_UnitTest(void)
{
#ifdef PLSKIN_CONFIG_DEBUG
	TPLSkinManager skinmanager;
	TPLSkin skin, skin1, skin2, skin3;
	iTPLSkinManager *iskinmanager;
	slim_bool ret;
	slim_int assertion_failed_count;
	slim_int i, j, k, m;
	slim_int tick1, tick2, tick3;
	slim_int total_size, longest_size;
	slim_int mem1, mem2;
	slim_int mi, mj, mk, mm;

	SLIM_DP(("- PLSkinManager_UnitTest(): start"));
	skinmanager = PLSkinManager_New();
	if (!skinmanager){
		return slim_false;
	}
	if (!TPLSkinManager_Initialize(skinmanager)){
		TPLSkinManager_Delete(skinmanager);
		return slim_false;
	}
	assertion_failed_count = 0;
	skin1 = PLSkin_New();
	skin2 = PLSkin_New();
	skin3 = PLSkin_New();
	ret = slim_true;
	ret = ret && TPLSkinManager_RegisterSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 1, 1, skin1);
	ret = ret && TPLSkinManager_RegisterSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 2, 3, skin2);
	ret = ret && TPLSkinManager_RegisterSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 3, 5, skin3);
	if (ret){
		SLIM_ASSERT(skin1 == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 0) || !++assertion_failed_count);
		SLIM_ASSERT(skin1 == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 1) || !++assertion_failed_count);
		SLIM_ASSERT(skin2 == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 2) || !++assertion_failed_count);
		SLIM_ASSERT(skin2 == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 3) || !++assertion_failed_count);
		SLIM_ASSERT(skin3 == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 4) || !++assertion_failed_count);
		SLIM_ASSERT(slim_nil == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 1, 0) || !++assertion_failed_count);
		SLIM_ASSERT(slim_nil == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_FOCUSED, 0, 0) || !++assertion_failed_count);
		SLIM_ASSERT(slim_nil == TPLSkinManager_GetSkin(skinmanager, 1, PWS_STATEFLAG_NORMAL, 0, 0) || !++assertion_failed_count);
		TPLSkinManager_UnregisterSkin(skinmanager, skin1);
		SLIM_ASSERT(skin2 == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 0) || !++assertion_failed_count);
		SLIM_ASSERT(skin2 == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 3) || !++assertion_failed_count);
		SLIM_ASSERT(skin3 == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 8) || !++assertion_failed_count);
		TPLSkinManager_UnregisterSkin(skinmanager, skin2);
		SLIM_ASSERT(skin3 == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 0) || !++assertion_failed_count);
		SLIM_ASSERT(skin3 == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 3) || !++assertion_failed_count);
		SLIM_ASSERT(skin3 == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 5) || !++assertion_failed_count);
		TPLSkinManager_UnregisterSkin(skinmanager, skin3);
		SLIM_ASSERT(slim_nil == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 0) || !++assertion_failed_count);
		SLIM_ASSERT(slim_nil == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 3) || !++assertion_failed_count);
		SLIM_ASSERT(slim_nil == TPLSkinManager_GetSkin(skinmanager, 0, PWS_STATEFLAG_NORMAL, 0, 5) || !++assertion_failed_count);
	}else{
		SLIM_ASSERT_MSG(slim_false, ("*************** Register failed!"));
	}
	TPLSkin_Delete(skin1);
	TPLSkin_Delete(skin2);
	TPLSkin_Delete(skin3);

	TPLSkinManager_Finalize(skinmanager);
	TPLSkinManager_Delete(skinmanager);


	mi = 10, mj = 20, mk = 10, mm = 10;
	SLIM_DP(("-- Stress test start: %d nodes", mi*mj*mk*mm));

	slim_memory_get_free_size(&total_size, &longest_size);
	mem1 = total_size;
	skinmanager = PLSkinManager_New();
	if (!skinmanager){
		return slim_false;
	}
	if (!TPLSkinManager_Initialize(skinmanager)){
		TPLSkinManager_Delete(skinmanager);
		return slim_false;
	}
	tick1 = slimGetTickCountPeer();
	ret = slim_true;
	for (i = 0; i < mi; i++){	/* compo */
		for (j = 0; j < mj; j++){ /* state */
			for (k = 0; k < mk; k++){ /* Id */
				for (m = 0; m < mm; m++){ /* Size */
					skin = PLSkin_New();
					if (skin){
						ret = ret && TPLSkinManager_RegisterSkin(skinmanager, i, j, k, m, m, skin);
					}
				}
			}
		}
	}
	tick2 = slimGetTickCountPeer();
	SLIM_DP(("--- Start test:TPLSkinManager_RegisterSkin(): tick = %d", tick2 - tick1));

	slim_memory_get_free_size(&total_size, &longest_size);
	SLIM_DP(("-- memory used: %d kb", (mem1 - total_size) / 1024));
	if (ret){
		for (i = 0; i < mi; i++){	/* compo */
			for (j = 0; j < mj; j+=2){ /* state */
				for (k = 0; k < mk; k++){ /* Id */
					for (m = 0; m < (mm*3); m++){ /* Size */
						skin = TPLSkinManager_GetSkin(skinmanager, i, j, k, 200);
						SLIM_ASSERT(skin != slim_nil);
					}
				}
			}
		}
		for (i = 0; i < mi; i++){	/* compo */
			for (j = 0; j < mj; j+=2){ /* state */
				for (k = 0; k < mk; k++){ /* Id */
					for (m = 0; m < mm && ret; m++){ /* Size */
						skin = TPLSkinManager_GetSkin(skinmanager, i, j, k, m);
						if (skin){
							TPLSkinManager_UnregisterSkin(skinmanager, skin);
							TPLSkin_Delete(skin);
						}else{
							SLIM_ASSERT(slim_false);
							ret = slim_false;
							break;
						}
					}
				}
			}
			for (j = 1; j < mj; j+=2){ /* state */
				for (k = 0; k < mk; k++){ /* Id */
					for (m = 0; m < mm && ret; m++){ /* Size */
						skin = TPLSkinManager_GetSkin(skinmanager, i, j, k, m);
						if (skin){
							TPLSkinManager_UnregisterSkin(skinmanager, skin);
							TPLSkin_Delete(skin);
						}else{
							SLIM_ASSERT(slim_false);
							ret = slim_false;
							break;
						}
					}
				}
			}
		}
	}

	SLIM_ASSERT(ret == slim_true);
	tick3 = slimGetTickCountPeer();
	SLIM_DP(("--- finish test:TPLSkinManager_GetSkin()/UnregisterSkin(): tick = %d", tick3 - tick2));
	SLIM_DP(("-- Stress test finish: whole tick = %d", tick3 - tick1));

	iskinmanager = TPLSkinManager_Lock(skinmanager);
	SLIM_ASSERT(TTree_Items(&iskinmanager->fTree) == 1 || !++assertion_failed_count);
	TPLSkinManager_Unlock(skinmanager);

	TPLSkinManager_Finalize(skinmanager);
	TPLSkinManager_Delete(skinmanager);

	slim_memory_get_free_size(&total_size, &longest_size);
	mem2 = total_size;
	SLIM_ASSERT_MSG(mem1 == mem2, ("********************* Memory leak found!"));

	SLIM_DP(("-- PLSkinManager_UnitTest() returned %d : Test passed %d / %d", ret, 18 - assertion_failed_count, 18));
	if (ret && assertion_failed_count == 0){
		SLIM_DP(("-- PLSkinManager_UnitTest(): Test Successful!"));
	}
	SLIM_DP(("- PLSkinManager_UnitTest(): finish"));
	return ret;
#else
	return slim_true;
#endif	/* PLSKIN_CONFIG_DEBUG */
}

#endif	/* SLIM_CONFIG_DEBUG */


#endif
