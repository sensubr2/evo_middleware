/*
	loom_dom_webstorage.c
	Copyright(c) 2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/www/webstorage.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/dombind.h>


#ifdef  SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_USE_WEBSTORAGE

/* TWebStorageObject */

typedef struct TWebStorageObject_ProcTable_ TWebStorageObject_ProcTable;

#define WEBSTORAGEOBJECT_COMMON_MEMBERS		\
	slim_int fType;							\
	slim_opaque fAppHandle;					\
	SLIM_ROM TWebStorageObject_ProcTable *fProcTable;					\

struct iTWebStorageObject_ {
	WEBSTORAGEOBJECT_COMMON_MEMBERS
};
typedef struct iTWebStorageObject_ iTWebStorageObject;
typedef struct iTWebStorageObject_ **TWebStorageObject;


/* TLocalStorageObject */

struct iTLocalStorageObject_ {
	WEBSTORAGEOBJECT_COMMON_MEMBERS
	jsbFString *fString;
	TDOMValue fDOMValue;
};
typedef struct iTLocalStorageObject_ iTLocalStorageObject;
typedef struct iTLocalStorageObject_ **TLocalStorageObject;

enum {
	SLIM_LOCALSTORAGE_STATE_NONE = JS_FRAME_USERSTATE_INIT,
	SLIM_LOCALSTORAGE_STATE_CALL,
	SLIM_LOCALSTORAGE_STATE_CALL2,
	SLIM_LOCALSTORAGE_STATE_CALL3,
	SLIM_LOCALSTORAGE_STATE_CALL4,
	SLIM_LOCALSTORAGE_STATE_RETURNVALUE,
	SLIM_LOCALSTORAGE_STATE_RETURN,
	SLIM_LOCALSTORAGE_STATES
};

/* TSessionStorageObject */

typedef struct iTSessionStorageHolder_ **TSessionStorageHolder;

struct iTSessionStorageObject_ {
	WEBSTORAGEOBJECT_COMMON_MEMBERS
};
typedef struct iTSessionStorageObject_ iTSessionStorageObject;
typedef struct iTSessionStorageObject_ **TSessionStorageObject;

/* TSessionStorageHolder */

#ifndef SLIM_WEBSTORAGE_PREF_SESSION_HASH_TABLE_SIZE
/* prime number */
#define SLIM_WEBSTORAGE_PREF_SESSION_HASH_TABLE_SIZE	(251)
#endif/* SLIM_WEBSTORAGE_PREF_SESSION_HASH_TABLE_SIZE */


struct iTSessionStorageHolder_ {
	TURLString fSOPURL;
	TSpecList fList; /* TSessionStorageItem */
	THash fHash;
	slim_opaque fHashTable[SLIM_WEBSTORAGE_PREF_SESSION_HASH_TABLE_SIZE];
};
typedef struct iTSessionStorageHolder_ iTSessionStorageHolder;

#define TSessionStorageHolder_SOPURL(self)	((TURLString)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTSessionStorageHolder, fSOPURL)))

struct TSessionStorageItem_ {
	slim_opaque fHashNext;
	slim_int fHashValue;
	TDOMValue fKey;
	TDOMValue fValue;
};
typedef struct TSessionStorageItem_ TSessionStorageItem;

struct TSessionStorageHolderItem_ {
	TSessionStorageHolder fHolder;
};
typedef struct TSessionStorageHolderItem_ TSessionStorageHolderItem;

/* BRLocalParam */

SLIM_ROM slim_byte cSlim_WebStorage_LCPRM = 0;
#define SLIM_BRLCPRM_WEBSTORAGE (SLIM_BRLCPRM_USER_start + (slim_int)&(cSlim_WebStorage_LCPRM))

struct TBRLocalParam_WebStorage_ {
	TBRLocalParam fBase;
	slim_int fLocalStorageMutex;
};
typedef struct TBRLocalParam_WebStorage_ TBRLocalParam_WebStorage;

SLIM_ROM slim_byte cSlim_WebStorage_LCPRM_WINDOW = 0;
#define SLIM_BRLCPRM_WEBSTORAGEWINDOW (SLIM_BRLCPRM_USER_start + (slim_int)&(cSlim_WebStorage_LCPRM_WINDOW))

struct TBRLocalParam_WebStorageWindow_ {
	TBRLocalParam fBase;
	TScriptEngineClass *fScriptEngineClass;
	/* SessionStorage is not used by small amount of sites in normal case.
	   So not using hash table. */
	TSpecList fList; /* TSessionStorageHolderItem */
};
typedef struct TBRLocalParam_WebStorageWindow_ TBRLocalParam_WebStorageWindow;



/* ProcTable */

typedef slim_bool (*TWebStorageObject_InitializeProc)(TWebStorageObject self, TScriptEngineClass *in_class, TDOMBindClass *in_bind_class, TBrowserPane *in_pane, slim_opaque in_app_handle);
typedef void (*TWebStorageObject_FinalizeProc)(TWebStorageObject self, TScriptEngineClass *in_engine_class);
typedef slim_int (*TWebStorageObject_LengthProc)(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle, TURLString in_sop_url, slim_int *out_len);
typedef slim_int (*TWebStorageObject_KeyProc)(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle, slim_int in_index, TURLString in_sop_url, TDOMValue *out_key);
typedef slim_int (*TWebStorageObject_GetItemProc)(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle, TDOMValue *in_key, TURLString in_sop_url, TDOMValue *out_value);
typedef slim_int (*TWebStorageObject_SetRemoveItemProc)(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle, TDOMValue *in_key, TDOMValue *in_value, TURLString in_sop_url);
typedef slim_int (*TWebStorageObject_ClearProc)(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle, TURLString in_sop_url);

struct TWebStorageObject_ProcTable_ {
	TWebStorageObject_InitializeProc fInitializeProc;
	TWebStorageObject_FinalizeProc fFinalizeProc;
	TWebStorageObject_LengthProc fLengthProc;
	TWebStorageObject_KeyProc fKeyProc;
	TWebStorageObject_GetItemProc fGetItemProc;
	TWebStorageObject_SetRemoveItemProc fSetRemoveItemProc;
	TWebStorageObject_ClearProc fClearProc;
};

#define TWebStorageObject_Initialize(self, in_class, in_bind_class, in_pane, in_app_handle)	(TWebStorageObject_ProcTable(self)->fInitializeProc((self), (in_class), (in_bind_class), (in_pane), (in_app_handle)))
#define TWebStorageObject_Finalize(self, in_engine_class)	(TWebStorageObject_ProcTable(self)->fFinalizeProc((self), (in_engine_class)))
#define TWebStorageObject_Length(self, in_engine, in_pane, in_app_handle, in_sop_url, out_len)	(TWebStorageObject_ProcTable(self)->fLengthProc((self), (in_engine), (in_pane), (in_app_handle), (in_sop_url), (out_len)))
#define TWebStorageObject_Key(self, in_engine, in_pane, in_app_handle, in_index, in_sop_url, out_key)		(TWebStorageObject_ProcTable(self)->fKeyProc((self), (in_engine), (in_pane), (in_app_handle), (in_index), (in_sop_url), (out_key)))
#define TWebStorageObject_GetItem(self, in_engine, in_pane, in_app_handle, in_key, in_sop_url, out_value)	(TWebStorageObject_ProcTable(self)->fGetItemProc((self), (in_engine), (in_pane), (in_app_handle), (in_key), (in_sop_url), (out_value)))
#define TWebStorageObject_SetRemoveItem(self, in_engine, in_pane, in_app_handle, in_key, in_value, in_sop_url)	(TWebStorageObject_ProcTable(self)->fSetRemoveItemProc((self), (in_engine), (in_pane), (in_app_handle), (in_key), (in_value), (in_sop_url)))
#define TWebStorageObject_Clear(self, in_engine, in_pane, in_app_handle, in_sop_url)		(TWebStorageObject_ProcTable(self)->fClearProc((self), (in_engine), (in_pane), (in_app_handle), (in_sop_url)))

/* forward decleation */

static TSessionStorageHolder TBRLocalParam_WebStorageWindow_AddHolder(TBrowserWindow *in_window, slim_pix in_param_pix, TURLString in_sop_url);


/****** util ******/
#define TDOMBind_Browser(self)	((self)->fSelfPane->fBrowserWindow->fApp)
#define TDOMBind_BrowserWindow(self)	((self)->fSelfPane->fBrowserWindow)
#define TScriptEngine_Browser(self)	((self)->fSelfPane->fBrowserWindow->fApp)

static slim_bool
TBrowserPane_DOMValue_GCLock(TBrowserPane *in_pane, TDOMValue *self)
{
	return TDOMValue_GCLock(&TBrowserPane_Browser(in_pane)->fJavaScriptCoreClass, self);
}

static void
TBrowserPane_DOMValue_GCUnlock(TBrowserPane *in_pane, TDOMValue *self)
{
	TDOMValue_GCUnlock(&TBrowserPane_Browser(in_pane)->fJavaScriptCoreClass, self);
}

static jsbFString *
TScriptEngine_NewCellString(TScriptEngine in_engine, slim_int in_len)
{
	jsbFBindContext *bind_context;

	bind_context = sii_reint_cast(jsbFBindContext *, TScriptEngine_Class(in_engine)->fBindContext);
	return jsFState_NewCellString(bind_context->fDefaultState, in_len);
}

static void
TPageEvent_WebStorage_Initialize(TPageEvent *self)
{
	TDOMValue_SetNull(&self->u.Storage.fKey);
	TDOMValue_SetNull(&self->u.Storage.fOldValue);
	TDOMValue_SetNull(&self->u.Storage.fNewValue);
	TDOMValue_SetNull(&self->u.Storage.fStorageObj);
	self->u.Storage.fURL = slim_nil;
}

slim_bool
TPageEvent_WebStorage_Clone(TBrowserPane *in_pane, TPageEvent *self, TPageEvent *in_event)
{
	TURLString url;

	if (in_event->u.Object.fEventType == slim_nil ||
		in_event->u.Object.fEventType->fID != SLIM_PAGEEVENT_TYPEID_STORAGE) {
		SLIM_ASSERT(slim_false);
		slim_memcpy(self, in_event, sizeof(TPageEvent));
		return slim_true;
	}

	slim_memcpy(self, in_event, sizeof(TPageEvent));

	if (TDOMValue_IsDOMString(&self->u.Storage.fKey) && !TBrowserPane_DOMValue_GCLock(in_pane, &self->u.Storage.fKey))
		goto fail_1;

	if (TDOMValue_IsDOMString(&self->u.Storage.fOldValue) && !TBrowserPane_DOMValue_GCLock(in_pane, &self->u.Storage.fOldValue))
		goto fail_2;

	if (TDOMValue_IsDOMString(&self->u.Storage.fNewValue) && !TBrowserPane_DOMValue_GCLock(in_pane, &self->u.Storage.fNewValue))
		goto fail_3;

	if (in_event->u.Storage.fURL != slim_nil) {
		url = URLString_NewUS(in_event->u.Storage.fURL);
		if (url == slim_nil)
			goto fail_4;
		self->u.Storage.fURL = url;
	}

	return slim_true;

fail_1:
	TDOMValue_SetNull(&self->u.Storage.fKey);
fail_2:
	TDOMValue_SetNull(&self->u.Storage.fOldValue);
fail_3:
	TDOMValue_SetNull(&self->u.Storage.fNewValue);
fail_4:
	self->u.Storage.fURL = slim_nil;
	return slim_false;
}

void
TPageEvent_WebStorage_Tidy(TBrowserPane *in_pane, TPageEvent *self)
{
	SLIM_ASSERT(self->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_STORAGE);

	if (self->u.Object.fEventType == slim_nil ||
		self->u.Object.fEventType->fID != SLIM_PAGEEVENT_TYPEID_STORAGE) {
		return;
	}

	if (TDOMValue_IsDOMString(&self->u.Storage.fKey)) {
		TBrowserPane_DOMValue_GCUnlock(in_pane, &self->u.Storage.fKey);
		TDOMValue_SetNull(&self->u.Storage.fKey);
	}
	if (TDOMValue_IsDOMString(&self->u.Storage.fOldValue)) {
		TBrowserPane_DOMValue_GCUnlock(in_pane, &self->u.Storage.fOldValue);
		TDOMValue_SetNull(&self->u.Storage.fOldValue);
	}
	if (TDOMValue_IsDOMString(&self->u.Storage.fNewValue)) {
		TBrowserPane_DOMValue_GCUnlock(in_pane, &self->u.Storage.fNewValue);
		TDOMValue_SetNull(&self->u.Storage.fNewValue);
	}
	if (self->u.Storage.fURL != slim_nil) {
		TURLString_Delete(self->u.Storage.fURL);
		self->u.Storage.fURL = slim_nil;
	}
	/* for safety */
	self->u.Object.fTidyProc = slim_nil;
}

/****** TWebStorageObject ******/
#define TWebStorageObject_Lock(self)		((iTWebStorageObject *)slim_handle_lock((slim_handle)(self)))
#define TWebStorageObject_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TWebStorageObject_Locate(self)		((iTWebStorageObject *)slim_handle_locate((slim_handle)(self)))
#define TWebStorageObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))
#define TWebStorageObject_ProcTable(self)	((TWebStorageObject_ProcTable *)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTWebStorageObject, fProcTable)))
#define TWebStorageObject_Type(self)		(slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTWebStorageObject, fType)))

static void
TWebStorageObject_SetProcTable(TWebStorageObject self, SLIM_ROM TWebStorageObject_ProcTable *in_proc_table)
{
	iTWebStorageObject *iobj;
	iobj = TWebStorageObject_Locate(self);
	iobj->fProcTable = in_proc_table;
	TWebStorageObject_Unlocate(self);
}

static slim_bool
TWebStorageObject_FireStorageEvent(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, TURLString in_sop_url,
							TDOMValue *in_key, TDOMValue *in_new_value, TDOMValue *in_old_value)
{
	TPageEvent event;
	slim_pix root_element_pix;
	slim_bool ok;

	SLIM_ASSERT(in_sop_url != slim_nil);

	root_element_pix = TPageEditor_ElementRoot(TBrowserPane_PageEditor(in_pane));
	SLIM_ASSERT(root_element_pix != slim_pix_nil);

	slim_memset(&event, 0, sizeof(TPageEvent));
	TPageEvent_WebStorage_Initialize(&event);
	event.u.Storage.fTarget = root_element_pix;
	event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_STORAGE];
	event.u.Storage.fCurrentFlag = event.u.Object.fEventType->fFlag;
	if (in_key) {
		ok = TDOMValue_GCLock(TScriptEngine_Class(in_engine), in_key);
		if (!ok) {
			goto error_exit;
		}
		event.u.Storage.fKey = *in_key;
	}
	if (in_old_value) {
		ok = TDOMValue_GCLock(TScriptEngine_Class(in_engine), in_old_value);
		if (!ok) {
			goto error_exit;
		}
		event.u.Storage.fOldValue = *in_old_value;
	}
	if (in_new_value) {
		ok = TDOMValue_GCLock(TScriptEngine_Class(in_engine), in_new_value);
		if (!ok) {
			goto error_exit;
		}
		event.u.Storage.fNewValue = *in_new_value;
	}
	event.u.Storage.fURL = URLString_NewUS(TBrowserPane_URL(in_pane));
	if (event.u.Storage.fURL == slim_nil) {
		goto error_exit;
	}
	event.u.Storage.fStorageType = TWebStorageObject_Type(self);
	event.u.Object.fCloneProc = TPageEvent_WebStorage_Clone;
	event.u.Object.fTidyProc = TPageEvent_WebStorage_Tidy;
	TPageEditor_FireEventAtElement(TBrowserPane_PageEditor(in_pane), root_element_pix, &event);
	TPageEvent_Tidy(in_pane, &event);

	return slim_true;

error_exit:
	TPageEvent_Tidy(in_pane, &event);
	return slim_false;
}

/****** TSessionStorageObject ******/
#define TSessionStorageObject_Lock(self)		((iTSessionStorageObject *)slim_handle_lock((slim_handle)(self)))
#define TSessionStorageObject_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TSessionStorageObject_Locate(self)		((iTSessionStorageObject *)slim_handle_locate((slim_handle)(self)))
#define TSessionStorageObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TSessionStorageHolder_Lock(self)		((iTSessionStorageHolder *)slim_handle_lock((slim_handle)(self)))
#define TSessionStorageHolder_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))

static slim_bool
TSessionStorageObject_FireStorageEvents(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, TURLString in_sop_url,
									TDOMValue *in_key, TDOMValue *in_new_value, TDOMValue *in_old_value)
{
	TBrowserPane *root, *pane;
	TBrowserPaneTraverse trav;
	slim_int dir;
	slim_bool ok;

	root = pane = TBrowserWindow_RootPane(TBrowserPane_BrowserWindow(in_pane));
	if (root) {
		TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
			if (dir == SLIM_DOWN) {
				if (pane != in_pane && TBrowserPane_JSContext(pane) != slim_nil) {
					ok = TWebStorageObject_FireStorageEvent(self, in_engine, pane, in_sop_url, in_key, in_new_value, in_old_value);
					if (!ok) {
						return slim_false;
					}
				}
			}
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		}
	}
	return slim_true;
}


static slim_opaque
SessionStorageHolder_HashGetKey(void *in_located_item)
{
	TSessionStorageItem *entry;
	entry = (TSessionStorageItem *)in_located_item;

	return (slim_opaque)entry;
}


static slim_int
SessionStorageHolder_HashItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TSessionStorageItem *item;

	item = (TSessionStorageItem *)in_item_key;
	return item->fHashValue;
}

static slim_int
SessionStorageHolder_HashExtHash(slim_opaque in_ext_key)
{
	TSessionStorageItem *item;

	item = (TSessionStorageItem *)in_ext_key;
	return item->fHashValue;
}

static slim_bool
SessionStorageHolder_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	TSessionStorageItem *entry_item;
	TSessionStorageItem *key_item;

	entry_item = (TSessionStorageItem *)in_item_key;
	key_item = (TSessionStorageItem *)in_ext_key;

	return entry_item->fHashValue == key_item->fHashValue;
}

static void *
SessionStorageHolder_HashLockItem(slim_opaque in_item_coll, slim_opaque in_item)
{
	void *p;
	TSessionStorageHolder holder;
	iTSessionStorageHolder *iholder;

	holder = (TSessionStorageHolder)in_item_coll;
	iholder = TSessionStorageHolder_Lock(holder);
	p = TSpecList_LockItem(&iholder->fList, (slim_pix)in_item);
	/* Unlock Holder in HashUnlockItem */
	return p;
}


static void
SessionStorageHolder_HashUnlockItem(slim_opaque in_item_coll, slim_opaque in_item)
{
	TSessionStorageHolder holder;
	iTSessionStorageHolder *iholder;

	holder = (TSessionStorageHolder)in_item_coll;
	iholder = TSessionStorageHolder_Lock(holder);
	TSpecList_UnlockItem(&iholder->fList, (slim_pix)in_item);
	TSessionStorageHolder_Unlock(holder);
	/* for unlock item whch locking in HashLockItem */
	TSessionStorageHolder_Unlock(holder);
}

static slim_int
TDOMValue_GetHash(TScriptEngine in_engine, TDOMValue *in_v)
{
	sii_wchar *s;
	sii_int len;
	SLIM_ASSERT(TDOMValue_IsDOMString(in_v));
	/* NOTE: If this hash table needs any value, modify here */
	s = TDOMValue_GetStringBuffer(in_engine, in_v, &len);
	return sii_uc_ss_hash(s, len);
}

static slim_int
TSessionStorageItem_Initialize(TSessionStorageItem *self, TScriptEngine in_engine, TDOMValue *in_key, TDOMValue *in_value)
{
	slim_bool ok;

	slim_memset(self, 0, sizeof(TSessionStorageItem));

	self->fKey = *in_key;
	self->fValue = *in_value;
	self->fHashValue = TDOMValue_GetHash(in_engine, in_key);

	ok = TDOMValue_GCLock(TScriptEngine_Class(in_engine), &self->fKey);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	ok = TDOMValue_GCLock(TScriptEngine_Class(in_engine), &self->fValue);
	if (!ok) {
		TDOMValue_GCUnlock(TScriptEngine_Class(in_engine), &self->fKey);
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static void
TSessionStorageItem_Finalize(TSessionStorageItem *self, TScriptEngineClass *in_class)
{
	TDOMValue_GCUnlock(in_class, &self->fKey);
	TDOMValue_GCUnlock(in_class, &self->fValue);
}

static slim_int
TSessionStorageItem_SetValue(TSessionStorageItem *self, TScriptEngine in_engine, TDOMValue *in_value)
{
	slim_bool ok;

	TDOMValue_GCUnlock(TScriptEngine_Class(in_engine), &self->fValue);

	self->fValue = *in_value;

	ok = TDOMValue_GCLock(TScriptEngine_Class(in_engine), &self->fValue);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_bool
TSessionStorageItem_Clone(TSessionStorageItem *self, TSessionStorageItem *in_source, TScriptEngineClass *in_class)
{
	slim_bool ok;
	self->fHashValue = in_source->fHashValue;
	self->fKey = in_source->fKey;
	ok = TDOMValue_GCLock(in_class, &self->fKey);
	if (!ok) {
		return slim_false;
	}
	self->fValue = in_source->fValue;
	ok = TDOMValue_GCLock(in_class, &self->fValue);
	if (!ok) {
		TDOMValue_GCUnlock(in_class, &self->fKey);
		return slim_false;
	}
	return slim_true;
}

static slim_bool
TSessionStorageHolder_Intialize(TSessionStorageHolder self, TURLString in_sop_url)
{
	iTSessionStorageHolder *iself;
	slim_bool ok;

	iself = TSessionStorageHolder_Lock(self);

	ok = TSpecList_Initialize(&iself->fList, sizeof(TSessionStorageItem));
	if (!ok) {
		TSessionStorageHolder_Unlock(self);
		return slim_false;
	}

	THash_Initialize(&iself->fHash, SLIM_WEBSTORAGE_PREF_SESSION_HASH_TABLE_SIZE,
		SLIM_OFFSETOF(TSessionStorageItem, fHashNext), (slim_opaque)self, slim_nil,
		SessionStorageHolder_HashGetKey, SessionStorageHolder_HashItemHash, SessionStorageHolder_HashExtHash,
		SessionStorageHolder_HashEqual, SessionStorageHolder_HashLockItem, SessionStorageHolder_HashUnlockItem,
		&iself->fHashTable[0]);

	iself->fSOPURL = URLString_NewUS(in_sop_url);
	if (iself->fSOPURL == slim_nil) {
		THash_Finalize(&iself->fHash);
		TSpecList_Finalize(&iself->fList);
		TSessionStorageHolder_Unlock(self);
		return slim_false;
	}

	TSessionStorageHolder_Unlock(self);
	return slim_true;
}

static void
TSessionStorageHolder_Finalize(TSessionStorageHolder self, TScriptEngineClass *in_class)
{
	iTSessionStorageHolder *iself;
	TSessionStorageItem *entry;
	TListVisit visit;
	slim_bool ret_visit;

	iself = TSessionStorageHolder_Lock(self);

	ret_visit = TSpecList_BeginVisit(&iself->fList, slim_pix_nil, &visit);
	if (ret_visit) {
		entry = TSpecList_VisitFirst(&iself->fList, &visit);
		while (entry){
			TSessionStorageItem_Finalize(entry, in_class);
			entry = TSpecList_VisitNext(&iself->fList, &visit);
		}
	}
	TSpecList_EndVisit(&iself->fList, &visit);

	TSpecList_MakeEmpty(&iself->fList);
	TSpecList_Finalize(&iself->fList);
	THash_Finalize(&iself->fHash);

	SLIM_ASSERT(iself->fSOPURL != slim_nil);
	TURLString_Delete(iself->fSOPURL);

	TSessionStorageHolder_Unlock(self);
}

static slim_bool
TSessionStorageHolder_Clone(TSessionStorageHolder self, TSessionStorageHolder in_source, TScriptEngineClass *in_class)
{
	iTSessionStorageHolder *isource, *iself;
	TSessionStorageItem *entry, *new_entry, clone_entry;
	TListVisit visit;
	slim_int hash;
	slim_bool ret_visit;
	slim_bool ok;
	slim_pix pix, pix_hash;

	iself = TSessionStorageHolder_Lock(self);
	isource = TSessionStorageHolder_Lock(in_source);

	ok = TSessionStorageHolder_Intialize(self, isource->fSOPURL);
	if (!ok) {
		TSessionStorageHolder_Unlock(in_source);
		TSessionStorageHolder_Unlock(self);
		return slim_false;
	}

	ret_visit = TSpecList_BeginVisit(&isource->fList, slim_pix_nil, &visit);
	if (ret_visit) {
		entry = TSpecList_VisitFirst(&isource->fList, &visit);
		while (entry) {
			ok = TSessionStorageItem_Clone(&clone_entry, entry, in_class);
			if (!ok) {
				goto error_exit;
			}
			pix = TSpecList_Append(&iself->fList, &clone_entry);
			if (pix == slim_pix_nil) {
				TSessionStorageItem_Finalize(&clone_entry, in_class);
				goto error_exit;
			}
			new_entry = TSpecList_LockItem(&iself->fList, pix);

			pix_hash = (slim_pix)THash_Find1(&iself->fHash, (slim_opaque)&clone_entry, &hash);
			SLIM_ASSERT(pix_hash == slim_pix_nil);
			THash_Insert1(&iself->fHash, (slim_opaque)pix, new_entry, hash);
			TSpecList_UnlockItem(&iself->fList, pix);

			entry = TSpecList_VisitNext(&isource->fList, &visit);
		}
	}
	TSpecList_EndVisit(&isource->fList, &visit);

	TSessionStorageHolder_Unlock(in_source);
	TSessionStorageHolder_Unlock(self);
	return slim_true;

error_exit:
	TSpecList_EndVisit(&isource->fList, &visit);
	TSessionStorageHolder_Unlock(in_source);
	TSessionStorageHolder_Unlock(self);
	TSessionStorageHolder_Finalize(self, in_class);
	return slim_false;
}

static slim_bool
TSessionStorageObject_Initialize(TWebStorageObject self, TScriptEngineClass *in_class, TDOMBindClass *in_bind_class,
							   TBrowserPane *in_pane, slim_opaque in_app_handle)
{
	return slim_true;
}

static void
TSessionStorageObject_Finalize(TWebStorageObject self, TScriptEngineClass *in_engine_class)
{
	return;
}

static TSessionStorageHolder
iTSessionStorageObject_AddHolder(iTSessionStorageObject *iself, TBrowserPane *in_pane, TURLString in_sop_url, slim_pix in_param_pix)
{
	return TBRLocalParam_WebStorageWindow_AddHolder(TBrowserPane_BrowserWindow(in_pane), in_param_pix, in_sop_url);
}

static TSessionStorageHolder
iTSessionStorageObject_GetHolder(iTSessionStorageObject *iself, TBrowserPane *in_pane, TURLString in_sop_url)
{
	TListVisit visit;
	slim_bool ret_visit;
	TBRLocalParam_WebStorageWindow *param;
	TSessionStorageHolderItem *entry;
	TSessionStorageHolder result;
	slim_pix pix;

	pix = TBrowserWindow_FindLocalParam(TBrowserPane_BrowserWindow(in_pane), SLIM_BRLCPRM_WEBSTORAGEWINDOW);
	if (pix == slim_pix_nil) {
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}

	param = TBrowser_LockLocalParam(TBrowserPane_Browser(in_pane), pix);

	entry = slim_nil;
	result = slim_nil;
	ret_visit = TSpecList_BeginVisit(&param->fList, slim_pix_nil, &visit);
	if (ret_visit) {
		entry = TSpecList_VisitFirst(&param->fList, &visit);
		while (entry){
			if (TURLString_EqualUS(TSessionStorageHolder_SOPURL(entry->fHolder), in_sop_url)) {
				result = entry->fHolder;
				break;
			}
			entry = TSpecList_VisitNext(&param->fList, &visit);
		}
	}
	TSpecList_EndVisit(&param->fList, &visit);

	TBrowser_UnlockLocalParam(TBrowserPane_Browser(in_pane), pix);

	if (result == slim_nil) {
		result = iTSessionStorageObject_AddHolder(iself, in_pane, in_sop_url, pix);
	}

	return result;
}

static slim_int
iTSessionStorageObject_CreateEntry(iTSessionStorageObject *iself, TScriptEngine in_engine, TBrowserPane *in_pane, TURLString in_sop_url, slim_int in_hash, TDOMValue *in_key, TDOMValue *in_value)
{
	TSessionStorageItem *entry;
	TSessionStorageItem new_entry;
	TSessionStorageHolder holder;
	iTSessionStorageHolder *iholder;
	slim_int ret;
	slim_pix pix;

	holder = iTSessionStorageObject_GetHolder(iself, in_pane, in_sop_url);
	if (holder == slim_nil) {
		return SLIM_E_GENERIC;
	}
	iholder = TSessionStorageHolder_Lock(holder);

	ret = TSessionStorageItem_Initialize(&new_entry, in_engine, in_key, in_value);
	if (ret != SLIM_E_OK) {
		return ret;
	}
	pix = TSpecList_Append(&iholder->fList, &new_entry);
	if (!pix) {
		TSessionStorageItem_Finalize(&new_entry, TScriptEngine_Class(in_engine));
		TSessionStorageHolder_Unlock(holder);
		return SLIM_E_NOMEM;
	}
	entry = TSpecList_LockItem(&iholder->fList, pix);
	THash_Insert1(&iholder->fHash, (slim_opaque)pix, entry, in_hash);
	TSpecList_UnlockItem(&iholder->fList, pix);

	TSessionStorageHolder_Unlock(holder);
	return SLIM_E_OK;
}

static slim_int
iTSessionStorageObject_UpdateEntry(iTSessionStorageObject *iself, TScriptEngine in_engine, TBrowserPane *in_pane, TURLString in_sop_url, slim_pix in_pix, TDOMValue *in_value)
{
	TSessionStorageHolder holder;
	TSessionStorageItem *entry;
	iTSessionStorageHolder *iholder;
	slim_int ret;

	holder = iTSessionStorageObject_GetHolder(iself, in_pane, in_sop_url);
	if (holder == slim_nil) {
		return SLIM_E_GENERIC;
	}
	iholder = TSessionStorageHolder_Lock(holder);

	entry = TSpecList_LockItem(&iholder->fList, in_pix);
	ret = TSessionStorageItem_SetValue(entry, in_engine, in_value);
	TSpecList_UnlockItem(&iholder->fList, in_pix);

	TSessionStorageHolder_Unlock(holder);
	return ret;
}

static void
iTSessionStorageObject_RemoveEntry(iTSessionStorageObject *iself, TScriptEngine in_engine, TBrowserPane *in_pane, TURLString in_sop_url, slim_pix in_pix)
{
	TSessionStorageHolder holder;
	TSessionStorageItem *entry;
	iTSessionStorageHolder *iholder;

	holder = iTSessionStorageObject_GetHolder(iself, in_pane, in_sop_url);
	if (holder == slim_nil) {
		SLIM_ASSERT(slim_false);
		return;
	}
	iholder = TSessionStorageHolder_Lock(holder);

	entry = TSpecList_LockItem(&iholder->fList, in_pix);
	TSessionStorageItem_Finalize(entry, TScriptEngine_Class(in_engine));
	TSpecList_UnlockItem(&iholder->fList, in_pix);

	THash_Remove1(&iholder->fHash, (slim_opaque)in_pix);
	TSpecList_Remove(&iholder->fList, in_pix);

	TSessionStorageHolder_Unlock(holder);
}

static slim_int
TSessionStorageObject_Length(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle, TURLString in_sop_url, slim_int *out_len)
{
	TSessionStorageHolder holder;
	iTSessionStorageObject *iself;
	iTSessionStorageHolder *iholder;
	iself = TSessionStorageObject_Lock((TSessionStorageObject)self);

	holder = iTSessionStorageObject_GetHolder(iself, in_pane, in_sop_url);
	if (holder == slim_nil) {
		TSessionStorageObject_Unlock((TSessionStorageObject)self);
		return SLIM_E_GENERIC;
	}
	iholder = TSessionStorageHolder_Lock(holder);
	*out_len = TSpecList_Length(&iholder->fList);
	TSessionStorageHolder_Unlock(holder);
	TSessionStorageObject_Unlock((TSessionStorageObject)self);
	return SLIM_E_OK;
}

static slim_int
TSessionStorageObject_Key(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle, slim_int in_index, TURLString in_sop_url, TDOMValue *out_key)
{
	TSessionStorageHolder holder;
	iTSessionStorageObject *iself;
	iTSessionStorageHolder *iholder;
	TSessionStorageItem *entry;
	slim_pix pix;

	if (in_index < 0) {
		return SLIM_E_NOTFOUND;
	}
	iself = TSessionStorageObject_Lock((TSessionStorageObject)self);
	holder = iTSessionStorageObject_GetHolder(iself, in_pane, in_sop_url);
	if (holder == slim_nil) {
		TSessionStorageObject_Unlock((TSessionStorageObject)self);
		return SLIM_E_GENERIC;
	}
	iholder = TSessionStorageHolder_Lock(holder);

	pix = TSpecList_Nth(&iholder->fList, in_index);
	if (pix != slim_pix_nil) {
		entry = TSpecList_LockItem(&iholder->fList, pix);
		*out_key = entry->fKey;
		TSpecList_UnlockItem(&iholder->fList, pix);
	}

	TSessionStorageHolder_Unlock(holder);

	TSessionStorageObject_Unlock((TSessionStorageObject)self);

	if (pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}
	return SLIM_E_OK;
}

static slim_int
TSessionStorageObject_GetItem(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle, TDOMValue *in_key, TURLString in_sop_url, TDOMValue *out_value)
{
	TSessionStorageHolder holder;
	iTSessionStorageObject *iself;
	iTSessionStorageHolder *iholder;
	TSessionStorageItem *entry;
	TSessionStorageItem key_entry;
	slim_pix pix;
	slim_int hash;

	iself = TSessionStorageObject_Lock((TSessionStorageObject)self);
	holder = iTSessionStorageObject_GetHolder(iself, in_pane, in_sop_url);
	if (holder == slim_nil) {
		TSessionStorageObject_Unlock((TSessionStorageObject)self);
		return SLIM_E_GENERIC;
	}
	iholder = TSessionStorageHolder_Lock(holder);

	key_entry.fKey = *in_key;
	key_entry.fHashValue = TDOMValue_GetHash(in_engine, in_key);
	pix = (slim_pix)THash_Find1(&iholder->fHash, (slim_opaque)&key_entry, &hash);
	if (pix == slim_nil) { /* THash_Find1 returns slim_nil when not found */
		TSessionStorageHolder_Unlock(holder);
		TSessionStorageObject_Unlock((TSessionStorageObject)self);
		return SLIM_E_NOTFOUND;
	}

	entry = TSpecList_LockItem(&iholder->fList, pix);
	*out_value = entry->fValue;
	TSpecList_UnlockItem(&iholder->fList, pix);

	TSessionStorageHolder_Unlock(holder);
	TSessionStorageObject_Unlock((TSessionStorageObject)self);
	return SLIM_E_OK;
}

static slim_int
TSessionStorageObject_SetRemoveItem(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle, TDOMValue *in_key, TDOMValue *in_value, TURLString in_sop_url)
{
	TSessionStorageHolder holder;
	iTSessionStorageObject *iself;
	iTSessionStorageHolder *iholder;
	TSessionStorageItem key_entry;
	TSessionStorageItem *entry;
	slim_pix pix;
	slim_int hash, ret;
	TDOMValue old_value;
	slim_bool ok;

	iself = TSessionStorageObject_Lock((TSessionStorageObject)self);
	holder = iTSessionStorageObject_GetHolder(iself, in_pane, in_sop_url);
	if (holder == slim_nil) {
		TSessionStorageObject_Unlock((TSessionStorageObject)self);
		return SLIM_E_GENERIC;
	}
	iholder = TSessionStorageHolder_Lock(holder);

	key_entry.fKey = *in_key;
	key_entry.fHashValue = TDOMValue_GetHash(in_engine, in_key);
	pix = (slim_pix)THash_Find1(&iholder->fHash, (slim_opaque)&key_entry, &hash);
	if (pix == slim_nil) { /* THash_Find1 returns slim_nil when not found */
		if (in_value == slim_nil) {
			/* do nothing */
			TSessionStorageHolder_Unlock(holder);
			TSessionStorageObject_Unlock((TSessionStorageObject)self);
			return SLIM_E_OK;
		}
		ret = iTSessionStorageObject_CreateEntry(iself, in_engine, in_pane, in_sop_url, hash, in_key, in_value);
		TDOMValue_SetNull(&old_value);
	} else {
		entry = TSpecList_LockItem(&iholder->fList, pix);
		old_value = entry->fValue;
		TSpecList_UnlockItem(&iholder->fList, pix);
		if (in_value == slim_nil) {
			iTSessionStorageObject_RemoveEntry(iself, in_engine, in_pane, in_sop_url, pix);
			ret = SLIM_E_OK;
		} else {
			ret = iTSessionStorageObject_UpdateEntry(iself, in_engine, in_pane, in_sop_url, pix, in_value);
		}
	}

	TSessionStorageHolder_Unlock(holder);
	TSessionStorageObject_Unlock((TSessionStorageObject)self);

	if (ret != SLIM_E_OK) {
		return ret;
	}

	ok = TSessionStorageObject_FireStorageEvents(self, in_engine, in_pane, in_sop_url, in_key, in_value, &old_value);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
TSessionStorageObject_Clear(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle, TURLString in_sop_url)
{
	TSessionStorageHolder holder;
	iTSessionStorageHolder *iholder;
	iTSessionStorageObject *iself;
	slim_pix pix, next_pix;
	slim_bool ok;

	iself = TSessionStorageObject_Lock((TSessionStorageObject)self);
	holder = iTSessionStorageObject_GetHolder(iself, in_pane, in_sop_url);
	if (holder == slim_nil) {
		TSessionStorageObject_Unlock((TSessionStorageObject)self);
		return SLIM_E_GENERIC;
	}
	iholder = TSessionStorageHolder_Lock(holder);

	if (TSpecList_Length(&iholder->fList) == 0) {
		TSessionStorageHolder_Unlock(holder);
		TSessionStorageObject_Unlock((TSessionStorageObject)self);
		return SLIM_E_OK;
	}

	pix = TSpecList_First(&iholder->fList);
	while (pix != slim_pix_nil){
		next_pix = TSpecList_Next(&iholder->fList, pix);
		iTSessionStorageObject_RemoveEntry(iself, in_engine, in_pane, in_sop_url, pix);
		pix = next_pix;
	}
	SLIM_ASSERT(TSpecList_Length(&iholder->fList) == 0);

	TSessionStorageHolder_Unlock(holder);
	TSessionStorageObject_Unlock((TSessionStorageObject)self);

	ok = TSessionStorageObject_FireStorageEvents(self, in_engine, in_pane, in_sop_url, slim_nil, slim_nil, slim_nil);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

SLIM_PRIVATE SLIM_ROM TWebStorageObject_ProcTable TSessionStorageObject_gProcTable = {
	TSessionStorageObject_Initialize,
	TSessionStorageObject_Finalize,
	TSessionStorageObject_Length,
	TSessionStorageObject_Key,
	TSessionStorageObject_GetItem,
	TSessionStorageObject_SetRemoveItem,
	TSessionStorageObject_Clear
};

/****** TLocalStorageObject ******/

#define TLocalStorageObject_Lock(self)		((iTLocalStorageObject *)slim_handle_lock((slim_handle)(self)))
#define TLocalStorageObject_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TLocalStorageObject_Locate(self)	((iTLocalStorageObject *)slim_handle_locate((slim_handle)(self)))
#define TLocalStorageObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define LEN_WCHAR_TO_BYTE(len)	(len * sizeof(sii_wchar) / sizeof(slim_byte))
#define LEN_BYTE_TO_WCHAR(len)	(len * sizeof(slim_byte) / sizeof(sii_wchar))

static slim_bool
TLocalStorageObject_FireStorageEvents(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, TURLString in_sop_url,
									TDOMValue *in_key, TDOMValue *in_new_value, TDOMValue *in_old_value)
{
	TBrowserWindowClass *classe;
	TBrowserWindow *window, *start;
	TBrowserPane *root, *pane;
	TBrowserPaneTraverse trav;
	slim_int dir;
	slim_bool ok;

	classe = &(TBrowserPane_Browser(in_pane)->fBrowserWindowClass);
	window = start = classe->fBrowserWindow;

	SLIM_ASSERT(window != slim_nil);
	do {
		root = pane = TBrowserWindow_RootPane(window);
		if (root) {
			TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
			while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
				if (dir == SLIM_DOWN) {
					if (pane != in_pane && TBrowserPane_JSContext(pane) != slim_nil) {
						ok = TWebStorageObject_FireStorageEvent(self, in_engine, pane, in_sop_url, in_key, in_new_value, in_old_value);
						if (!ok) {
							return slim_false;
						}
					}
				}
				TBrowserPaneTraverse_Next(&trav, &pane, &dir);
			}
		}
		window = window->fNext;
	} while (window != start);
	return slim_true;
}

static slim_bool
TLocalStorageObject_LockMutex(TLocalStorageObject self, TBrowserPane *in_pane)
{
	slim_pix pix;
	TBRLocalParam_WebStorage *param;

	pix = TBrowser_FindLocalParam(TBrowserPane_Browser(in_pane), SLIM_BRLCPRM_WEBSTORAGE);
	SLIM_ASSERT(pix != slim_pix_nil);
	param = TBrowser_LocateLocalParam(TBrowserPane_Browser(in_pane), pix);

	SLIM_ASSERT(param->fLocalStorageMutex >= 0 && param->fLocalStorageMutex <= 1);

	if (param->fLocalStorageMutex == 0) {
		param->fLocalStorageMutex += 1;
		TBrowser_UnlocateLocalParam(TBrowserPane_Browser(in_pane), pix);
		return slim_true;
	}
	TBrowser_UnlocateLocalParam(TBrowserPane_Browser(in_pane), pix);
	return slim_false;
}

static void
TLocalStorageObject_UnlockMutex(TLocalStorageObject self, TBrowserPane *in_pane)
{
	slim_pix pix;
	TBRLocalParam_WebStorage *param;

	pix = TBrowser_FindLocalParam(TBrowserPane_Browser(in_pane), SLIM_BRLCPRM_WEBSTORAGE);
	SLIM_ASSERT(pix != slim_pix_nil);
	param = TBrowser_LocateLocalParam(TBrowserPane_Browser(in_pane), pix);

	SLIM_ASSERT(param->fLocalStorageMutex == 1);
	if (param->fLocalStorageMutex > 0) {
		param->fLocalStorageMutex -= 1;
	}
	TBrowser_UnlocateLocalParam(TBrowserPane_Browser(in_pane), pix);
}

static slim_bool
TLocalStorageObject_Initialize(TWebStorageObject self, TScriptEngineClass *in_class, TDOMBindClass *in_bind_class,
							 TBrowserPane *in_pane, slim_opaque in_app_handle)
{
	iTLocalStorageObject *iself;

	/* check compiler compatibility */
	SLIM_ASSERT(sizeof(sii_wchar) % sizeof(slim_byte) == 0);

	iself = TLocalStorageObject_Lock(self);
	iself->fAppHandle = in_app_handle;
	iself->fString = sii_nil;
	TDOMValue_SetNull(&iself->fDOMValue);
	TLocalStorageObject_Unlock(self);

	return slim_true;
}

static void
TLocalStorageObject_Finalize(TWebStorageObject self, TScriptEngineClass *in_engine_class)
{
	/* Nothing to do */
}

static slim_int
TLocalStorageObject_State(TLocalStorageObject self, TScriptEngine in_engine)
{
	slim_int state;
	state = TScriptEngine_FrameUserState(in_engine);
	SLIM_ASSERT(state < SLIM_LOCALSTORAGE_STATES);
	return state;
}

static void
TLocalStorageObject_SetState(TLocalStorageObject self, TScriptEngine in_engine, slim_int in_state)
{
	SLIM_ASSERT(in_state < SLIM_LOCALSTORAGE_STATES);
	TScriptEngine_SetFrameUserState(in_engine, in_state);
}

static slim_int
TLocalStorageObject_StateOfGetItem(TLocalStorageObject self, TScriptEngine in_engine)
{
	slim_int state;
	state = (slim_int)TScriptEngine_FrameUserData(in_engine, 1);
	SLIM_ASSERT(state < SLIM_LOCALSTORAGE_STATES);
	return state;
}

static void
TLocalStorageObject_SetStateOfGetItem(TLocalStorageObject self, TScriptEngine in_engine, slim_int in_state)
{
	SLIM_ASSERT(in_state < SLIM_LOCALSTORAGE_STATES);
	TScriptEngine_SetFrameUserData(in_engine, 1, (slim_opaque)in_state);
}

static slim_int
TLocalStorageObject_Length(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle,
						  TURLString in_sop_url, slim_int *out_len)
{
	TLocalStorageObject this;
	slim_int state, ret, len;
	slim_bool ok;
	len = 0;

	this = (TLocalStorageObject)self;
	state = TLocalStorageObject_State(this, in_engine);
	
	switch (state) {
	case SLIM_LOCALSTORAGE_STATE_NONE:
		ok = TLocalStorageObject_LockMutex(this, in_pane);
		if (!ok) {
			ret = SLIM_E_WOULDBLOCK;
			goto exit;
		}
		TLocalStorageObject_SetState(this, in_engine, SLIM_LOCALSTORAGE_STATE_CALL);
		/* fall through */
		
	case SLIM_LOCALSTORAGE_STATE_CALL:
		ret = slimLocalStorageObjectLengthPeer(in_pane, in_app_handle, in_sop_url, &len);
		if (ret != SLIM_E_OK) {
			goto exit;
		}
		TLocalStorageObject_SetState(this, in_engine, SLIM_LOCALSTORAGE_STATE_RETURNVALUE);
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_RETURNVALUE:
		if (out_len != slim_nil) {
			*out_len = len;
		}
		TLocalStorageObject_SetState(this, in_engine, SLIM_LOCALSTORAGE_STATE_RETURN);
		/* fall through */
 		
	case SLIM_LOCALSTORAGE_STATE_RETURN:
		ret = SLIM_E_OK;
		break;
		
	default:
		SLIM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
		goto exit;
	}
	
exit:
	switch (ret) {
	case SLIM_E_WOULDBLOCK:
		return ret;
	case SLIM_E_OK:
	case SLIM_E_NOMEM:
	case SLIM_E_GENERIC:
		break;
	default:
		SLIM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
		break;
	}
	TLocalStorageObject_SetState(this, in_engine, SLIM_LOCALSTORAGE_STATE_NONE);
	TLocalStorageObject_UnlockMutex(this, in_pane);
	return ret;
}

static slim_int
TLocalStorageObject_Key(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle,
						  slim_int in_index, TURLString in_sop_url, TDOMValue *out_key)
{
	TLocalStorageObject this;
	iTLocalStorageObject *iself;
	slim_int state, ret, len;
	sii_wchar *key;
	TDOMValue return_str;

	TDOMValue_SetNull(&return_str);
	len = 0;
	state = SLIM_LOCALSTORAGE_STATE_NONE; /* Because key() does not support WOULDBLOCK */
	this = (TLocalStorageObject)self;
	iself = TLocalStorageObject_Lock(this);

	switch (state) {
	case SLIM_LOCALSTORAGE_STATE_NONE:
		SLIM_ASSERT(iself->fString == sii_nil);
		state = SLIM_LOCALSTORAGE_STATE_CALL;
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_CALL:
		/* getting length */
		len = 0;
		ret = slimLocalStorageObjectKeyPeer(in_pane, in_app_handle, in_index, in_sop_url, slim_nil, &len);
		if (ret != SLIM_E_OK) {
			goto exit;
		}
		state = SLIM_LOCALSTORAGE_STATE_CALL2;
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_CALL2:
		SLIM_ASSERT(iself->fString == sii_nil);
		iself->fString = TScriptEngine_NewCellString(in_engine, LEN_BYTE_TO_WCHAR(len) + 1);
		if (iself->fString == slim_nil) {
			ret = SLIM_E_NOMEM;
			goto exit;
		}
		jsFCell_ContextGCMark(&iself->fString->b);
		state = SLIM_LOCALSTORAGE_STATE_CALL3;
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_CALL3:
		key = jsFCellString_GetBuffer(iself->fString);
		len = 0;
		ret = slimLocalStorageObjectKeyPeer(in_pane, in_app_handle, in_index, in_sop_url, (slim_byte *)key, &len);
		if (ret != SLIM_E_OK) {
			goto exit;
		};
		key[LEN_BYTE_TO_WCHAR(len)] = 0;
		iself->fString->fLength = LEN_BYTE_TO_WCHAR(len);
		state = SLIM_LOCALSTORAGE_STATE_RETURNVALUE;
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_RETURNVALUE:
		return_str = jsFValue_ValueOfString(iself->fString);
		iself->fString = slim_nil;
		state = SLIM_LOCALSTORAGE_STATE_RETURN;
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_RETURN:
		/* void */
		ret = SLIM_E_OK;
		break;

	default:
		SLIM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
		goto exit;
	}

exit:
	SLIM_ASSERT(ret != SLIM_E_WOULDBLOCK);

	switch (ret) {
	case SLIM_E_OK:
	case SLIM_E_NOMEM:
	case SLIM_E_GENERIC:
	case SLIM_E_NOTFOUND:
		break;
	default:
		SLIM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
		break;
	}

	if (iself->fString != sii_nil) {
		iself->fString = sii_nil;
		/* It will free on GC */
	}
	TLocalStorageObject_Unlock(this);

	if (ret == SLIM_E_OK && out_key) {
		*out_key = return_str;
	}
	return ret;
}

static slim_int
TLocalStorageObject_GetItem(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle,
						  TDOMValue *in_key, TURLString in_sop_url, TDOMValue *out_value)
{
	TLocalStorageObject this;
	iTLocalStorageObject *iself;
	slim_int state, ret, len, key_len;
	sii_wchar *key, *value;
	TDOMValue return_str;
	slim_bool ok;

	TDOMValue_SetNull(&return_str);
	len = 0;

	this = (TLocalStorageObject)self;
	state = TLocalStorageObject_StateOfGetItem(this, in_engine);
	iself = TLocalStorageObject_Lock(this);

	switch (state) {
	case SLIM_LOCALSTORAGE_STATE_NONE:
		SLIM_ASSERT(TLocalStorageObject_State(this, in_engine) == SLIM_LOCALSTORAGE_STATE_NONE ||
					TLocalStorageObject_State(this, in_engine) == SLIM_LOCALSTORAGE_STATE_CALL);
		ok = TLocalStorageObject_LockMutex(this, in_pane);
		if (!ok) {
			ret = SLIM_E_WOULDBLOCK;
			goto exit;
		}
		SLIM_ASSERT(iself->fString == sii_nil);
		TLocalStorageObject_SetStateOfGetItem(this, in_engine, SLIM_LOCALSTORAGE_STATE_CALL);
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_CALL:
		/* getting length */
		SLIM_ASSERT(TDOMValue_IsDOMString(in_key));
		key = TDOMValue_GetStringBuffer(in_engine, in_key, &key_len);
		len = 0;
		ret = slimLocalStorageObjectGetItemPeer(in_pane, in_app_handle, (slim_byte *)key, LEN_WCHAR_TO_BYTE(key_len),
									in_sop_url, slim_nil, &len);
		if (ret != SLIM_E_OK) {
			goto exit;
		}
		TLocalStorageObject_SetStateOfGetItem(this, in_engine, SLIM_LOCALSTORAGE_STATE_CALL2);
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_CALL2:
		SLIM_ASSERT(iself->fString == sii_nil);
		iself->fString = TScriptEngine_NewCellString(in_engine, LEN_WCHAR_TO_BYTE(len + 1));
		if (iself->fString == slim_nil) {
			ret = SLIM_E_NOMEM;
			goto exit;
		}
		jsFCell_ContextGCMark(&iself->fString->b);

		TLocalStorageObject_SetStateOfGetItem(this, in_engine, SLIM_LOCALSTORAGE_STATE_CALL3);
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_CALL3:
		key = TDOMValue_GetStringBuffer(in_engine, in_key, &key_len);
		value = jsFCellString_GetBuffer(iself->fString);
		len = 0;
		ret = slimLocalStorageObjectGetItemPeer(in_pane, in_app_handle, (slim_byte *)key, LEN_WCHAR_TO_BYTE(key_len),
									in_sop_url, (slim_byte *)value, &len);
		if (ret != SLIM_E_OK) {
			goto exit;
		};
		value[LEN_BYTE_TO_WCHAR(len)] = 0;
		iself->fString->fLength = LEN_BYTE_TO_WCHAR(len);
		TLocalStorageObject_SetStateOfGetItem(this, in_engine, SLIM_LOCALSTORAGE_STATE_RETURNVALUE);
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_RETURNVALUE:
		return_str = jsFValue_ValueOfString(iself->fString);
		iself->fString = slim_nil;
		TLocalStorageObject_SetStateOfGetItem(this, in_engine, SLIM_LOCALSTORAGE_STATE_RETURN);
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_RETURN:
		/* void */
		ret = SLIM_E_OK;
		break;

	default:
		SLIM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
		goto exit;
	}

exit:
	switch (ret) {
	case SLIM_E_WOULDBLOCK:
		TLocalStorageObject_Unlock(this);
		return SLIM_E_WOULDBLOCK;
	case SLIM_E_OK:
	case SLIM_E_NOMEM:
	case SLIM_E_GENERIC:
	case SLIM_E_NOTFOUND:
		break;
	default:
		SLIM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
		break;
	}

	TLocalStorageObject_SetStateOfGetItem(this, in_engine, SLIM_LOCALSTORAGE_STATE_NONE);
	if (iself->fString != sii_nil) {
		iself->fString = sii_nil;
		/* It will free on GC */
	}
	TLocalStorageObject_UnlockMutex(this, in_pane);
	TLocalStorageObject_Unlock(this);

	if (ret == SLIM_E_OK) {
		SLIM_ASSERT(out_value != slim_nil);
		*out_value = return_str;
	}
	return ret;
}

static slim_int
TLocalStorageObject_SetRemoveItem(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle,
						  TDOMValue *in_key, TDOMValue *in_value, TURLString in_sop_url)
{
	TLocalStorageObject this;
	iTLocalStorageObject *iself;
	slim_int state, ret, key_len, value_len;
	sii_wchar *key, *value;
	TDOMValue old_value;
	slim_bool ok;

	this = (TLocalStorageObject)self;
	state = TLocalStorageObject_State(this, in_engine);
	iself = TLocalStorageObject_Lock(this);

	switch (state) {
	case SLIM_LOCALSTORAGE_STATE_NONE:
		TLocalStorageObject_SetState(this, in_engine, SLIM_LOCALSTORAGE_STATE_CALL);
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_CALL:
		/* Getting Old Key */
		ret = TLocalStorageObject_GetItem(self, in_engine, in_pane, in_app_handle, in_key, in_sop_url, &old_value);
		if (ret == SLIM_E_OK) {
			/* iself->fDomString is used in TLocalStorageObject_GetItem, so this assignment must be here. */
			iself->fDOMValue = old_value;
		} else if (ret == SLIM_E_NOTFOUND) {
			TDOMValue_SetNull(&iself->fDOMValue);
		} else {
			goto exit;
		}
		TDOMValue_LocalMark(&iself->fDOMValue);
		TLocalStorageObject_SetState(this, in_engine, SLIM_LOCALSTORAGE_STATE_CALL2);
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_CALL2:
		ok = TLocalStorageObject_LockMutex(this, in_pane);
		if (!ok) {
			ret = SLIM_E_WOULDBLOCK;
			goto exit;
		}
		TLocalStorageObject_SetState(this, in_engine, SLIM_LOCALSTORAGE_STATE_CALL3);
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_CALL3:
		if (in_value) {
			key = TDOMValue_GetStringBuffer(in_engine, in_key, &key_len);
			value = TDOMValue_GetStringBuffer(in_engine, in_value, &value_len);
			ret = slimLocalStorageObjectSetItemPeer(in_pane, in_app_handle, (slim_byte *)key, LEN_WCHAR_TO_BYTE(key_len),
				(slim_byte *)value, LEN_WCHAR_TO_BYTE(value_len), in_sop_url);
		} else {
			key = TDOMValue_GetStringBuffer(in_engine, in_key, &key_len);
			ret = slimLocalStorageObjectRemoveItemPeer(in_pane, in_app_handle, (slim_byte *)key, LEN_WCHAR_TO_BYTE(key_len), in_sop_url);
		}
		if (ret != SLIM_E_OK) {
			goto exit;
		}
		TLocalStorageObject_SetState(this, in_engine, SLIM_LOCALSTORAGE_STATE_CALL4);
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_CALL4:
		/* Event */
		ok = TLocalStorageObject_FireStorageEvents(self, in_engine, in_pane, in_sop_url, in_key, in_value, &iself->fDOMValue);
		if (!ok) {
			ret = SLIM_E_NOMEM;
			goto exit;
		}
		TLocalStorageObject_SetState(this, in_engine, SLIM_LOCALSTORAGE_STATE_RETURN);
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_RETURN:
		/* void */
		ret = SLIM_E_OK;
		break;

	default:
		SLIM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
		goto exit;
	}

exit:
	switch (ret) {
	case SLIM_E_WOULDBLOCK:
		TLocalStorageObject_Unlock(this);
		return ret;
	case SLIM_E_OK:
	case SLIM_E_NOMEM:
	case SLIM_E_GENERIC:
	case SLIM_E_EXCEPTION:
		break;
	case SLIM_E_NOTFOUND:
		/* return value is void */
		ret = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
		break;
	}
	TLocalStorageObject_SetState(this, in_engine, SLIM_LOCALSTORAGE_STATE_NONE);
	if (TDOMValue_IsDOMString(&iself->fDOMValue)) {
		TDOMValue_SetNull(&iself->fDOMValue);
	}
	TLocalStorageObject_UnlockMutex(this, in_pane);
	TLocalStorageObject_Unlock(this);
	return ret;
}


static slim_int
TLocalStorageObject_Clear(TWebStorageObject self, TScriptEngine in_engine, TBrowserPane *in_pane, slim_opaque in_app_handle, TURLString in_sop_url)
{
	TLocalStorageObject this;
	slim_int state, ret;
	slim_bool ok;

	this = (TLocalStorageObject)self;
	state = TLocalStorageObject_State(this, in_engine);

	switch (state) {
	case SLIM_LOCALSTORAGE_STATE_NONE:
		ok = TLocalStorageObject_LockMutex(this, in_pane);
		if (!ok) {
			ret = SLIM_E_WOULDBLOCK;
			goto exit;
		}
		TLocalStorageObject_SetState(this, in_engine, SLIM_LOCALSTORAGE_STATE_CALL);
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_CALL:
		ret = slimLocalStorageObjectClearPeer(in_pane, in_app_handle, in_sop_url);
		if (ret != SLIM_E_OK) {
			goto exit;
		}
		TLocalStorageObject_SetState(this, in_engine, SLIM_LOCALSTORAGE_STATE_CALL2);
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_CALL2:
		/* Event */
		ok = TLocalStorageObject_FireStorageEvents(self, in_engine, in_pane, in_sop_url, slim_nil, slim_nil, slim_nil);
		if (!ok) {
			ret = SLIM_E_NOMEM;
			goto exit;
		}
		TLocalStorageObject_SetState(this, in_engine, SLIM_LOCALSTORAGE_STATE_RETURN);
		/* fall through */

	case SLIM_LOCALSTORAGE_STATE_RETURN:
		/* void */
		ret = SLIM_E_OK;
		break;

	default:
		SLIM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
		goto exit;
	}

exit:
	switch (ret) {
	case SLIM_E_WOULDBLOCK:
		return ret;
	case SLIM_E_OK:
	case SLIM_E_NOMEM:
	case SLIM_E_GENERIC:
		break;
	default:
		SLIM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
		break;
	}
	TLocalStorageObject_SetState(this, in_engine, SLIM_LOCALSTORAGE_STATE_NONE);
	TLocalStorageObject_UnlockMutex(this, in_pane);
	return ret;
}

SLIM_PRIVATE SLIM_ROM TWebStorageObject_ProcTable TLocalStorageObject_gProcTable = {
	TLocalStorageObject_Initialize,
	TLocalStorageObject_Finalize,
	TLocalStorageObject_Length,
	TLocalStorageObject_Key,
	TLocalStorageObject_GetItem,
	TLocalStorageObject_SetRemoveItem,
	TLocalStorageObject_Clear
};

/****** TBRLocalParam_WebStorage ******/

static void
TBRLocalParam_WebStorage_Tidy(TBRLocalParam *self)
{
	TBRLocalParam_WebStorage *param;
	param = (TBRLocalParam_WebStorage *)self;
	SLIM_ASSERT(param->fLocalStorageMutex == 0);
}

static slim_bool
TBRLocalParam_WebStorage_Init(TBRLocalParam_WebStorage *self, TBrowser *in_browser)
{
	TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_WEBSTORAGE, TBRLocalParam_WebStorage_Tidy);
	self->fLocalStorageMutex = 0;
	return slim_true;
}

static slim_int
BRLocalParam_WebStorage_Append(TBrowser *in_browser)
{
	slim_bool ok;
	TBRLocalParam_WebStorage param;
	slim_pix pix;

	ok = TBRLocalParam_WebStorage_Init(&param, in_browser);
	if (!ok) {
		return SLIM_E_NOMEM;
	}
	pix = TBrowser_AppendLocalParam(in_browser, &param.fBase, sizeof(TBRLocalParam_WebStorage));
	if (pix == slim_pix_nil) {
		TBRLocalParam_WebStorage_Tidy((TBRLocalParam *)&param);
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

/****** TBRLocalParam_WebStorageWindow ******/

static void
TBRLocalParam_WebStorageWindow_Tidy(TBRLocalParam *self)
{
	TBRLocalParam_WebStorageWindow *param;
	TSessionStorageHolderItem *entry;
	TListVisit visit;
	slim_bool ret_visit;

	param = (TBRLocalParam_WebStorageWindow *)self;

	ret_visit = TSpecList_BeginVisit(&param->fList, slim_pix_nil, &visit);
	if (ret_visit) {
		entry = TSpecList_VisitFirst(&param->fList, &visit);
		while (entry){
			TSessionStorageHolder_Finalize(entry->fHolder, param->fScriptEngineClass);
			slim_handle_free((slim_handle)entry->fHolder);
			entry = TSpecList_VisitNext(&param->fList, &visit);
		}
	}
	TSpecList_EndVisit(&param->fList, &visit);

	TSpecList_MakeEmpty(&param->fList);
	TSpecList_Finalize(&param->fList);
}

static slim_bool
TBRLocalParam_WebStorageWindow_Init(TBRLocalParam_WebStorageWindow *self, TBrowserWindow *in_window)
{
	slim_bool ok;
	TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_WEBSTORAGEWINDOW, TBRLocalParam_WebStorageWindow_Tidy);
	self->fScriptEngineClass = &TBrowserWindow_Browser(in_window)->fJavaScriptCoreClass;
	ok = TSpecList_Initialize(&self->fList, sizeof(TSessionStorageHolderItem));
	if (!ok) {
		return slim_false;
	}
	return slim_true;
}

slim_bool
TBRLocalParam_WebStorageWindow_Clone(TBRLocalParam_WebStorageWindow *self, TBRLocalParam_WebStorageWindow *in_source, TBrowserWindow *in_window)
{
	slim_bool ok;
	TSessionStorageHolderItem *entry, new_entry;
	TSessionStorageHolder holder;
	TListVisit visit;
	slim_bool ret_visit;
	slim_pix pix;

	holder = slim_nil;

	ok = TBRLocalParam_WebStorageWindow_Init(self, in_window);
	if (!ok) {
		return slim_false;
	}

	ret_visit = TSpecList_BeginVisit(&in_source->fList, slim_pix_nil, &visit);
	if (ret_visit) {
		entry = TSpecList_VisitFirst(&in_source->fList, &visit);
		while (entry){
			holder = (TSessionStorageHolder)slim_handle_zeroalloc(sizeof(iTSessionStorageHolder));
			if (holder == slim_nil) {
				goto error_exit1;
			}
			ok = TSessionStorageHolder_Clone(holder, entry->fHolder, &TBrowserWindow_Browser(in_window)->fJavaScriptCoreClass);
			if (!ok) {
				goto error_exit1;
			}
			new_entry.fHolder = holder;
			pix = TSpecList_Append(&self->fList, &new_entry);
			if (pix == slim_pix_nil) {
				goto error_exit2;
			}
			holder = slim_nil;
			entry = TSpecList_VisitNext(&in_source->fList, &visit);
		}
	}
	TSpecList_EndVisit(&in_source->fList, &visit);


	return slim_true;
error_exit2:
	if (holder != slim_nil) {
		TSessionStorageHolder_Finalize(holder, &TBrowserWindow_Browser(in_window)->fJavaScriptCoreClass);
	}
error_exit1:
	if (holder != slim_nil) {
		slim_handle_free((slim_handle)holder);
	}
	TSpecList_EndVisit(&in_source->fList, &visit);
	TBRLocalParam_WebStorageWindow_Tidy((TBRLocalParam *)self);
	return slim_false;
}

slim_int
BRLocalParam_WebStorageWindow_Clear(TBrowser *in_browser, TBrowserWindow *in_window)
{
	TBRLocalParam_WebStorageWindow *param;
	slim_bool ok;
	slim_pix pix;

	pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WEBSTORAGEWINDOW);
	if (pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}

	param = TBrowser_LockLocalParam(in_browser, pix);
	TBRLocalParam_WebStorageWindow_Tidy((TBRLocalParam *)param);

	ok = TBRLocalParam_WebStorageWindow_Init(param, in_window);

	TBrowser_UnlockLocalParam(in_browser, pix);
	if (ok) {
		return SLIM_E_OK;
	} else {
		return SLIM_E_NOMEM;
	}
}

slim_int
BRLocalParam_WebStorageWindow_GetOrigin(TBrowser *in_browser, TBrowserWindow *in_window, slim_int in_index, TURLString *out_origin)
{
	TBRLocalParam_WebStorageWindow *param;
	TSessionStorageHolderItem *entry;
	iTSessionStorageHolder *iholder;
	TURLString sopurl;
	slim_pix param_pix, pix;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WEBSTORAGEWINDOW);
	if (param_pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}

	param = TBrowser_LockLocalParam(in_browser, param_pix);

	if (TSpecList_Length(&param->fList) < in_index) {
		TBrowser_UnlockLocalParam(in_browser, param_pix);
		return SLIM_E_NOTFOUND;
	}

	pix = TSpecList_Nth(&param->fList, in_index);
	if (pix == slim_nil) {
		TBrowser_UnlockLocalParam(in_browser, param_pix);
		return SLIM_E_NOTFOUND;
	}
	entry = TSpecList_LockItem(&param->fList, pix);
	iholder = TSessionStorageHolder_Lock(entry->fHolder);
	sopurl = URLString_NewUS(iholder->fSOPURL);
	TSessionStorageHolder_Unlock(entry->fHolder);
	TSpecList_UnlockItem(&param->fList, pix);

	TBrowser_UnlockLocalParam(in_browser, param_pix);

	if (sopurl == slim_nil) {
		return SLIM_E_NOMEM;
	}
	if (out_origin) {
		*out_origin = sopurl;
	} else {
		TURLString_Delete(sopurl);
	}

	return SLIM_E_OK;;
}

slim_int
BRLocalParam_WebStorageWindow_GetEntry(TBrowser *in_browser, TBrowserWindow *in_window, TURLString in_origin, slim_int in_charset, slim_int in_index, TString *out_key, TString *out_value)
{
	TWebStorageObject obj;
	slim_bool ok;
	slim_int ret;
	TDOMValue key, value;
	sii_char *key_s, *value_s;
	slim_int bytes;	
	jsFCellString *str;

	obj = slim_nil;
	key_s = value_s = slim_nil;

	obj = (TWebStorageObject)slim_handle_zeroalloc(sizeof(iTSessionStorageObject));
	if (obj == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto error_exit;
	}

	ok = TSessionStorageObject_Initialize(obj, slim_nil, slim_nil, slim_nil, slim_nil);
	if (!ok) {
		ret = SLIM_E_NOMEM;
		goto error_exit;
	}
	ret = TSessionStorageObject_Key(obj, slim_nil, TBrowserWindow_RootPane(in_window), slim_nil, in_index, in_origin, &key);
	if (ret != SLIM_E_OK) {
		goto error_exit;
	}
	ret = TSessionStorageObject_GetItem(obj, slim_nil, TBrowserWindow_RootPane(in_window), slim_nil, &key, in_origin, &value);
	if (ret != SLIM_E_OK) {
		goto error_exit;
	}

	str = jsFValue_GetString(*(sii_reint_cast(jsFValue *, &key)));
	key_s = DOMUtil_NewArchCharSetSSFromUTF16FS(str, JSUtil_ConvertCharSetToSII(in_charset), &bytes);
	if (key_s == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto error_exit;
	}
	if (out_key != slim_nil) {
		*out_key = String_NewSS(key_s, bytes);
		if (*out_key == slim_nil) {
			ret = SLIM_E_NOMEM;
			goto error_exit;
		}
	}
	sii_memory_free(key_s);
	str = jsFValue_GetString(*(sii_reint_cast(jsFValue *, &value)));
	value_s = DOMUtil_NewArchCharSetSSFromUTF16FS(str, JSUtil_ConvertCharSetToSII(in_charset), &bytes);
	if (value_s == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto error_exit;
	}
	if (out_value != slim_nil) {
		*out_value = String_NewSS(value_s, bytes);
		if (*out_value == slim_nil) {
			TString_Delete(*out_key);
			ret = SLIM_E_NOMEM;
			goto error_exit;
		}
	}
	sii_memory_free(value_s);
	slim_handle_free((slim_handle)obj);
	return SLIM_E_OK;

error_exit:
	if (obj != slim_nil) {
		slim_handle_free((slim_handle)obj);
	}
	if (key_s != slim_nil) {
		sii_memory_free(key_s);
	}
	if (value_s != slim_nil) {
		sii_memory_free(value_s);
	}
	return ret;
}

slim_bool
TBrowserWindow_WebStorage_Clone(TBrowserWindow *self, TBrowserWindow *in_source)
{
	slim_bool ok;
	slim_pix pix;
	TBRLocalParam_WebStorageWindow *source, param;

	pix = TBrowserWindow_FindLocalParam(in_source, SLIM_BRLCPRM_WEBSTORAGEWINDOW);
	if (pix == slim_pix_nil) {
		return slim_false;
	}
	source = TBrowser_LockLocalParam(TBrowserWindow_Browser(in_source), pix);
	ok = TBRLocalParam_WebStorageWindow_Clone(&param, source, self);
	if (!ok) {
		TBrowser_UnlockLocalParam(TBrowserWindow_Browser(in_source), pix);
		return slim_false;
	}
	TBrowser_UnlockLocalParam(TBrowserWindow_Browser(in_source), pix);

	pix = TBrowserWindow_AppendLocalParam(self, &param.fBase, sizeof(TBRLocalParam_WebStorageWindow));
	if (pix == slim_pix_nil) {
		TBRLocalParam_WebStorageWindow_Tidy((TBRLocalParam *)&param);
		return slim_false;
	}
	return slim_true;
}

static slim_int
BRLocalParam_WebStorageWindow_Append(TBrowserWindow *in_window)
{
	slim_bool ok;
	TBRLocalParam_WebStorageWindow param;
	slim_pix pix;

	ok = TBRLocalParam_WebStorageWindow_Init(&param, in_window);
	if (!ok) {
		return SLIM_E_NOMEM;
	}
	pix = TBrowserWindow_AppendLocalParam(in_window, &param.fBase, sizeof(TBRLocalParam_WebStorageWindow));
	if (pix == slim_pix_nil) {
		TBRLocalParam_WebStorageWindow_Tidy((TBRLocalParam *)&param);
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

static TSessionStorageHolder
TBRLocalParam_WebStorageWindow_AddHolder(TBrowserWindow *in_window, slim_pix in_param_pix, TURLString in_sop_url)
{
	TBRLocalParam_WebStorageWindow *param;
	TSessionStorageHolderItem entry;
	TSessionStorageHolder holder;
	slim_pix pix;
	slim_bool ok;

	entry.fHolder = slim_nil;
	holder = slim_nil;

	holder = (TSessionStorageHolder)slim_handle_zeroalloc(sizeof(iTSessionStorageHolder));
	if (holder == slim_nil) {
		goto error_exit;
	}
	ok = TSessionStorageHolder_Intialize(holder, in_sop_url);
	if (!ok) {
		goto error_exit;
	}

	entry.fHolder = holder;

	param = TBrowser_LockLocalParam(TBrowserWindow_Browser(in_window), in_param_pix);
	pix = TSpecList_Append(&param->fList, &entry);
	TBrowser_UnlockLocalParam(TBrowserWindow_Browser(in_window), in_param_pix);

	if (pix == slim_pix_nil) {
		goto error_exit;
	}

	return holder;
error_exit:
	if (holder != slim_nil) {
		slim_handle_free((slim_handle)holder);
	}
	return slim_nil;
}

/****** TDOMBindWebStorageObjEntry ******/

static TURLString
TBrowserPane_GetPaneDomainWithoutSuperdomain(TBrowserPane *self)
{
	TBrowserPane *parent;
	TURLString url, sopurl;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	TBrowser *browser;

	/* DO NOT use TBrowserPane_GetPaneDomainURL because it allows to reduce subdomain to one of its super-domain. */

	if (self == slim_nil) {
		return slim_nil;
	}

	browser = TBrowserPane_Browser(self);
	sopurl = slim_nil;

	if (self->fContent != slim_nil) {
		url = TContent_URL(self->fContent);
		TURLString_MakeCanonicalRootURL(url, TBrowser_URLSchemeInfoClass(browser), &sopurl);
	} else {
		return slim_nil;
	}

	if (sopurl == slim_nil) {
		/* memory error */
		return slim_nil;
	}

	URLSchemeInfo_SplitURL(TBrowser_URLSchemeInfoClass(browser),
		TURLString_Lock(sopurl), TURLString_Length(sopurl), ss);

	if (ss[SLIM_SPLITURL_HOST].len == 0) {
		/* No domain for self, inhrit from parent */
		parent = self->fParent;
		if (parent == slim_nil) {
			parent = self->fOpener;
		}
		if (parent != slim_nil) {
			TURLString_Unlock(sopurl);
			TURLString_Delete(sopurl);
			return TBrowserPane_GetPaneDomainWithoutSuperdomain(parent);
		}
	}
	TURLString_Unlock(sopurl);
	return sopurl;
}

static slim_int
TDOMBindWebStorageObjEntry_GetObjs(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine,
									 TWebStorageObject *out_obj, slim_opaque *out_app_handle, TBrowserPane **out_pane, TURLString *out_sop_url)
{
	iTWebStorageObject *iobj;

	SLIM_ASSERT(out_obj != slim_nil);
	SLIM_ASSERT(out_app_handle != slim_nil);
	SLIM_ASSERT(out_pane != slim_nil);

	*out_obj = (TWebStorageObject)self->fUserData;
	iobj = TWebStorageObject_Locate(*out_obj);
	*out_app_handle = iobj->fAppHandle;
	TWebStorageObject_Unlocate(*out_obj);
	*out_pane = in_bind->fSelfPane;
	*out_sop_url = TBrowserPane_GetPaneDomainWithoutSuperdomain(*out_pane);
	if (*out_sop_url == slim_nil) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

static slim_int
TScriptEngine_GetWebStorageObjs(TScriptEngine in_engine, TDOMObj in_domobj, TWebStorageObject *out_obj,
					slim_opaque *out_app_handle, TBrowserPane **out_pane, TURLString *out_sop_url)
{
	TDOMBind *bind;
	slim_pix entry_pix;
	slim_int ret;
	TDOMBindWebStorageObjEntry *entry;

	TDOMObj_GetBindAndBindPix(TScriptEngine_Class(in_engine), in_domobj, &bind, &entry_pix);
	entry = &TDOMBind_LockEntry(bind, entry_pix)->fWebStorageObj;
	ret = TDOMBindWebStorageObjEntry_GetObjs(entry, bind, in_engine, out_obj, out_app_handle, out_pane, out_sop_url);
	TDOMBind_UnlockEntry(bind, entry_pix);
	return ret;
}

static jsFCellObject *
TScriptEngine_NewQuoteExceededException(TScriptEngine self)
{
	jsFCellObject *obj;
	jsFCellString *str;
	jsFState *js;
	jsbFBindContext *bind_context;
	
	bind_context = sii_reint_cast(jsbFBindContext *, TScriptEngine_Class(self)->fBindContext);
	js = bind_context->fDefaultState;

	obj = jsFState_NewCellErrorObject(js);
	if (obj == sii_nil) {
		return sii_nil;
	}
	jsFCell_ContextGCMark(&obj->b);

	jsFCellObject_PutF(obj, js, jsFState_StockIdentValue(js, SII_VCID_JSID_name),
						jsFState_StockIdentValue(js, SII_VCID_JSID_Error), jsFProperty_FLAG_NONE);

	str = jsFState_NewCellFixedStringSSA(js, SII_T("QUOTA_EXCEEDED_ERR"), 18);
	if (str == sii_nil) {
		return sii_nil;
	}
	jsFCell_ContextGCMark(&str->b);
	jsFCellObject_PutF(obj, js, jsFState_StockIdentValue(js, SII_VCID_JSID_message),
						jsFValue_ValueOfString(str), jsFProperty_FLAG_NONE);

	return obj;
}

void
TScriptEngine_ThrowQuoteExceededException(TScriptEngine self)
{
	TDOMObj obj;
	obj = JSUserErrorObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK);
	if (obj) {
		TJSObject_PutSS_SS(self, obj, SLIM_T("name"), 4, SLIM_T("Error"), 5, JS_A_NORMAL);
		TJSObject_PutSS_SS(self, obj, SLIM_T("message"), 7, SLIM_T("QUOTA_EXCEEDED_ERR"),
			18, JS_A_NORMAL);
		TJSThread_SetUserErrorObject(self, obj);
		TJSThread_SetExceptionFlag(self);
		/* In Loom, TJSObject_GCUnlock() is called when the error object is set to Silkworm stack */
	}
}

slim_int
TDOMBindWebStorageObjEntry_Length(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine, slim_int *out_len)
{
	TWebStorageObject obj;
	slim_opaque app_handle;
	TBrowserPane *pane;
	slim_int ret;
	TURLString sop_url;

	ret = TDOMBindWebStorageObjEntry_GetObjs(self, in_bind, in_engine, &obj, &app_handle, &pane, &sop_url);
	if (ret != SLIM_E_OK) {
		return ret;
	}

	ret = TWebStorageObject_Length(obj, in_engine, pane, app_handle, sop_url, out_len);

	TURLString_Delete(sop_url);
	return ret;
}

slim_int
TDOMBindWebStorageObjEntry_Key(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine,
								   slim_int in_index, TDOMValue *out_key)
{
	TWebStorageObject obj;
	slim_opaque app_handle;
	TBrowserPane *pane;
	slim_int ret;
	TDOMValue return_str;
	TURLString sop_url;

	ret = SLIM_E_OK;

	ret = TDOMBindWebStorageObjEntry_GetObjs(self, in_bind, in_engine, &obj, &app_handle, &pane, &sop_url);
	if (ret != SLIM_E_OK) {
		return ret;
	}

	ret = TWebStorageObject_Key(obj, in_engine, pane, app_handle, in_index, sop_url, &return_str);

	TURLString_Delete(sop_url);
	if (out_key) {
		*out_key = return_str;
	}
	return ret;
}

slim_int
TDOMBindWebStorageObjEntry_GetItem(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine,
								   TDOMValue *in_key, TDOMValue *out_value)
{
	TWebStorageObject obj;
	slim_opaque app_handle;
	TBrowserPane *pane;
	TDOMValue return_str;
	TURLString sop_url;
	slim_int ret;

	ret = TDOMBindWebStorageObjEntry_GetObjs(self, in_bind, in_engine, &obj, &app_handle, &pane, &sop_url);
	if (ret != SLIM_E_OK) {
		return ret;
	}

	ret = TWebStorageObject_GetItem(obj, in_engine, pane, app_handle, in_key, sop_url, &return_str);

	TURLString_Delete(sop_url);
	if (out_value) {
		*out_value = return_str;
	}
	return ret;
}

slim_int
TDOMBindWebStorageObjEntry_SetItem(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine,
								   TDOMValue *in_key, TDOMValue *in_value)
{
	TWebStorageObject obj;
	slim_opaque app_handle;
	TBrowserPane *pane;
	slim_int ret;
	TURLString sop_url;

	ret = TDOMBindWebStorageObjEntry_GetObjs(self, in_bind, in_engine, &obj, &app_handle, &pane, &sop_url);
	if (ret != SLIM_E_OK) {
		return ret;
	}

	ret = TWebStorageObject_SetRemoveItem(obj, in_engine, pane, app_handle, in_key, in_value, sop_url);

	TURLString_Delete(sop_url);
	return ret;
}

slim_int
TDOMBindWebStorageObjEntry_RemoveItem(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine, TDOMValue *in_key)
{
	TWebStorageObject obj;
	slim_opaque app_handle;
	TBrowserPane *pane;
	slim_int ret;
	TURLString sop_url;

	ret = TDOMBindWebStorageObjEntry_GetObjs(self, in_bind, in_engine, &obj, &app_handle, &pane, &sop_url);
	if (ret != SLIM_E_OK) {
		return ret;
	}

	ret = TWebStorageObject_SetRemoveItem(obj, in_engine, pane, app_handle, in_key, slim_nil, sop_url);

	TURLString_Delete(sop_url);
	return ret;
}

slim_int
TDOMBindWebStorageObjEntry_Clear(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine)
{
	TWebStorageObject obj;
	slim_opaque app_handle;
	TBrowserPane *pane;
	slim_int ret;
	TURLString sop_url;

	ret = TDOMBindWebStorageObjEntry_GetObjs(self, in_bind, in_engine, &obj, &app_handle, &pane, &sop_url);
	if (ret != SLIM_E_OK) {
		return ret;
	}

	ret = TWebStorageObject_Clear(obj, in_engine, pane, app_handle, sop_url);

	TURLString_Delete(sop_url);
	return ret;
}

/****** jsFCellObject ******/
sii_bool
jsbFBindObject_DOMWebStorage_Put(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFExecContext *ctx;
	TScriptEngine engine;
	TDOMValue key, value;
	TDOMObj domobj;
	jsFCellObject *errobj;
	TWebStorageObject obj;
	slim_opaque app_handle;
	TBrowserPane *pane;
	TURLString sop_url;
	slim_int ret;
	jsbFString *propname;

	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);

	ctx = jsFState_CurrentContext(in_js);
	propname = sii_reint_cast(jsbFString *, jsFCellFunctionProgressiveFX_UserData(ctx->fFunction));
	SLIM_ASSERT(propname != slim_nil);
	key = jsFValue_ValueOfString(propname);

	domobj = (TDOMObj)jsFValue_GetObject(*jsFState_PThis(in_js));
	/* NOTE: [loom] this code depends on the stack layout of silkworm. */
	value = jsFState_StackPop(in_js);

	if (!jsFValue_IsString(value)) {
		value = jsFValue_PrimitiveToString(value, in_js);
		if (jsFValue_Failed(value)) {
			goto error_exit;
		}
	}

	ret = TScriptEngine_GetWebStorageObjs(engine, domobj, &obj, &app_handle, &pane, &sop_url);
	if (ret != SLIM_E_OK) {
		goto error_exit;
	}

	ret = TWebStorageObject_SetRemoveItem(obj, engine, pane, app_handle, &key, &value, sop_url);

	TURLString_Delete(sop_url);

	switch (ret) {
	case SLIM_E_OK:
		TScriptEngine_SetReturn_void(engine);
		return slim_true;
	case SLIM_E_WOULDBLOCK:
		jsFState_DoJumpRel(in_js, 0);
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return slim_true;
	case SLIM_E_EXCEPTION:
		errobj = TScriptEngine_NewQuoteExceededException(engine);
		if (errobj == sii_nil) {
			break;
		}
		jsFState_PushObject(in_js, errobj);
		jsFState_SetLastError(in_js, jsFState_E_EXCEPTION);
		return slim_false;
	case SLIM_E_NOMEM:
	case SLIM_E_GENERIC:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
error_exit:
	jsFState_SetLastError(in_js, jsFState_E_FATAL);
	return slim_false;
}

sii_bool
jsbFBindObject_DOMWebStorage_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFExecContext *ctx;
	TScriptEngine engine;
	TDOMValue key, return_str;
	TDOMObj domobj;
	TWebStorageObject obj;
	slim_opaque app_handle;
	TBrowserPane *pane;
	TURLString sop_url;
	slim_int ret;
	jsbFString *propname;

	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);

	ctx = jsFState_CurrentContext(in_js);
	propname = sii_reint_cast(jsbFString *, jsFCellFunctionProgressiveFX_UserData(ctx->fFunction));
	SLIM_ASSERT(propname != slim_nil);
	key = jsFValue_ValueOfString(propname);

	domobj = (TDOMObj)jsFValue_GetObject(*jsFState_PThis(in_js));

	ret = TScriptEngine_GetWebStorageObjs(engine, domobj, &obj, &app_handle, &pane, &sop_url);
	if (ret != SLIM_E_OK) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}

	ret = TWebStorageObject_GetItem(obj, engine, pane, app_handle, &key, sop_url, &return_str);

	TURLString_Delete(sop_url);

	switch (ret) {
	case SLIM_E_OK:
		TScriptEngine_SetReturn_value(engine, &return_str);
		return slim_true;
	case SLIM_E_NOTFOUND:
		/* act as not existance */
		TScriptEngine_SetReturn_void(engine);
		return slim_true;
	case SLIM_E_WOULDBLOCK:
		jsFState_DoJumpRel(in_js, 0);
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return slim_true;
	case SLIM_E_NOMEM:
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		break;
	case SLIM_E_GENERIC:
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		break;
	default:
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		break;
	}
	return slim_false;
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_WebStorageObj_AttrPutProc[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMWebStorage_Put
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_WebStorageObj_AttrGetProc[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMWebStorage_Get
};

static sii_bool
TWebStorageDOMObj__BooleanValueOf(jsFValue self)
{
    return sii_true;
}

jsFPropertyRef_EError
TDOMObj_WebStorageObj__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	slim_int ret;
	jsFPropertyRef_EError error;
	TDOMObj domobj;
	jsFPropertyRef propref;
	jsFCellString *str, *fix_str;
	jsFValue v;

	/* Same origine policy is checked in this funciton */
	ret = TDOMObj_DOMObj__GetOwnRef(self, in_js, in_propname, out_ownpropref);
	if (ret == jsFPropertyRef_E_NOTFOUND) {
		if (self->fPrototype != slim_nil) {
			/* Checking method and property exist in Storage object. */
			ret = jsFCellObject_GetRef(self->fPrototype, in_js, in_propname, &propref);
			if (ret == jsFPropertyRef_E_FOUND) {
				/* It will be found in prototype chain */
				return jsFPropertyRef_E_NOTFOUND;
			}
		}

		error = jsFPropertyRef_E_FATAL;
		TDOMObj_DOMObj_CheckPropSameOriginPolicy(self, in_js, &error, out_ownpropref);
		if (error == jsFPropertyRef_E_FOUND) {
			/* Security exception */
			return jsFPropertyRef_E_FOUND;
		}

		domobj = sii_down_cast(TDOMObj, self);
		if (!iTDOMObj_CheckGetBind(domobj)) {
			return slim_true;
		}

		
		if (!jsFValue_IsString(in_propname)) {
			v = jsFValue_PrimitiveToString(in_propname,in_js);
			if (jsFValue_Failed(v)) {
				return jsFPropertyRef_E_FATAL;
			}
		} else {
			v = in_propname;
		}
		str = jsFValue_GetString(v);
		fix_str = jsFState_NewCellFixedStringSS(in_js, jsFCellString_GetBuffer(str), jsFCellString_Length(str));
		if (fix_str == slim_nil) {
			return jsFPropertyRef_E_FATAL;
		}
		if (!jsbFObject_AddNativeProgressivePropertyFX(self, sii_reint_cast(jsbFThread *, in_js), fix_str,
								TDOMObj_WebStorageObj_AttrGetProc, TDOMObj_WebStorageObj_AttrPutProc, jsFProperty_FLAG_DONTDELETE, (sii_opaque)fix_str)) {
			return jsFPropertyRef_E_FATAL;
		}

		return jsFCellObject_GetOwnRef(self, in_js, in_propname, out_ownpropref);
	}

	return ret;
}

jsFPropertyRef_EError
TDOMObj_WebStorageObj__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	slim_int ret;
	jsFPropertyRef_EError error;
	TDOMObj domobj;
	jsFPropertyRef propref;

	/* Same origine policy is checked in this funciton */
	ret = TDOMObj_DOMObj__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
	if (ret == jsFPropertyRef_E_NOTFOUND) {
		if (self->fPrototype != slim_nil) {
			/* Checking method and property exist in Storage object. */
			ret = jsFCellObject_GetRefK(self->fPrototype, in_js, in_propname, &propref);
			if (ret == jsFPropertyRef_E_FOUND) {
				/* it will be found in prototype chain */
				return jsFPropertyRef_E_NOTFOUND;
			}
		}

		error = jsFPropertyRef_E_FATAL;
		TDOMObj_DOMObj_CheckPropSameOriginPolicy(self, in_js, &error, out_ownpropref);
		if (error == jsFPropertyRef_E_FOUND) {
			/* Security exception */
			return jsFPropertyRef_E_FOUND;
		}


		domobj = sii_down_cast(TDOMObj, self);
		if (!iTDOMObj_CheckGetBind(domobj)) {
			return slim_true;
		}

		if (!jsbFObject_AddNativeProgressivePropertyFX(self, sii_reint_cast(jsbFThread *, in_js), jsFValue_GetString(in_propname),
								TDOMObj_WebStorageObj_AttrGetProc, TDOMObj_WebStorageObj_AttrPutProc, jsFProperty_FLAG_DONTDELETE, (sii_opaque)jsFValue_GetString(in_propname))) {
			return jsFPropertyRef_E_FATAL;
		}
		return jsFCellObject_GetOwnRefK(self, in_js, in_propname, out_ownpropref);
	}

	return ret;
}

sii_bool
TDOMObj_WebStorageObj__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, slim_bool in_keys_prototype)
{
	TScriptEngine engine;
	TDOMObj domobj;
	TWebStorageObject obj;
	slim_opaque app_handle;
	TBrowserPane *pane;
	TURLString sop_url;
	slim_int ret, i;
	TDOMValue value;
	jsbFString *jsbf_str;
	sop_url = slim_nil;

	if (in_keys_prototype) {
		return slim_true;
	}
	domobj = sii_down_cast(TDOMObj, self);
	if (!iTDOMObj_CheckGetBind(domobj)) {
		return slim_true;
	}
	if (!TDOMObj_DOMObj_CheckEnumSameOriginPolicy(self, in_js))
		return sii_true;


	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);

	ret = TScriptEngine_GetWebStorageObjs(engine, domobj, &obj, &app_handle, &pane, &sop_url);
	if (ret != SLIM_E_OK) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}

	i = 0;
	for (;;) {
		ret = TWebStorageObject_Key(obj, engine, pane, app_handle, i, sop_url, &value);
		if (ret == SLIM_E_NOTFOUND) {
			break;
		}
		switch (ret) {
		case SLIM_E_OK:
			break;
		case SLIM_E_NOMEM:
		case SLIM_E_GENERIC:
			goto error_exit;
		default:
			SLIM_ASSERT(slim_false);
			goto error_exit;
		}
		jsbf_str = jsFValue_GetString(value);
		if (!jsFCellString_IsFixedString(jsbf_str)) {
			jsbf_str = jsFState_NewCellFixedStringCS(in_js, jsbFString_GetBuffer(jsbf_str));
		}
		if (jsbf_str == slim_nil) {
			TURLString_Delete(sop_url);
			jsFState_SetLastError(in_js, jsFState_E_FATAL);
			return slim_false;
		}
		/* jsbf_str will sweep by GC */

		if (!jsFStringSet_Append(inout_property_nameset, in_js, jsbf_str)) {
			TURLString_Delete(sop_url);
			jsFState_SetLastError(in_js, jsFState_E_FATAL);
			return sii_false;
		}
		i++;
	}
	TURLString_Delete(sop_url);
	jsFStringSet_SetCheckRepetition(inout_property_nameset, !jsFStringSet_IsEmpty(inout_property_nameset));
	return sii_true;

error_exit:
	if (sop_url != slim_nil) {
		TURLString_Delete(sop_url);
	}
	jsFState_SetLastError(in_js, jsFState_E_FATAL);
	return slim_false;
}

#define TWebStorageDOMObj__ValueVTable { jsFValue_TYPE_OBJECT, TWebStorageDOMObj__BooleanValueOf, jsFValueObject__PrimitiveToNumber, jsFValueObject__PrimitiveToString, jsFValueObject__ToObject, }

SII_PRIVATE SII_ROM jsFCellObject_vtbl TWebStorageDOMOBJ_DOMObj_gVTable = {
    { TWebStorageDOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
		TDOMObj_WebStorageObj__GetOwnRef,
		TDOMObj_WebStorageObj__GetOwnRefK,
		TDOMObj_DOMObj__DefaultValue,
		TDOMObj_DOMObj__Construct,
		TDOMObj_DOMObj__Call,
		TDOMObj_DOMObj__ExecProgress,
		TDOMObj_DOMObj__InitialPrototype,
		TDOMObj_WebStorageObj__EnumeratePropertyName,
		TDOMObj_DOMObj__HasInstance,
		TDOMObj_DOMObj__GetEqValue,
		&TDOMObj_DOMObj_gClass,
};

/****** TDOMBind ******/

slim_int
TDOMBind_CreateWebStorageObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, slim_int in_iftype, slim_int in_storage_type, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TDOMObj storage_obj;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TBrowserPane *pane;
	slim_int ret;
	slim_opaque app_handle;
	TWebStorageObject obj;
	iTWebStorageObject *iobj;
	slim_pix pix, webstorage_pix;
	TURLString sop_url;

	SLIM_ASSERT(in_iftype == SLIM_DOM0_IF_Storage);
	SLIM_ASSERT(in_storage_type == SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT || in_storage_type == SLIM_DOM_BIND_TYPE_SESSIONSTORAGE_OBJECT);

	webstorage_pix = TBrowser_FindLocalParam(TDOMBind_Browser(self), SLIM_BRLCPRM_WEBSTORAGE);
	if (webstorage_pix == slim_pix_nil) {
		ret = BRLocalParam_WebStorage_Append(TDOMBind_Browser(self));
		if (ret != SLIM_E_OK) {
			return ret;
		}
	}

	pix = TBrowserWindow_FindLocalParam(TDOMBind_BrowserWindow(self), SLIM_BRLCPRM_WEBSTORAGEWINDOW);
	if (pix == slim_pix_nil) {
		ret = BRLocalParam_WebStorageWindow_Append(TDOMBind_BrowserWindow(self));
		if (ret != SLIM_E_OK) {
			TBrowser_DeleteLocalParam(TDOMBind_Browser(self), webstorage_pix);
			return ret;
		}
	}

	ret = SLIM_E_OK;
	app_handle = (slim_opaque)slim_nil;

	entry.fBase.fType = (slim_short)in_storage_type;
	entry.fBase.fFlag = SLIM_DOM_READONLY;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fWebStorageObj.fParent = in_parent;
	engine_class = TScriptEngine_Class(in_engine);

	storage_obj = TDOMBind_FindBind(self, &entry);
	if (storage_obj) {
		TDOMValue_SetObj(out_val, engine_class, storage_obj);
		return SLIM_E_OK;
	}

	if (in_storage_type ==  SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT) {
		obj = (TWebStorageObject)slim_handle_zeroalloc(sizeof(iTLocalStorageObject));
	} else {
		obj = (TWebStorageObject)slim_handle_zeroalloc(sizeof(iTSessionStorageObject));
	}
	if (obj == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit;
	}
	if (!TDOMObj_GetPane(engine_class, in_parent, &pane)) {
		ret = SLIM_E_INVAL;
		goto exit_handle_free;
	}
	
	if (in_storage_type ==  SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT) {
		sop_url = TBrowserPane_GetPaneDomainWithoutSuperdomain(pane);
		if (sop_url == slim_nil) {
			goto exit_handle_free;
		}
		ret = slimLocalStorageObjectNewPeer(pane, &app_handle, sop_url);
		TURLString_Delete(sop_url);
		if (ret != SLIM_E_OK) {
			goto exit_handle_free;
		}
	}

	bind_class = &self->fPageDepotScriptEngine->fClass->fDOMBindClass;

	if (in_storage_type ==  SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT) {
		TWebStorageObject_SetProcTable(obj, &TLocalStorageObject_gProcTable);
	} else {
		TWebStorageObject_SetProcTable(obj, &TSessionStorageObject_gProcTable);
	}
	if (!TWebStorageObject_Initialize(obj, engine_class, bind_class, pane, app_handle)) {
		ret = SLIM_E_NOMEM;
		goto exit_delete_peer;
	}
	iobj =  TWebStorageObject_Locate(obj);
	iobj->fType = (in_storage_type == SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT) ? SLIM_WEBSTORAGE_TYPE_LOCAL : SLIM_WEBSTORAGE_TYPE_SESSION;
	TWebStorageObject_Unlocate(obj);

	entry.fWebStorageObj.fUserData = (slim_opaque)obj;

	storage_obj = TDOMBind_CreateBind(self, in_engine, &entry, TDOMObj_GetWindowPix(engine_class, in_parent),
		sizeof(TDOMBindWebStorageObjEntry), SLIM_DOM0_IF_Storage, out_val);
	if (storage_obj == TDOMObj_Nil) {
		ret = SLIM_E_NOMEM;
		goto exit_finalize;
	}
	jsFCell_SetVTable(&iTJSObject_CellObject(storage_obj)->b, &TWebStorageDOMOBJ_DOMObj_gVTable.b);
	return ret;

exit_finalize:
	TWebStorageObject_Finalize(obj, engine_class);
exit_delete_peer:
	if (in_storage_type ==  SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT) {
		sop_url = TBrowserPane_GetPaneDomainWithoutSuperdomain(pane);
		/* not care about memory allocation failed */
		slimLocalStorageObjectDeletePeer(pane, app_handle, sop_url);
		if (sop_url != slim_nil) {
			TURLString_Delete(sop_url);
		}
	}
exit_handle_free:
	slim_handle_free((slim_handle)obj);
exit:
	return ret;
}

void
TDOMBindWebStorageObjEntry_Delete(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind)
{
	TWebStorageObject obj;
	iTWebStorageObject *iobj;
	slim_pix window_pix;
	TURLString sop_url;

	obj = (TWebStorageObject)self->fUserData;
	iobj =  TWebStorageObject_Lock(obj);

	if (iobj->fType == SLIM_WEBSTORAGE_TYPE_LOCAL) {
		sop_url = TBrowserPane_GetPaneDomainWithoutSuperdomain(in_bind->fSelfPane);
		/* not care about memory allocation failed */
		slimLocalStorageObjectDeletePeer(in_bind->fSelfPane, iobj->fAppHandle, sop_url);
		if (sop_url != slim_nil) {
			TURLString_Delete(sop_url);
		}
	}

	TWebStorageObject_Unlock(obj);
	TWebStorageObject_Finalize(obj, in_bind->fScriptEngineClass);
	slim_handle_free((slim_handle)obj);

	self->fUserData = slim_nil;

	TDOMObj_ResetClass(in_bind->fScriptEngineClass, self->fBase.fObj, slim_false);

	window_pix = TDOMObj_GetWindowPix(TDOMBind_ScriptEngineClass(in_bind), self->fParent);
	if (window_pix != slim_pix_nil)
		DOMBind_DeleteDOMBindWindow(in_bind->fClass, window_pix);
}

#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */
