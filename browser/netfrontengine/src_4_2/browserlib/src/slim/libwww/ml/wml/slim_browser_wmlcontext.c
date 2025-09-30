/*
	slim_browser_wmlcontext.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/ml/wml/wmlctx.h>
#include <slim/www/ml/wml/wml.h>

#ifdef SLIM_CONFIG_USE_WML
/*
 * TWMLVariable
 */

static void
TWMLVariable_Tidy(TWMLVariable *self)
{
	self->fNext = (slim_opaque)slim_nil;
	if( self->fName != slim_nil )
		TString_Delete( self->fName );

	if( self->fValue != slim_nil )
		TString_Delete( self->fValue );
}

/*
 * TWMLVarTable
 */

static slim_opaque
get_key_proc( void *in_locked_item )
{
	TWMLVariable *item = (TWMLVariable *)in_locked_item;

	return (slim_opaque)item->fName;
}

static slim_int
item_hash_proc(slim_opaque in_keycoll, slim_opaque in_key_item)
{
	return TString_Hash( (TString)in_key_item );
}

static slim_int
ext_hash_proc(slim_opaque in_ext_key_item)
{
	slim_split_ss *ss = (slim_split_ss *)in_ext_key_item;
	return slim_ss_hash(ss->s, ss->len);
}

static slim_bool
equal_proc(slim_opaque in_keycoll, slim_opaque in_key_item, slim_opaque in_ext_key_item, slim_int in_fullhash )
{
	slim_split_ss *ss = (slim_split_ss *)in_ext_key_item;
	return TString_EqualSS((TString)in_key_item, ss->s, ss->len);
}

static void *
lock_item_proc(slim_opaque in_itemcoll, slim_opaque in_item)
{
	slim_pix pix = (slim_pix)in_item;
	TSpecList *list = (TSpecList *)in_itemcoll;

	return TSpecList_LockItem(list, pix);
}

static void
unlock_item_proc(slim_opaque in_itemcoll, slim_opaque in_item)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
	TSpecList_UnlockItem( (TSpecList *)in_itemcoll, (slim_pix)in_item );
#else
	slim_pix pix = (slim_pix)in_item;
	TSpecList *list = (TSpecList *)in_itemcoll;

	TSpecList_UnlockItem( list, pix );
#endif	
}

static slim_bool
TWMLVarTable_Init(TWMLVarTable *self, TSpecList *in_var_list)
{
	self->fRefCount = 1;
	THash_Initialize( &self->fHash, SLIM_WMLCTX_VARTABLE_SIZE,
			  SLIM_OFFSETOF(TWMLVariable, fNext),
			  (slim_opaque)in_var_list,
			  (slim_opaque)slim_nil,
			  get_key_proc,
			  item_hash_proc, ext_hash_proc,
			  equal_proc,
			  lock_item_proc, unlock_item_proc,
			  self->fTable );
	return slim_true;
}

static void
TWMLVarTable_Tidy(TWMLVarTable *self)
{
	TWMLVariable *item;
	TSpecList *list = (TSpecList *)self->fHash.fItemColl;
	slim_int i;
	slim_pix cur, next;
	
	for(i=0; i < SLIM_WMLCTX_VARTABLE_SIZE; i++){
		cur = (slim_pix)self->fTable[i];
		while(cur){
			item = TSpecList_LockItem(list, cur);
			next = (slim_pix)item->fNext;
			TWMLVariable_Tidy(item);
			TSpecList_UnlockItem(list, cur);
			TSpecList_Remove(list, cur);
			cur = next;
		}
	}
	THash_Finalize(&self->fHash);
}

static slim_bool
TWMLVarTable_Set(TWMLVarTable *self, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len )
{
	slim_pix pix;
	slim_int hash;
	slim_bool ok;
	TSpecList *list = (TSpecList *)self->fHash.fItemColl;
	slim_split_ss ss;
	TWMLVariable *item, new_item;

	SLIM_SPLIT_SS_SET(ss, in_name, in_name_len);
	pix = (slim_pix)THash_Find1(&self->fHash, (slim_opaque)&ss, &hash );
	if(pix){
		item = TSpecList_LockItem(list, pix);
		ok = (TString_SetSS(item->fValue, in_val, in_val_len) != slim_nil);
		TSpecList_UnlockItem(list, pix);
		return ok;
	}
	/* new variable */
	new_item.fName = String_NewSS(in_name, in_name_len);
	if(!new_item.fName)
		return slim_false;
	new_item.fValue = String_NewSS(in_val, in_val_len);
	if(!new_item.fValue){
		TString_Delete(new_item.fName);
		return slim_false;
	}
	pix = TSpecList_Append(list, &new_item );
	if(!pix){
		TString_Delete(new_item.fName);
		TString_Delete(new_item.fValue);
		return slim_false;
	}
	item = TSpecList_LocateItem(list, pix);
	THash_Insert1(&self->fHash, (slim_opaque)pix, (slim_opaque)item, hash);
	TSpecList_UnlocateItem(list, pix);
	return slim_true;
}

/* NOTE: the returned TString MUST BE deleted  */
static TString
TWMLVarTable_Get(TWMLVarTable *self, slim_char *in_name, slim_int in_name_len )
{
	slim_opaque pix;
	slim_int hash;
	TString val;
	slim_split_ss ss;
	TWMLVariable *item;

	SLIM_SPLIT_SS_SET(ss, in_name, in_name_len);
	pix = THash_Find1(&self->fHash, (slim_opaque)&ss, &hash );

	if(!pix){
		return String_NewSS(slim_nil, 0);
	}

	item = lock_item_proc(self->fHash.fItemColl, pix);
	val = String_NewTS(item->fValue);
	unlock_item_proc(self->fHash.fItemColl, pix);
	return val;
}

static void
TWMLVarTable_ClearAll(TWMLVarTable *self)
{
	slim_int refcount;
	TSpecList * list = (TSpecList *)self->fHash.fItemColl;
	refcount = self->fRefCount;
	TWMLVarTable_Tidy( self );
	TWMLVarTable_Init( self, list );
	self->fRefCount = refcount;
}

static TWMLVarTable *
WMLVarTable_New(TSpecList *in_item_coll)
{
	TWMLVarTable *self;
	self = slim_memory_alloc(sizeof(*self));
	if(!self)
		return slim_nil;
	if(!TWMLVarTable_Init(self, in_item_coll)){
		slim_memory_free(self);
		return slim_nil;
	}
	return self;
}

static void
TWMLVarTable_Delete(TWMLVarTable *self)
{
	TWMLVarTable_Tidy(self);
	slim_memory_free(self);
}

void
TWMLVarTable_UseX(TWMLVarTable *self, slim_bool in_use)
{
	self->fRefCount += (in_use ? 1 : -1);
	SLIM_ASSERT(self->fRefCount >= 0);
	if(self->fRefCount > 0)
		return;

	TWMLVarTable_Delete(self);
}

/*
 * TWMLContext
 */

slim_bool
TWMLContext_IsLoop(TWMLContext *self)
{
	slim_int max;
	max = self->fClass->fMaxLoopCount;
	return (max > 0 && self->fLoopCount > max); 
}

slim_opaque
TWMLContext_SetGetVarX(TWMLContext *self, slim_int in_charset, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len, slim_bool in_pending, slim_int in_get)
{
	TWMLVarTable *table;
	slim_opaque result;
	if(in_pending){
		table = &self->fPendingVarTable;
	}else{
		if(!self->fCurrentVarTable)
			return slim_nil;
		table = self->fCurrentVarTable;
	}
	if(in_get){
		result = (slim_opaque)TWMLVarTable_Get(table, in_name, in_name_len);
	}else{
		result = (slim_opaque)TWMLVarTable_Set(table, in_name, in_name_len, in_val, in_val_len);
	}
	return result;
}

void
TWMLContext_NextContentIsNotWML(TWMLContext *self)
{
	TWMLContext_ClearBackByError(self);
	TWMLContext_ClearLoopCount(self);
	self->fLastTrigger = SLIM_WMLTRANSIT_TRIGGER_UNKNOWN;
	self->fLastAction = SLIM_WMLTRANSIT_ACTION_UNKNOWN;

}
void
TWMLContext_Renovate(TWMLContext *self)
{
	self->fFlag |= SLIM_WMLCTX_FLAG_RENOVATE;
	self->fLastAction = SLIM_WMLTRANSIT_ACTION_RENOVATE;
}


void
TWMLContext_SetCurrentVarTable(TWMLContext *self, TWMLVarTable *in_table)
{
	if(in_table){
		TWMLVarTable_Use(in_table);
	}
	if(self->fCurrentVarTable){
		TWMLVarTable_Disuse(self->fCurrentVarTable);
	}
	self->fCurrentVarTable = in_table;
}

slim_bool
TWMLContext_NewContext( TWMLContext *self )
{
	TWMLVarTable *table;
	table = WMLVarTable_New(&self->fVariableList);
	if(!table)
		return slim_false;
	TWMLContext_SetCurrentVarTable(self, table);
	TWMLVarTable_Disuse(table);
	return slim_true;
}

void
TWMLContext_ClearPendingVar(TWMLContext *self)
{
	TWMLVarTable_ClearAll(&self->fPendingVarTable);
}

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
void
TWMLContext_ClearCurrentVar(TWMLContext *self)
{
	TWMLVarTable_ClearAll(self->fCurrentVarTable);
}
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

void
TWMLContext_MergePendingVar( TWMLContext *self )
{
	slim_int i;
	slim_bool ok;
	slim_pix cur, next;

	for( i=0; i<SLIM_WMLCTX_VARTABLE_SIZE; i++ ){
		TWMLVariable *item;
		cur = (slim_pix)self->fPendingVarTable.fTable[i];
		while(cur){
			item = TSpecList_LockItem(&self->fVariableList, cur);
			next = (slim_pix)item->fNext;
			ok = TWMLVarTable_Set(self->fCurrentVarTable, TString_Lock(item->fName), TString_Length(item->fName), TString_Lock(item->fValue), TString_Length(item->fValue));
			TString_Unlock(item->fName);
			TString_Unlock(item->fValue);
			TSpecList_UnlockItem(&self->fVariableList, cur);
			if(!ok)
				goto exit_loop;
			cur = next;
		}
	}
exit_loop:
	TWMLVarTable_ClearAll(&self->fPendingVarTable);
}

void
TWMLContext_Tidy( TWMLContext *self )
{
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	/*
	 * WMLScript TODO-Future: Tidy WMLScript specific members here in future.
	 * Finalization is done in TBrowser_WP_Finalize now.
	 */
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	TWMLContext_SetCurrentVarTable(self, slim_nil);
	TWMLVarTable_Tidy(&self->fPendingVarTable);
	SLIM_ASSERT(TSpecList_Length(&self->fVariableList) == 0);
	TSpecList_Finalize(&self->fVariableList);
}

slim_bool
TWMLContext_Init( TWMLContext *self, TWMLContextClass *in_class)
{
	self->fClass = in_class;
	self->fFlag = SLIM_FLAG_NONE;
	self->fLoopCount = 0;
	self->fLastTrigger = SLIM_WMLTRANSIT_TRIGGER_UNKNOWN;
	self->fLastAction = SLIM_WMLTRANSIT_ACTION_UNKNOWN;
	self->fCurrentVarTable = slim_nil;

	if(!TSpecList_Initialize(&self->fVariableList, sizeof(TWMLVariable)))
		return slim_false;
	if(!TWMLVarTable_Init(&self->fPendingVarTable, &self->fVariableList))
		goto error0;
	/* prepare initial vartable */
	if(!TWMLContext_NewContext(self))
		goto error1;

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	/*
	 * WMLScript TODO-Future: Initialize WMLScript specific members here in future.
	 * Initialization is done in TBrowser_WP_Initialize now.
	 */
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

	return slim_true;

error1:
	TWMLVarTable_Tidy(&self->fPendingVarTable);
error0:
	TSpecList_Finalize(&self->fVariableList);
	return slim_false;
}

void
WMLContext_Initialize(TWMLContextClass *in_class)
{
	in_class->fMaxLoopCount = -1;
}

static TWMLContext *
WMLContext_New(TWMLContextClass *in_class)
{
	TWMLContext *self;

	self = slim_memory_alloc(sizeof(*self));
	if(!self)
		return slim_nil;
	if(!TWMLContext_Init(self, in_class)){
		slim_memory_free(self);
		return slim_nil;
	}
	return self;
}

static void
TWMLContext_Delete(TWMLContext *self)
{
	TWMLContext_Tidy(self);
	slim_memory_free(self);
}

/*
 * BrowserWindow
 */
typedef struct TWinLocalParam_WMLCtx_ TWinLocalParam_WMLCtx;
struct TWinLocalParam_WMLCtx_ {
	TBRLocalParam fBase;
	TWMLContext *fCtx;
};

static void
TWinLocalParam_WMLCtx_Tidy(TBRLocalParam *base)
{
	TWinLocalParam_WMLCtx *self = (TWinLocalParam_WMLCtx *)base;
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	/*
	 * TWMLScript has a reference to TBrowserWindow that contains this TBRLocalParam.
	 * You must call WMLScript_Tidy to delete the reference.
	 */
	if (!WMLScript_IsKilled()) {
		WMLScript_Tidy();
	}
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	TWMLContext_Delete(self->fCtx);
}


TWMLContext *
TBrowserWindow_WMLContext(TBrowserWindow *self)
{
	slim_pix pix;
	TWMLContext *ctx;
	TWinLocalParam_WMLCtx *param, new_param;

	pix = TBrowserWindow_FindLocalParam(self, SLIM_WINLCPRM_WMLCTX);
	if(pix){
		param = (TWinLocalParam_WMLCtx *)TBrowser_LocateLocalParam(self->fApp, pix);
		ctx = param->fCtx;
		TBrowser_UnlocateLocalParam(self->fApp, pix);
		return ctx;
	}

	ctx = WMLContext_New(&self->fApp->fWMLContextClass);
	if(!ctx)
		return slim_nil;

	TBRLocalParam_Init(&new_param.fBase, SLIM_WINLCPRM_WMLCTX, TWinLocalParam_WMLCtx_Tidy);
	new_param.fCtx = ctx;
	if(!TBrowserWindow_AppendLocalParam(self, &new_param.fBase, sizeof(new_param))){
		TBRLocalParam_Tidy(&new_param.fBase);
		return slim_nil;
	}
	return ctx;
}
#endif /* SLIM_CONFIG_USE_WML */
