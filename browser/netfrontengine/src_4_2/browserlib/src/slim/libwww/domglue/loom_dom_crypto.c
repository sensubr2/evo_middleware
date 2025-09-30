/*
	loom_dom_crypto.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

#ifdef SLIM_CONFIG_USE_DOM_CRYPTO

/* Ugh!: default implementation */

static slim_int
CryptoBind_NotifyNew(TBrowser *in_browser, TBrowserPane *in_pane, slim_opaque *out_userdata)
{
	SLIM_DP(("CryptoBind::create crypto binding."));
	return SLIM_E_OK;
}

static void
CryptoBind_NotifyDelete(slim_opaque in_userdata)
{
	SLIM_DP(("CryptoBind::delete crypto binding."));
}

void 
TDOMBindCryptoInterface_Initialize(TDOMBindCryptoInterface *in_crypto_if)
{
	in_crypto_if->fNotifyNewProc = CryptoBind_NotifyNew;
	in_crypto_if->fNotifyDeleteProc = CryptoBind_NotifyDelete;
	in_crypto_if->fNotifyStartRandomProc = slim_nil;	/* Mozilla browsers don't support this method. */
	in_crypto_if->fRandomProc = slim_nil;
	in_crypto_if->fNotifyEndRandomProc = slim_nil;
	in_crypto_if->fNotifyStartSignTextProc = slim_nil;
	in_crypto_if->fSignTextProc = slim_nil;
	in_crypto_if->fNotifyEndSignTextProc = slim_nil;
	in_crypto_if->fNotifyStartKeyGenProc = slim_nil;
	in_crypto_if->fKeyGenProc = slim_nil;
	in_crypto_if->fNotifyEndKeyGenProc = slim_nil;
	in_crypto_if->fNotifyStartGenEnrollReqProc = slim_nil;
	in_crypto_if->fGenEnrollReqProc = slim_nil;
	in_crypto_if->fNotifyEndGenEnrollReqProc = slim_nil;
}

void
DOMBind_SetCryptoInterface(TDOMBindClass *in_class, TDOMBindCryptoInterface *in_crypto_if)
{
	slim_memcpy(&in_class->fCryptoIF, in_crypto_if, sizeof(TDOMBindCryptoInterface));
}

slim_bool
TDOMBind_CreateCryptoObj(TDOMBind *self, TScriptEngine in_engine, slim_pix in_window_pix, TDOMValue *out_val)
{
	slim_pix window_pix;
	TDOMBindEntry dummy;
	TDOMBindCryptoObjEntry *entry;
	TDOMObj crypto_obj;
	slim_int result;
	slim_pix entry_pix;
	TScriptEngineClass *engine_class;

	engine_class = TDOMBind_ScriptEngineClass(self);
	
	dummy.fBase.fType = SLIM_DOM_BIND_TYPE_CRYPTO_OBJECT;
	dummy.fBase.fFlag = SLIM_DOM_READWRITE;
	dummy.fBase.fObj = TDOMObj_Nil;
	dummy.fCryptoObj.fWindowPix = in_window_pix;

	crypto_obj = TDOMBind_FindBind(self, &dummy);
	if (crypto_obj) {
		TDOMValue_SetObj(out_val, engine_class, crypto_obj);
		return slim_true;
	}

	/* allocate new script object, DOM binding object and register binding table */
	crypto_obj = TDOMBind_CreateBind(self, in_engine, &dummy, in_window_pix,
				sizeof(TDOMBindCryptoObjEntry), SLIM_DOM0_IF_Crypto, out_val);

	if (TDOMObj_IsNil(crypto_obj))
		return slim_false;

	entry_pix = TDOMObj_GetBindPix(engine_class, crypto_obj);
	entry = (TDOMBindCryptoObjEntry *)TDOMBind_LockEntry(self, entry_pix);
	entry->fCryptoIF = &self->fClass->fCryptoIF;
	entry->fFlag = SLIM_FLAG_NONE;
	entry->fUserData = slim_nil; /* for safety */
	SLIM_ASSERT(entry->fCryptoIF->fNotifyNewProc);
	result = (*entry->fCryptoIF->fNotifyNewProc)(self->fClass->fBrowser, self->fSelfPane, &entry->fUserData);
	if (result != SLIM_E_OK) {
		crypto_obj = entry->fBase.fObj;
		window_pix = entry->fWindowPix;
		TDOMBind_UnlockEntry(self, entry_pix);
		TDOMBind_RemoveHash(self, entry_pix);
		TDOMBind_RemoveEntry(self, entry_pix);

		TDOMObj_ResetClass(self->fScriptEngineClass, crypto_obj, slim_false);
		DOMBind_DeleteDOMBindWindow(self->fClass, window_pix);
		TScriptEngine_SetMemoryError(in_engine);
		/* if error, reset out_val */
		if (out_val)
			TDOMValue_SetUndefined(out_val);
		return slim_false;
	}
	TDOMBind_UnlockEntry(self, entry_pix);

	return slim_true;
}

/* TDOMBindCryptoObjEntry */
void
TDOMBindCryptoObjEntry_Delete(TDOMBindCryptoObjEntry *self, TDOMBind *in_bind)
{
	DOMBindCrypto_NotifyDeleteProc delete_proc;

	slim_opaque userdata;

	TDOMObj_ResetClass(in_bind->fScriptEngineClass, self->fBase.fObj, slim_false);
	delete_proc = self->fCryptoIF->fNotifyDeleteProc;
	userdata = self->fUserData;

	SLIM_ASSERT(delete_proc);
	(*delete_proc)(userdata);
	
	if (self->fWindowPix != slim_pix_nil)
		DOMBind_DeleteDOMBindWindow(in_bind->fClass, self->fWindowPix);
}

slim_int 
TDOMBindCryptoObjEntry_NotifyStartRandom(TDOMBindCryptoObjEntry *self, TDOMBindCryptoRandomInfo *in_info)
{
	DOMBindCrypto_NotifyStartRandomProc start_random_proc;
	slim_opaque userdata;
	slim_int result;

	start_random_proc = self->fCryptoIF->fNotifyStartRandomProc;
	userdata = self->fUserData;

	if (start_random_proc) {
		result = (*start_random_proc)(userdata, in_info);
		if (result == SLIM_E_OK)
			TDOMBindCryptoObjEntry_MethodStart(self, SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_RANDOM);
		return result;
	} else {
		return SLIM_E_NOTSUPPORTED;
	}
}

slim_int 
TDOMBindCryptoObjEntry_Random(TDOMBindCryptoObjEntry *self, slim_char **out_random, slim_int *out_random_len)
{
	DOMBindCrypto_RandomProc random_proc;
	slim_opaque userdata;

	random_proc = self->fCryptoIF->fRandomProc;
	userdata = self->fUserData;

	SLIM_ASSERT(random_proc);
	return (*random_proc)(userdata, out_random, out_random_len);
}

void
TDOMBindCryptoObjEntry_NotifyEndRandom(TDOMBindCryptoObjEntry *self)
{
	DOMBindCrypto_NotifyEndRandomProc end_random_proc;
	slim_opaque userdata;

	end_random_proc = self->fCryptoIF->fNotifyEndRandomProc;
	userdata = self->fUserData;
	
	SLIM_ASSERT(end_random_proc);
	TDOMBindCryptoObjEntry_MethodEnd(self, SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_RANDOM);
	(*end_random_proc)(userdata);
}

slim_int 
TDOMBindCryptoObjEntry_NotifyStartSignText(TDOMBindCryptoObjEntry *self, TDOMBindCryptoSignTextInfo *in_info)
{
	DOMBindCrypto_NotifyStartSignTextProc start_signtext_proc;
	slim_opaque userdata;
	slim_int result;

	start_signtext_proc = self->fCryptoIF->fNotifyStartSignTextProc;
	userdata = self->fUserData;

	if (start_signtext_proc) {
		result = (*start_signtext_proc)(userdata, in_info);
		if (result == SLIM_E_OK)
			TDOMBindCryptoObjEntry_MethodStart(self, SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_SIGNTEXT);
		return result;
	} else {
		return SLIM_E_NOTSUPPORTED;
	}
}

slim_int
TDOMBindCryptoObjEntry_SignText(TDOMBindCryptoObjEntry *self, slim_char **out_signed_text, slim_int *out_signedtext_len)
{
	DOMBindCrypto_SignTextProc signtext_proc;
	slim_opaque userdata;

	signtext_proc = self->fCryptoIF->fSignTextProc;
	userdata = self->fUserData;

	SLIM_ASSERT(signtext_proc);
	return (*signtext_proc)(userdata, out_signed_text, out_signedtext_len);
}

void
TDOMBindCryptoObjEntry_NotifyEndSignText(TDOMBindCryptoObjEntry *self)
{
	DOMBindCrypto_NotifyEndSignTextProc end_signtext_proc;
	slim_opaque userdata;

	end_signtext_proc = self->fCryptoIF->fNotifyEndSignTextProc;
	userdata = self->fUserData;

	SLIM_ASSERT(end_signtext_proc);
	TDOMBindCryptoObjEntry_MethodEnd(self, SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_SIGNTEXT);
	(*end_signtext_proc)(userdata);
}

slim_int 
TDOMBindCryptoObjEntry_NotifyStartKeyGen(TDOMBindCryptoObjEntry *self, TDOMBindCryptoKeyGenInfo *in_info)
{
	DOMBindCrypto_NotifyStartKeyGenProc start_keygen_proc;
	slim_opaque userdata;
	slim_int result;

	start_keygen_proc = self->fCryptoIF->fNotifyStartKeyGenProc;
	userdata = self->fUserData;

	if (start_keygen_proc) {
		result = (*start_keygen_proc)(userdata, in_info);
		if (result == SLIM_E_OK)
			TDOMBindCryptoObjEntry_MethodStart(self, SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_KEYGEN);
		return result;
	} else {
		return SLIM_E_NOTSUPPORTED;
	}
}

slim_int
TDOMBindCryptoObjEntry_KeyGen(TDOMBindCryptoObjEntry *self, slim_char **out_publickey_hash, slim_int *out_publickeyhash_len)
{
	DOMBindCrypto_KeyGenProc keygen_proc;
	slim_opaque userdata;

	keygen_proc = self->fCryptoIF->fKeyGenProc;
	userdata = self->fUserData;

	SLIM_ASSERT(keygen_proc);
	return (*keygen_proc)(userdata, out_publickey_hash, out_publickeyhash_len);
}

void
TDOMBindCryptoObjEntry_NotifyEndKeyGen(TDOMBindCryptoObjEntry *self)
{
	DOMBindCrypto_NotifyEndKeyGenProc end_keygen_proc;
	slim_opaque userdata;

	end_keygen_proc = self->fCryptoIF->fNotifyEndKeyGenProc;
	userdata = self->fUserData;

	SLIM_ASSERT(end_keygen_proc);
	TDOMBindCryptoObjEntry_MethodEnd(self, SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_KEYGEN);
	(*end_keygen_proc)(userdata);
}

slim_int 
TDOMBindCryptoObjEntry_NotifyStartGenEnrollReq(TDOMBindCryptoObjEntry *self, TDOMBindCrypoGenEnrollReqInfo *in_info)
{
	DOMBindCrypto_NotifyStartGenEnrollReqProc start_enrollreq_proc;
	slim_opaque userdata;
	slim_int result;

	start_enrollreq_proc = self->fCryptoIF->fNotifyStartGenEnrollReqProc;
	userdata = self->fUserData;

	if (start_enrollreq_proc) {
		result = (*start_enrollreq_proc)(userdata, in_info);
		if (result == SLIM_E_OK)
			TDOMBindCryptoObjEntry_MethodStart(self, SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_GENENROLLREQ);
		return result;
	} else {
		return SLIM_E_NOTSUPPORTED;
	}
}

slim_int
TDOMBindCryptoObjEntry_GenEnrollReq(TDOMBindCryptoObjEntry *self, slim_char **out_enroll_req, slim_int *out_enrollreq_len)
{
	DOMBindCrypto_GenEnrollReqProc enroll_proc;
	slim_opaque userdata;

	enroll_proc = self->fCryptoIF->fGenEnrollReqProc;
	userdata = self->fUserData;

	SLIM_ASSERT(enroll_proc);
	return (*enroll_proc)(userdata, out_enroll_req, out_enrollreq_len);
}

void
TDOMBindCryptoObjEntry_NotifyEndGenEnrollReq(TDOMBindCryptoObjEntry *self)
{
	DOMBindCrypto_NotifyEndGenEnrollReqProc end_enrollreq_proc;
	slim_opaque userdata;

	end_enrollreq_proc = self->fCryptoIF->fNotifyEndGenEnrollReqProc;
	userdata = self->fUserData;

	SLIM_ASSERT(end_enrollreq_proc);
	TDOMBindCryptoObjEntry_MethodEnd(self, SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_GENENROLLREQ);
	(*end_enrollreq_proc)(userdata);
}

#endif /* SLIM_CONFIG_USE_DOM_CRYPTO */

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */


