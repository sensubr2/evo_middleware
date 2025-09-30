/*
	slim_cert_db.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

/*---------
	Util
 ---------*/

SLIM_API slim_bool
TCertFindInfo_MatchByItem(TCertFindInfo *self, TCertStoreItem *in_item)
{
	slim_bool match;

	if ((self->fFrom & (1 << in_item->fCertType)) == 0)
		return slim_false;

	SLIM_ASSERT(in_item->fData != slim_nil);
	SLIM_ASSERT(in_item->fDataLen > 0);

	switch (self->fKeyType) {
	case SLIM_CERT_KEYTYPE_ENUM:
		match = slim_true;
		break;
	case SLIM_CERT_KEYTYPE_NAME:
		match = (in_item->fName != slim_nil && in_item->fNameLen > 0 &&
				 slim_ss_streq_cs(in_item->fName, in_item->fNameLen, self->fKey.uName));
		break;
	case SLIM_CERT_KEYTYPE_ISSUER:
		SLIM_ASSERT(self->fKey.uDN != slim_nil);
		SLIM_ASSERT(in_item->fIssuerOfs >= 0);
		SLIM_ASSERT(in_item->fIssuerLen > 0);
		match = TCertDN_IsSameSS(self->fKey.uDN, in_item->fData + in_item->fIssuerOfs, in_item->fIssuerLen);
		break;
	case SLIM_CERT_KEYTYPE_SUBJECT:
		SLIM_ASSERT(self->fKey.uDN != slim_nil);
		SLIM_ASSERT(in_item->fSubjectOfs >= 0);
		SLIM_ASSERT(in_item->fSubjectLen > 0);
		match = TCertDN_IsSameSS(self->fKey.uDN, in_item->fData + in_item->fSubjectOfs, in_item->fSubjectLen);
		break;
	case SLIM_CERT_KEYTYPE_CERT:
		SLIM_ASSERT(self->fKey.uCert != slim_nil);
		SLIM_ASSERT(in_item->fSerialNumberOfs >= 0);
		SLIM_ASSERT(in_item->fSerialNumberLen > 0);
		SLIM_ASSERT(in_item->fIssuerOfs >= 0);
		SLIM_ASSERT(in_item->fIssuerLen > 0);
		match = (self->fKey.uCert->fSerNo.fLen == in_item->fSerialNumberLen &&
				 slim_memcmp(self->fKey.uCert->fSerNo.fData, in_item->fData + in_item->fSerialNumberOfs, in_item->fSerialNumberLen) == 0 &&
				 TCertDN_IsSameSS(&self->fKey.uCert->fIssuer, in_item->fData + in_item->fIssuerOfs, in_item->fIssuerLen));
		break;
	case SLIM_CERT_KEYTYPE_CRL:
		SLIM_ASSERT(self->fKey.uCRL != slim_nil);
		SLIM_ASSERT(in_item->fIssuerOfs >= 0);
		SLIM_ASSERT(in_item->fIssuerLen > 0);
		match = TCertDN_IsSameSS(&self->fKey.uCRL->fIssuer, in_item->fData + in_item->fIssuerOfs, in_item->fIssuerLen);
		break;
	case SLIM_CERT_KEYTYPE_DERCERT:
	case SLIM_CERT_KEYTYPE_DERCRL:
		match = (self->fKey.uDER.fLen == in_item->fDataLen &&
				 slim_memcmp(self->fKey.uDER.fPtr, in_item->fData, in_item->fDataLen) == 0);
		break;
	default:
		SLIM_ASSERT(slim_false);
		match = slim_false;
		break;
	}

	return match;
}


/*----------------------
	Certificate Store
 ----------------------*/

struct TCertStoreProcArg_VerifyCert_ {
	TCert *fCert;
	slim_int fRecFlag;
	slim_int fCheckFlag;
	slim_time *fTime;
	TCertDBManager *fCertDBManager;
	slim_int fResult;
	slim_int fRootStoreType;
	slim_opaque fRootID;
};
typedef struct TCertStoreProcArg_VerifyCert_ TCertStoreProcArg_VerifyCert;

struct TCertStoreProcArg_VerifyCRL_ {
	TCRL *fCRL;
	slim_time *fTime;
	slim_int fResult;
};
typedef struct TCertStoreProcArg_VerifyCRL_ TCertStoreProcArg_VerifyCRL;

struct TCertStoreProcArg_CheckRevocation_ {
	TCert *fCert;
	slim_int fRecFlag;
	slim_time *fTime;
	slim_int fResult;
};
typedef struct TCertStoreProcArg_CheckRevocation_ TCertStoreProcArg_CheckRevocation;

struct TCertStoreProcArg_MakeCertList_ {
	TCertList fCertList;
	slim_bool fRef;
	slim_int fResult;
};
typedef struct TCertStoreProcArg_MakeCertList_ TCertStoreProcArg_MakeCertList;

struct TCertStoreProcArg_EnumerateItem_ {
	TCertStoreEnumerateItemProc fProc;
	slim_opaque fAux;
	slim_int fResult;
};
typedef struct TCertStoreProcArg_EnumerateItem_ TCertStoreProcArg_EnumerateItem;

union TCertStoreProcArg_ {
	TCertStoreProcArg_VerifyCert uVerifyCert;
	TCertStoreProcArg_VerifyCRL uVerifyCRL;
	TCertStoreProcArg_CheckRevocation uCheckRevocation;
	TCertStoreProcArg_MakeCertList uMakeCertList;
	TCertStoreProcArg_EnumerateItem uEnumerateItem;
};
typedef union TCertStoreProcArg_ TCertStoreProcArg;

typedef slim_int (*TCertStoreProc)(TCertStore *self, slim_opaque in_dsec, slim_opaque in_id, TCertStoreProcArg *in_arg);

struct TCertStoreForeachArg_ {
	TCertFindInfo fFindInfo;
	TCertStoreProc fProc;
	TCertStoreProcArg fProcArg;
};
typedef struct TCertStoreForeachArg_ TCertStoreForeachArg;

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_NOTFOUND
		SLIM_E_GENERIC
*/
static slim_int
TCertStore_Foreach(TCertStore *self, slim_opaque in_desc, TCertStoreForeachArg *in_arg)
{
	slim_int result, poll;
	slim_opaque ctx, id;

	SLIM_ENTER(TCertStore_Foreach);

	result = (*self->fBeginFindProc)(self, in_desc, &ctx);
	if (result != SLIM_E_OK) {
		return result;
	}
 	for (;;) {
		result = (*self->fFindNextProc)(self, in_desc, ctx, &in_arg->fFindInfo, &id);
		if (result != SLIM_E_OK)
			break;
		poll = (*in_arg->fProc)(self, in_desc, id, &in_arg->fProcArg);
		if (poll != SLIM_POLL_CONTINUE)
			break;
	}
	(*self->fEndFindProc)(self, in_desc, ctx);

	return result;
}

/*
	Return Value:
		SLIM_POLL_CONTINUE
		SLIM_POLL_BREAK
*/
static slim_int
TCertStore_VerifyCert(TCertStore *self, slim_opaque in_desc, slim_opaque in_id, 
					  TCertStoreProcArg_VerifyCert *in_arg)
{
	slim_int result;
	TCert *root;
	TCertStoreItem item;

	result = SLIM_CERT_E_OK;
	root = slim_nil;

	result = (*self->fOpenItemProc)(self, in_desc, in_id, &item);
	if (result == SLIM_E_NOTFOUND) {
		return SLIM_POLL_CONTINUE;
	} else if (result != SLIM_E_OK) {
		in_arg->fResult = (result == SLIM_E_NOMEM ? SLIM_CERT_E_NOMEM : SLIM_CERT_E_DB);
		return SLIM_POLL_BREAK;
	}

	in_arg->fRootStoreType = item.fStoreType;
	in_arg->fRootID = in_id;

	if ((item.fFlag & in_arg->fRecFlag) == 0) {
		result = SLIM_CERT_E_TRUST;
		goto end;	/* Ugh!: should continue to search */
	}

	root = Cert_New();
	if (root == slim_nil) {
		result = SLIM_CERT_E_NOMEM;
		goto end;
	}

	result = TCert_Decode(root, item.fData, item.fDataLen);
	if (result != SLIM_CERT_E_OK) {
		goto end;
	}

	result |= TCert_Verify(in_arg->fCert, root, SLIM_CERT_CHECK_NONE);
	if (in_arg->fTime == slim_nil || 
		slim_time_cmp_less_than(in_arg->fTime, &root->fValidityStart) || 
		slim_time_cmp_greater_than(in_arg->fTime, &root->fValidityEnd))
		result |= SLIM_CERT_E_ROOT_EXPIRED;

end:
	if (root != slim_nil)
		TCert_Delete(root);

	(*self->fCloseItemProc)(self, in_desc, in_id, &item);

	in_arg->fResult = result;

	return SLIM_POLL_BREAK;
}

/*
	Return Value:
		SLIM_POLL_CONTINUE
		SLIM_POLL_BREAK
*/
static slim_int
TCertStore_VerifyCRL(TCertStore *self, slim_opaque in_desc, slim_opaque in_id, 
					 TCertStoreProcArg_VerifyCRL *in_arg)
{
	TCert *root;
	slim_int result;
	TCertStoreItem item;

	root = slim_nil;

	result = (*self->fOpenItemProc)(self, in_desc, in_id, &item);
	if (result == SLIM_E_NOTFOUND) {
		return SLIM_POLL_CONTINUE;
	} else if (result != SLIM_E_OK) {
		in_arg->fResult = (result == SLIM_E_NOMEM ? SLIM_CRL_E_NOMEM : SLIM_CRL_E_DB);
		return SLIM_POLL_BREAK;
	}

	if ((item.fFlag & SLIM_CDBREC_FLAG_TRUST_FOR_CRL) == 0) {
		in_arg->fResult = SLIM_CRL_E_TRUST;
		goto end;	/* Ugh!: should continue to search */
	}

	root = Cert_New();
	if (root == slim_nil) {
		in_arg->fResult = SLIM_CRL_E_NOMEM;
		goto end;
	}

	result = TCert_Decode(root, item.fData, item.fDataLen);
	if (result != SLIM_CERT_E_OK)
		in_arg->fResult = SLIM_CRL_E_DECODE;
	else
		in_arg->fResult = TCRL_Verify(in_arg->fCRL, root, in_arg->fTime);

end:
	if (root != slim_nil)
		TCert_Delete(root);

	(*self->fCloseItemProc)(self, in_desc, in_id, &item);

	return SLIM_POLL_BREAK;
}

/*
	Return Value:
		SLIM_POLL_CONTINUE
		SLIM_POLL_BREAK
*/
static slim_int
TCertStore_CheckRevocation(TCertStore *self, slim_opaque in_desc, slim_opaque in_id, 
						   TCertStoreProcArg_CheckRevocation *in_arg)
{
	slim_int result;
	TCRL *crl;
	TCertStoreItem item;

	crl = slim_nil;

	result = (*self->fOpenItemProc)(self, in_desc, in_id, &item);
	if (result == SLIM_E_NOTFOUND) {
		return SLIM_POLL_CONTINUE;
	} else if (result != SLIM_E_OK) {
		in_arg->fResult = (result == SLIM_E_NOMEM ? SLIM_CERT_E_NOMEM : SLIM_CERT_E_DB);
		return SLIM_POLL_BREAK;
	}

	if ((item.fFlag & in_arg->fRecFlag) == 0) {
		in_arg->fResult = SLIM_CERT_E_NOCRL;
		goto end;	/* Ugh!: should continue to search */
	}

	crl = CRL_New();
	if (crl == slim_nil) {
		in_arg->fResult = SLIM_CERT_E_NOMEM;
		goto end;
	}

	result = TCRL_Decode(crl, item.fData, item.fDataLen);
	if (result != SLIM_CRL_E_OK) {
		in_arg->fResult = SLIM_CERT_E_DECODE;
		goto end;
	}

	if (TCRL_IsCertRevoked(crl, &in_arg->fCert->fSerNo, in_arg->fTime))
		in_arg->fResult = SLIM_CERT_E_REVOKED;
	else
		in_arg->fResult = SLIM_CERT_E_OK;

end:
	if (crl != slim_nil)
		TCRL_Delete(crl);

	(*self->fCloseItemProc)(self, in_desc, in_id, &item);

	return SLIM_POLL_BREAK;
}

/*
	Return Value:
		SLIM_POLL_CONTINUE
		SLIM_POLL_BREAK
*/
static slim_int
TCertStore_MakeCertList(TCertStore *self, slim_opaque in_desc, slim_opaque in_id, 
						TCertStoreProcArg_MakeCertList *in_arg)
{
	slim_int result;
	TCertStoreItem item;
	TCertListItem list_item;

	result = (*self->fOpenItemProc)(self, in_desc, in_id, &item);
	if (result == SLIM_E_NOTFOUND) {
		return SLIM_POLL_CONTINUE;
	} else if (result != SLIM_E_OK) {
		in_arg->fResult = result;
		return SLIM_POLL_BREAK;
	}

	list_item.fFlag = (SLIM_CERTLIST_FLAG_BROWSER | item.fCertType);
	list_item.fVerificationResults = SLIM_CERT_E_OK;
	if (in_arg->fRef) {
		list_item.u.Rec.fStoreType = item.fStoreType;
		list_item.u.Rec.fID = in_id;
	} else {
		list_item.fFlag |= SLIM_CERTLIST_FLAG_HANDLE;
		list_item.u.Hdl.fHdl = slim_handle_alloc(item.fDataLen);
		if (list_item.u.Hdl.fHdl == slim_nil) {
			in_arg->fResult = SLIM_E_NOMEM;
			goto err;
		}
		slim_memcpy(slim_handle_locate(list_item.u.Hdl.fHdl), item.fData, item.fDataLen);
		slim_handle_unlocate(list_item.u.Hdl.fHdl);
		list_item.u.Hdl.fLen = item.fDataLen;
	}

	if (TCertList_Append(in_arg->fCertList, &list_item) < 0) {
		if (!in_arg->fRef)
			slim_handle_free(list_item.u.Hdl.fHdl);
		in_arg->fResult = SLIM_E_NOMEM;
		goto err;
	}

	(*self->fCloseItemProc)(self, in_desc, in_id, &item);

	return SLIM_POLL_CONTINUE;

err:
	(*self->fCloseItemProc)(self, in_desc, in_id, &item);

	return SLIM_POLL_BREAK;
}

/*
	Return Value:
		SLIM_POLL_CONTINUE
		SLIM_POLL_BREAK
*/
static slim_int
TCertStore_EnumerateItem(TCertStore *self, slim_opaque in_desc, slim_opaque in_id, 
						 TCertStoreProcArg_EnumerateItem *in_arg)
{
	slim_int result;
	TCertStoreItem item;

	result = (*self->fOpenItemProc)(self, in_desc, in_id, &item);
	if (result == SLIM_E_NOTFOUND) {
		return SLIM_POLL_CONTINUE;
	} else if (result != SLIM_E_OK) {
		in_arg->fResult = result;
		return SLIM_POLL_BREAK;
	}

	result = (*in_arg->fProc)(in_id, &item, in_arg->fAux);

	(*self->fCloseItemProc)(self, in_desc, in_id, &item);

	in_arg->fResult = result;

	return (result == SLIM_E_OK ? SLIM_POLL_CONTINUE : SLIM_POLL_BREAK);
}


/*-------------------------
	Certificate Database
 -------------------------*/

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_WOULDBLOCK
		SLIM_E_NOMEM
		SLIM_E_GENERIC
*/
static slim_int
TCertDB_Open(TCertDB *self, slim_int in_mode, TCertDBDesc *out_desc)
{
	slim_int i;
	slim_int result;
	TCertStore *store;

	for (i = 0; i < SLIM_CERT_STORE_TYPES; ++i) {
		store = self->fStore[i];
		if (store == slim_nil)
			continue;
		result = (*store->fOpenProc)(store, in_mode, &out_desc->fCertStoreDesc[i]);
		if (result != SLIM_E_OK)
			goto err;
	}

	return SLIM_E_OK;

err:
	while (--i >= 0) {
		store = self->fStore[i];
		if (store != slim_nil)
			(*store->fCloseProc)(store, out_desc->fCertStoreDesc[i]);
	}

	return result;
}

/*
	Return Value:
		None
*/
static void
TCertDB_Close(TCertDB *self, TCertDBDesc *in_desc)
{
	slim_int i;
	TCertStore *store;

	for (i = 0; i < SLIM_CERT_STORE_TYPES; ++i) {
		store = self->fStore[i];
		if (store == slim_nil)
			continue;
		(*store->fCloseProc)(store, in_desc->fCertStoreDesc[i]);
	}
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_NOTFOUND
		SLIM_E_GENERIC
*/
static slim_int
TCertDB_Foreach(TCertDB *self, TCertDBDesc *in_desc, TCertStoreForeachArg *in_arg)
{
	slim_int i, result;
	TCertStore *store;

	result = SLIM_E_NOTFOUND;

	for (i = 0; i < SLIM_CERT_STORE_TYPES; ++i) {
		store = self->fStore[i];
		if (store == slim_nil)
			continue;
		result = TCertStore_Foreach(store, in_desc->fCertStoreDesc[i], in_arg);
		if (result != SLIM_E_NOTFOUND)
			break;
	}

	return result;
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_NOTFOUND
		SLIM_E_GENERIC
*/
static slim_int
TCertDB_Rename(TCertDB *self, TCertDBDesc *in_desc, slim_int in_store_type, 
			   slim_opaque in_id, slim_byte *in_name, slim_int in_name_len)
{
	TCertStore *store;
	TCertStoreItem item;

	item.fName = in_name;
	item.fNameLen = in_name_len;

	store = self->fStore[in_store_type];
	if (store == slim_nil)
		return SLIM_E_GENERIC;

	return (*store->fUpdateProc)(
				store, in_desc->fCertStoreDesc[in_store_type], 
				in_id, &item, SLIM_CERTSTORE_UPDATE_NAME);
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_NOTFOUND
		SLIM_E_GENERIC
*/
static slim_int
TCertDB_UpdateFlag(TCertDB *self, TCertDBDesc *in_desc, slim_int in_store_type, slim_opaque in_id, 
				   slim_int in_flag, slim_bool in_set)
{
	slim_int flag;
	slim_int result;
	TCertStore *store;
	slim_opaque desc;
	TCertStoreItem item;

	store = self->fStore[in_store_type];
	if (store == slim_nil)
		return SLIM_E_GENERIC;

	desc = in_desc->fCertStoreDesc[in_store_type];

	result = (*store->fOpenItemProc)(store, desc, in_id, &item);
	if (result != SLIM_E_OK)
		return result;

	flag = item.fFlag;

	if (in_set)
		item.fFlag |= in_flag;
	else
		item.fFlag &= ~in_flag;

	if (flag != item.fFlag)
		result = (*store->fUpdateProc)(store, desc, in_id, &item, SLIM_CERTSTORE_UPDATE_FLAG);
	else
		result = SLIM_E_OK;

	(*store->fCloseItemProc)(store, desc, in_id, &item);

	return result;
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_CERTSTORE_E_FULL
		SLIM_E_GENERIC
*/
static slim_int
TCertDB_Import(TCertDB *self, TCertDBDesc *in_desc, TCertStoreItem *in_item, slim_opaque *out_id)
{
	TCertStore *store;

	store = self->fStore[in_item->fStoreType];
	if (store == slim_nil)
		return SLIM_E_GENERIC;

	return (*store->fImportProc)(store, in_desc->fCertStoreDesc[in_item->fStoreType], in_item, out_id);
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_NOTFOUND
		SLIM_E_GENERIC
*/
static slim_int
TCertDB_Remove(TCertDB *self, TCertDBDesc *in_desc, slim_int in_store_type, slim_opaque in_id)
{
	TCertStore *store;

	store = self->fStore[in_store_type];
	if (store == slim_nil)
		return SLIM_E_GENERIC;

	return (*store->fDeleteProc)(store, in_desc->fCertStoreDesc[in_store_type], in_id);
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_NOTFOUND
		SLIM_E_GENERIC
*/
static slim_int
TCertDB_OpenItem(TCertDB *self, TCertDBDesc *in_desc, slim_int in_store_type, slim_opaque in_id, TCertStoreItem *out_item)
{
	TCertStore *store;

	store = self->fStore[in_store_type];
	if (store == slim_nil)
		return SLIM_E_GENERIC;

	return (*store->fOpenItemProc)(store, in_desc->fCertStoreDesc[in_store_type], in_id, out_item);
}

/*
	Return Value:
		None
*/
static void
TCertDB_CloseItem(TCertDB *self, TCertDBDesc *in_desc, slim_int in_store_type, slim_opaque in_id, TCertStoreItem *in_item)
{
	TCertStore *store;

	store = self->fStore[in_store_type];
	if (store != slim_nil)
		(*store->fCloseItemProc)(store, in_desc->fCertStoreDesc[in_store_type], in_id, in_item);
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_NOTFOUND
		SLIM_E_GENERIC
*/
static slim_int
TCertDB_Find(TCertDB *self, TCertDBDesc *in_desc, TCertFindInfo *in_info, 
			 slim_int *out_store_type, slim_opaque *out_id)
{
	slim_int i, result;
	TCertStore *store;
	slim_opaque ctx, desc, id;

	SLIM_ASSERT(out_store_type != slim_nil);
	SLIM_ASSERT(out_id != slim_nil);

	result = SLIM_E_NOTFOUND;

	for (i = 0; i < SLIM_CERT_STORE_TYPES; ++i) {
		store = self->fStore[i];
		if (store == slim_nil)
			continue;
		desc = in_desc->fCertStoreDesc[i];
		result = (*store->fBeginFindProc)(store, desc, &ctx);
		if (result != SLIM_E_OK)
			break;
		result = (*store->fFindNextProc)(store, desc, ctx, in_info, &id);
		(*store->fEndFindProc)(store, desc, ctx);
		if (result == SLIM_E_OK) {
			*out_store_type = i;
			*out_id = id;
		}
		if (result != SLIM_E_NOTFOUND)
			break;
	}

	return result;
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_NOTFOUND
		SLIM_E_GENERIC
*/
static slim_int
TCertDB_Update(TCertDB *self, TCertDBDesc *in_desc, slim_int in_store_type, slim_opaque in_id, TCertStoreItem *in_item)
{
	TCertStore *store;

	store = self->fStore[in_store_type];
	if (store == slim_nil)
		return SLIM_E_GENERIC;

	return (*store->fUpdateProc)(store, in_desc->fCertStoreDesc[in_store_type], in_id, in_item, SLIM_CERTSTORE_UPDATE_ALL);
}

/*
	Return Value:
		None
*/
void
TCertDB_Initialize(TCertDB *self)
{
	slim_int i;

	for (i = 0; i < SLIM_CERT_STORE_TYPES; ++i)
		self->fStore[i] = slim_nil;
}

/*
	Return Value:
		None
*/
void
TCertDB_Finalize(TCertDB *self)
{
}

/*
	Return Value:
		None
*/
slim_int
TCertDB_RegisterStore(TCertDB *self, slim_int in_type, TCertStore *in_store)
{
	if (in_type < SLIM_CERT_STORE_TYPE_ROM || in_type > SLIM_CERT_STORE_TYPE_EXT)
		return SLIM_E_GENERIC;

	if (in_store == slim_nil ||
		in_store->fOpenProc == slim_nil ||
		in_store->fCloseProc == slim_nil ||
		in_store->fImportProc == slim_nil ||
		in_store->fDeleteProc == slim_nil ||
		in_store->fBeginFindProc == slim_nil ||
		in_store->fFindNextProc == slim_nil ||
		in_store->fEndFindProc == slim_nil ||
		in_store->fOpenItemProc == slim_nil ||
		in_store->fCloseItemProc == slim_nil ||
		in_store->fUpdateProc == slim_nil)
		return SLIM_E_GENERIC;

	self->fStore[in_type] = in_store;

	return SLIM_E_OK;
}


#ifdef SLIM_CONFIG_MULTITHREAD
/*
	Return Value:
		None
*/
void
TCertDB_SetMutex(TCertDB *self, slim_opaque in_mutex)
{
}
#endif /* SLIM_CONFIG_MULTITHREAD */


/*=================================
	Certificate Database Manager
 =================================*/

/*
	Return Value:
		None
*/
void
TCertDBManager_Initialize(TCertDBManager *self, TCertDB *in_db)
{
	SLIM_ASSERT(in_db != slim_nil);

	self->fFlag = SLIM_FLAG_NONE;
	self->fDB = in_db;
}

/*
	Return Value:
		None
*/
void
TCertDBManager_Finalize(TCertDBManager *self)
{
	SLIM_ASSERT((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0);

	self->fFlag = SLIM_FLAG_NONE;
	self->fDB = slim_nil;
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_WOULDBLOCK
		SLIM_E_NOMEM
		SLIM_E_GENERIC
*/
slim_int
TCertDBManager_OpenDB(TCertDBManager *self, slim_int in_mode)
{
	slim_int result;

	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) != 0)
		return SLIM_E_GENERIC;

	result = TCertDB_Open(self->fDB, in_mode, &self->fDesc);
	if (result != SLIM_E_OK)
		return result;

	self->fFlag |= SLIM_CERTDBM_FLAG_OPENED;

	return SLIM_E_OK;
}

/*
	Return Value:
		None
*/
void
TCertDBManager_CloseDB(TCertDBManager *self)
{
	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return;

	TCertDB_Close(self->fDB, &self->fDesc);

	self->fFlag &= ~SLIM_CERTDBM_FLAG_OPENED;
}

/*
	Return Value:
		SLIM_CERT_E_XXX
*/
slim_int
TCertDBManager_VerifyCert(TCertDBManager *self, TCert *in_cert, slim_int in_rec_flag, slim_int in_check_flag, 
						  slim_time *in_time, slim_int *out_root_store_type, slim_opaque *out_root_id)
{
	slim_int result;
	TCertStoreForeachArg arg;

	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return SLIM_CERT_E_DB;

	arg.fFindInfo.fFrom = SLIM_CERT_TYPEFLAG_ROOT;
	arg.fFindInfo.fKeyType = SLIM_CERT_KEYTYPE_SUBJECT;
	arg.fFindInfo.fKey.uDN = &in_cert->fIssuer;

	arg.fProc = (TCertStoreProc)TCertStore_VerifyCert;

	arg.fProcArg.uVerifyCert.fCert = in_cert;
	arg.fProcArg.uVerifyCert.fRecFlag = in_rec_flag;
	arg.fProcArg.uVerifyCert.fCheckFlag = in_check_flag;
	arg.fProcArg.uVerifyCert.fTime = in_time;
	arg.fProcArg.uVerifyCert.fCertDBManager = self;
	arg.fProcArg.uVerifyCert.fResult = SLIM_CERT_E_NOISSUER;
	arg.fProcArg.uVerifyCert.fRootStoreType = SLIM_CERT_STORE_TYPE_NONE;

	result = TCertDB_Foreach(self->fDB, &self->fDesc, &arg);

	switch (result) {
	case SLIM_E_OK:
		result = arg.fProcArg.uVerifyCert.fResult;
		break;
	case SLIM_E_NOMEM:
		result = SLIM_CERT_E_NOMEM;
		break;
	case SLIM_E_NOTFOUND:
		result = SLIM_CERT_E_NOISSUER;
		break;
	default:
		result = SLIM_CERT_E_DB;
		break;
	}
 
	*out_root_store_type = arg.fProcArg.uVerifyCert.fRootStoreType;
	*out_root_id = arg.fProcArg.uVerifyCert.fRootID;

	return result;
}

/*
	Return Value:
		SLIM_CERT_E_XXX
*/
slim_int
TCertDBManager_VerifyCertList(TCertDBManager *self, TCertList in_list, slim_int in_check_flags, 
							  slim_char *in_server_name, slim_time *in_time)
{
	slim_int result, err;
	slim_int store_type;
	slim_int rec_flag;
	slim_int index;
	slim_bool append;
	slim_opaque id;
	TCert *cert;

	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return SLIM_CERT_E_DB;

	result = TCertList_Verify(in_list, in_check_flags, in_server_name, in_time, self);

	if (TCertList_BeginDecodeLast(in_list, &cert) != SLIM_E_OK)
		return result;

	store_type = SLIM_CERT_STORE_TYPE_NONE;
	rec_flag = (TCertList_Type(in_list) == SLIM_CERTLIST_TYPE_SERVER ? SLIM_CDBREC_FLAG_TRUST_FOR_SERVER : SLIM_CDBREC_FLAG_TRUST_FOR_CLIENT);

	result |= TCertDBManager_VerifyCert(self, cert, rec_flag, in_check_flags, in_time, &store_type, &id);

	if (TCert_IsRoot(cert)) {
		append = slim_false;
		in_check_flags &= ~SLIM_CERT_CHECK_BC;
	} else {
		append = slim_true;
	}

	TCertList_EndDecode(in_list, cert);

	if (store_type == SLIM_CERT_STORE_TYPE_NONE)
		return result;

	cert = Cert_NewX(slim_true);
	if (cert == slim_nil)
		return (result | SLIM_CERT_E_NOMEM);

	err = TCertDBManager_OpenItem(self, store_type, id, cert->fStoreItem);
	if (err != SLIM_E_OK) {
		TCert_Delete(cert);
		if (err == SLIM_E_NOMEM)
			return (result | SLIM_CERT_E_NOMEM);
		return (result | SLIM_CERT_E_DB);
	}

	err = TCert_Decode(cert, cert->fStoreItem->fData, cert->fStoreItem->fDataLen);
	if (err == SLIM_CERT_E_OK) {
		err |= TCert_Verify(cert, cert, SLIM_CERT_CHECK_NONE);
		err |= TCert_Check(cert, rec_flag, in_check_flags, TCertList_Length(in_list), slim_nil, in_time, self);
	}

	if (append) {
		index = TCertList_AppendSS(in_list, cert->fStoreItem->fData, cert->fStoreItem->fDataLen, SLIM_CERTLIST_FLAG_BROWSER);
		if (index >= 0) {
			TCertList_SetVerificationResults(in_list, index, err);
		} else {
			err = SLIM_CERT_E_NOMEM;
		}
	}

	TCertDBManager_CloseItem(self, store_type, id, cert->fStoreItem);

	TCert_Delete(cert);

	return (result | err);
}

/*
	Return Value:
		SLIM_CRL_E_XXX
*/
slim_int
TCertDBManager_VerifyCRL(TCertDBManager *self, TCRL *in_crl, slim_time *in_time)
{
	slim_int result;
	TCertStoreForeachArg arg;

	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return SLIM_CRL_E_DB;

	arg.fFindInfo.fFrom = SLIM_CERT_TYPEFLAG_ROOT;
	arg.fFindInfo.fKeyType = SLIM_CERT_KEYTYPE_SUBJECT;
	arg.fFindInfo.fKey.uDN = &in_crl->fIssuer;

	arg.fProc = (TCertStoreProc)TCertStore_VerifyCRL;

	arg.fProcArg.uVerifyCRL.fCRL = in_crl;
	arg.fProcArg.uVerifyCRL.fTime = in_time;
	arg.fProcArg.uVerifyCRL.fResult = SLIM_CRL_E_NOISSUER;

	result = TCertDB_Foreach(self->fDB, &self->fDesc, &arg);

	switch (result) {
	case SLIM_E_OK:
		result = arg.fProcArg.uVerifyCRL.fResult;
		break;
	case SLIM_E_NOMEM:
		result = SLIM_CRL_E_NOMEM;
		break;
	case SLIM_E_NOTFOUND:
		result = SLIM_CRL_E_NOISSUER;
		break;
	default:
		result = SLIM_CRL_E_DB;
		break;
	}

	return result;
}

/*
	Return Value:
		SLIM_CERT_E_XXX
*/
slim_int
TCertDBManager_CheckRevocation(TCertDBManager *self, TCert *in_cert, slim_int in_rec_flag, slim_time *out_time)
{
	slim_int result;
	TCertStoreForeachArg arg;

	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return SLIM_CERT_E_DB;

	arg.fFindInfo.fFrom = SLIM_CERT_TYPEFLAG_CRL;
	arg.fFindInfo.fKeyType = SLIM_CERT_KEYTYPE_ISSUER;
	arg.fFindInfo.fKey.uDN = &in_cert->fIssuer;

	arg.fProc = (TCertStoreProc)TCertStore_CheckRevocation;

	arg.fProcArg.uCheckRevocation.fCert = in_cert;
	arg.fProcArg.uCheckRevocation.fRecFlag = in_rec_flag;
	arg.fProcArg.uCheckRevocation.fTime = out_time;
	arg.fProcArg.uCheckRevocation.fResult = SLIM_CERT_E_NOCRL;

	result = TCertDB_Foreach(self->fDB, &self->fDesc, &arg);

	switch (result) {
	case SLIM_E_OK:
		result = arg.fProcArg.uCheckRevocation.fResult;
		break;
	case SLIM_E_NOMEM:
		result = SLIM_CERT_E_NOMEM;
		break;
	case SLIM_E_NOTFOUND:
		result = SLIM_CERT_E_NOCRL;
		break;
	default:
		result = SLIM_CERT_E_DB;
		break;
	}

	return result;
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_GENERIC
*/
slim_int
TCertDBManager_EnumerateItem(TCertDBManager *self, TCertFindInfo *in_info, 
							 TCertStoreEnumerateItemProc in_proc, slim_opaque in_aux)
{
	slim_int result;
	TCertStoreForeachArg arg;

	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return SLIM_E_GENERIC;

	arg.fFindInfo = *in_info;
	
	arg.fProc = (TCertStoreProc)TCertStore_EnumerateItem;

	arg.fProcArg.uEnumerateItem.fProc = in_proc;
	arg.fProcArg.uEnumerateItem.fAux = in_aux;
	arg.fProcArg.uEnumerateItem.fResult = SLIM_E_OK;

	result = TCertDB_Foreach(self->fDB, &self->fDesc, &arg);

	switch (result) {
	case SLIM_E_OK:
		result = arg.fProcArg.uEnumerateItem.fResult;
		break;
	case SLIM_E_NOTFOUND:
		result = SLIM_E_OK;
		break;
	default:
		break;
	}

	return result;
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_GENERIC
*/
static slim_int
TCertDBManager_MakeCertListX(TCertDBManager *self, TCertList in_list, slim_int in_from, slim_bool in_ref)
{
	slim_int result;
	TCertStoreForeachArg arg;

	SLIM_ASSERT((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) != 0);

	arg.fFindInfo.fFrom = in_from;
	arg.fFindInfo.fKeyType = SLIM_CERT_KEYTYPE_ENUM;

	arg.fProc = (TCertStoreProc)TCertStore_MakeCertList;

	arg.fProcArg.uMakeCertList.fCertList = in_list;
	arg.fProcArg.uMakeCertList.fRef = in_ref;
	arg.fProcArg.uMakeCertList.fResult = SLIM_E_OK;

	result = TCertDB_Foreach(self->fDB, &self->fDesc, &arg);

	switch (result) {
	case SLIM_E_OK:
		result = arg.fProcArg.uMakeCertList.fResult;
		break;
	case SLIM_E_NOTFOUND:
		result = SLIM_E_OK;
		break;
	default:
		break;
	}

	return result;
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_GENERIC
*/
slim_int
TCertDBManager_MakeCertList(TCertDBManager *self, slim_int in_from, slim_bool in_ref, TCertList *out_list)
{
	slim_int result;
	TCertList list;
	iTCertList *ilist;

	SLIM_ENTER(TCertDBManager_MakeCertList);

	SLIM_ASSERT(out_list != slim_nil);

	*out_list = slim_nil;

	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return SLIM_E_GENERIC;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
	list = CertList_New(SLIM_CERTLIST_TYPE_BROWSER);
	SLIM_FROM_POP();
	if (list == slim_nil)
		return SLIM_E_NOMEM;

	result = TCertDBManager_MakeCertListX(self, list, in_from, in_ref);
	if (result != SLIM_E_OK) {
		TCertList_Delete(list);
		return result;
	}

	if (in_ref) {
		ilist = TCertList_Locate(list);
		ilist->fManager = self;
		TCertList_Unlocate(list);
	}

	*out_list = list;

	return SLIM_E_OK;
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_GENERIC
*/
static slim_int
TCertDBManager_MakeCertPath(TCertDBManager *self, slim_int in_list_type, slim_int in_rec_flag, 
							slim_int in_store_type, slim_opaque in_id, slim_bool in_ref, TCertList *out_list)
{
	slim_int result;
	slim_int store_type, tmp_store_type;
	slim_opaque id, tmp_id;
	TCertList list;
	iTCertList *ilist;
	TCertListItem item;
	TCertFindInfo info;
	TCertStoreItem store_item;
	TCertDN dn;

	SLIM_ASSERT(in_store_type >= SLIM_CERT_STORE_TYPE_ROM);
	SLIM_ASSERT(in_store_type <= SLIM_CERT_STORE_TYPE_EXT);
	SLIM_ASSERT(out_list != slim_nil);

	*out_list = slim_nil;

	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return SLIM_E_GENERIC;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
	list = CertList_New(in_list_type);
	SLIM_FROM_POP();
	if (list == slim_nil)
		return SLIM_E_NOMEM;

	store_type = in_store_type;
	id = in_id;

	for (;;) {
		result = TCertDBManager_OpenItem(self, store_type, id, &store_item);
		if (result == SLIM_E_NOTFOUND)
			break;
		if (result != SLIM_E_OK)
			goto err;
		item.fFlag = (SLIM_CERTLIST_FLAG_BROWSER | store_item.fCertType);
		if (in_rec_flag == SLIM_FLAG_NONE || (store_item.fFlag & in_rec_flag) != 0)
			item.fVerificationResults = SLIM_CERT_E_OK;
		else
			item.fVerificationResults = SLIM_CERT_E_TRUST;
		if (in_ref) {
			item.u.Rec.fStoreType = store_type;
			item.u.Rec.fID = id;
		} else {
			item.fFlag |= SLIM_CERTLIST_FLAG_HANDLE;
			SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
			item.u.Hdl.fHdl = slim_handle_alloc(store_item.fDataLen);
			SLIM_FROM_POP();
			if (item.u.Hdl.fHdl == slim_nil) {
				TCertDBManager_CloseItem(self, store_type, id, &store_item);
				result = SLIM_E_NOMEM;
				goto err;
			}
			slim_memcpy(slim_handle_locate(item.u.Hdl.fHdl), store_item.fData, store_item.fDataLen);
			slim_handle_unlocate(item.u.Hdl.fHdl);
			item.u.Hdl.fLen = store_item.fDataLen;
		}
		if (TCertList_Append(list, &item) < 0) {
			if (!in_ref)
				slim_handle_free(item.u.Hdl.fHdl);
			TCertDBManager_CloseItem(self, store_type, id, &store_item);
			result = SLIM_E_NOMEM;
			goto err;
		}
		if (store_item.fCertType == SLIM_CERT_TYPE_ROOT) {
			TCertDBManager_CloseItem(self, store_type, id, &store_item);
			break;
		}
		dn.fData = store_item.fData + store_item.fIssuerOfs;
		dn.fLen = store_item.fIssuerLen;
		info.fFrom = SLIM_CERT_TYPEFLAG_SIGNER;
		info.fKeyType = SLIM_CERT_KEYTYPE_SUBJECT;
		info.fKey.uDN = &dn;
		result = TCertDBManager_Find(self, &info, &tmp_store_type, &tmp_id);
		TCertDBManager_CloseItem(self, store_type, id, &store_item);
		if (result != SLIM_E_OK) {
			if (result != SLIM_E_NOTFOUND)
				goto err;
			break;
		}
		store_type = tmp_store_type;
		id = tmp_id;
	}

	if (in_ref) {
		ilist = TCertList_Locate(list);
		ilist->fManager = self;
		TCertList_Unlocate(list);
	}

	*out_list = list;

	return SLIM_E_OK;

err:
	if (list != slim_nil)
		TCertList_Delete(list);

	return result;
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_GENERIC
*/
slim_int
TCertDBManager_MakeClientCertList(TCertDBManager *self, TClientCertList *out_list)
{
	slim_int i, result;
	TClientCertList list;
	TClientCertListItem item;
	TCertList client_list;
	TCertListItem client_item;

	SLIM_ASSERT(out_list != slim_nil);

	*out_list = slim_nil;

	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return SLIM_E_GENERIC;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
	list = ClientCertList_New();
	SLIM_FROM_POP();
	if (list == slim_nil)
		return SLIM_E_NOMEM;

	result = TCertDBManager_MakeCertList(self, SLIM_CERT_TYPEFLAG_CLIENT, slim_true, &client_list);
	if (result != SLIM_E_OK) {
		TClientCertList_Delete(list);
		return result;
	}

	for (i = 0; i < TCertList_Length(client_list); ++i) {
		TCertList_GetItem(client_list, i, &client_item);
		result = TCertDBManager_MakeCertPath(
					self, SLIM_CERTLIST_TYPE_CLIENT, SLIM_CDBREC_FLAG_TRUST_FOR_CLIENT, 
					client_item.u.Rec.fStoreType, client_item.u.Rec.fID, slim_true, &item.fCertPath);
		if (result != SLIM_E_OK) {
			TCertList_Delete(client_list);
			TClientCertList_Delete(list);
			return result;
		}
		if (TCertList_Length(item.fCertPath) <= 0) {
			/* no certificates */
			TCertList_Delete(item.fCertPath);
			continue;
		}
		item.fVerificationResults = SLIM_CERT_E_OK;
		if (TClientCertList_Append(list, &item) < 0) {
			TCertList_Delete(item.fCertPath);
			TCertList_Delete(client_list);
			TClientCertList_Delete(list);
			return SLIM_E_NOMEM;
		}
	}

	TCertList_Delete(client_list);

	*out_list = list;

	return SLIM_E_OK;
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_NOTFOUND
		SLIM_E_GENERIC

	Delete name if in_name == slim_nil or in_name_len <= 0
*/
slim_int
TCertDBManager_Rename(TCertDBManager *self, slim_int in_store_type, slim_opaque in_id, 
					  slim_byte *in_name, slim_int in_name_len)
{
	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return SLIM_E_GENERIC;

	return TCertDB_Rename(self->fDB, &self->fDesc, in_store_type, in_id, in_name, in_name_len);
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_NOTFOUND
		SLIM_E_GENERIC
*/
slim_int
TCertDBManager_SetRecFlag(TCertDBManager *self, slim_int in_store_type, slim_opaque in_id, 
						  slim_int in_flag, slim_bool in_set)
{
	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return SLIM_E_GENERIC;

	return TCertDB_UpdateFlag(self->fDB, &self->fDesc, in_store_type, in_id, in_flag, in_set);
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_CERTSTORE_E_DECODE
		SLIM_E_GENERIC
*/
static slim_int
TCertDBManager_PrepareImportCert(TCertDBManager *self, TCertListImportInfo *in_info, 
								 slim_bool in_ow, TCertStoreItem *out_item, 
								 slim_int *out_store_type, slim_opaque *out_id)
{
	slim_bool ok = slim_false;
	slim_int result;
	TCert *cert;
	TRSAPrivateKey key;
	TCertFindInfo info;

	SLIM_ASSERT(in_info->fDERCert != slim_nil);
	SLIM_ASSERT(in_info->fDERCertLen > 0);
	SLIM_ASSERT(out_store_type != slim_nil);
	SLIM_ASSERT(out_id != slim_nil);
	SLIM_ASSERT(*out_store_type == SLIM_CERT_STORE_TYPE_NONE);

	slim_memset(&key, 0, sizeof(TRSAPrivateKey));

	cert = Cert_New();
	if (cert == slim_nil)
		return SLIM_E_NOMEM;

	result = TCert_Decode(cert, in_info->fDERCert, in_info->fDERCertLen);
	if (result != SLIM_CERT_E_OK) {
		result = SLIM_CERTSTORE_E_DECODE;
		goto end;
	}

	out_item->fSerialNumberOfs = cert->fSerNo.fData - cert->fPtr;
	out_item->fSerialNumberLen = cert->fSerNo.fLen;
	out_item->fIssuerOfs = cert->fIssuer.fData - cert->fPtr;
	out_item->fIssuerLen = cert->fIssuer.fLen;
	out_item->fSubjectOfs = cert->fSubject.fData - cert->fPtr;
	out_item->fSubjectLen = cert->fSubject.fLen;

	if (in_info->fDERPrKey != slim_nil && in_info->fDERPrKeyLen > 0) {
		/* private key or identifier of private key */
#ifdef SLIM_CONFIG_CRYPT_USE_RSA
		if ((in_info->fRecFlag & SLIM_CDBREC_FLAG_EXTRACTABLE_PRKEY) != 0) {
			TRSAPrivateKey_Initialize(&key);
			ok = TRSAPrivateKey_Decode(&key, in_info->fDERPrKey, in_info->fDERPrKeyLen);
			TRSAPrivateKey_Finalize(&key);
			if (!ok) {
				result = SLIM_E_GENERIC;
				goto end;
			}
		}
#endif
		out_item->fPrKey = in_info->fDERPrKey;
		out_item->fPrKeyLen = in_info->fDERPrKeyLen;
	} else {
		out_item->fPrKey = slim_nil;
		out_item->fPrKeyLen = 0;
	}

	info.fFrom = SLIM_CERT_TYPEFLAG_CERT;
	info.fKeyType = SLIM_CERT_KEYTYPE_CERT;
	info.fKey.uCert = cert;

	result = TCertDB_Find(self->fDB, &self->fDesc, &info, out_store_type, out_id);
	if (result == SLIM_E_NOTFOUND)
		result = SLIM_E_OK;

end:
	TCert_Delete(cert);

	return result;
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_CERTSTORE_E_DECODE
		SLIM_E_GENERIC

	there exists same item if *out_store_type != SLIM_CERT_STORE_TYPE_NONE.
*/
static slim_int
TCertDBManager_PrepareImportCRL(TCertDBManager *self, TCertListImportInfo *in_info, 
								slim_bool in_ow, TCertStoreItem *out_item, 
								slim_int *out_store_type, slim_opaque *out_id)
{
	slim_int result;
	TCRL *crl;
	TCertFindInfo info;

	SLIM_ASSERT(in_info->fDERCert != slim_nil);
	SLIM_ASSERT(in_info->fDERCertLen > 0);
	SLIM_ASSERT(out_store_type != slim_nil);
	SLIM_ASSERT(out_id != slim_nil);
	SLIM_ASSERT(*out_store_type == SLIM_CERT_STORE_TYPE_NONE);

	crl = CRL_New();
	if (crl == slim_nil)
		return SLIM_E_NOMEM;

	result = TCRL_Decode(crl, in_info->fDERCert, in_info->fDERCertLen);
	if (result != SLIM_CRL_E_OK) {
		result = SLIM_CERTSTORE_E_DECODE;
		goto end;
	}

	out_item->fSerialNumberOfs = -1;
	out_item->fSerialNumberLen = 0;
	out_item->fIssuerOfs = crl->fIssuer.fData - crl->fPtr;
	out_item->fIssuerLen = crl->fIssuer.fLen;
	out_item->fSubjectOfs = -1;
	out_item->fSubjectLen = 0;
	out_item->fPrKey = slim_nil;
	out_item->fPrKeyLen = 0;

	info.fFrom = SLIM_CERT_TYPEFLAG_CRL;
	info.fKeyType = SLIM_CERT_KEYTYPE_CRL;
	info.fKey.uCRL = crl;

	result = TCertDB_Find(self->fDB, &self->fDesc, &info, out_store_type, out_id);
	if (result == SLIM_E_NOTFOUND)
		result = SLIM_E_OK;

end:
	TCRL_Delete(crl);

	return result;
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_CERTSTORE_E_DECODE
		SLIM_CERTSTORE_E_SAME
		SLIM_E_GENERIC

	there exists same item if *out_store_type != SLIM_CERT_STORE_TYPE_NONE.
*/
static slim_int
TCertDBManager_PrepareImport(TCertDBManager *self, TCertListImportInfo *in_info, 
							 slim_bool in_ow, TCertStoreItem *out_item, 
							 slim_int *out_store_type, slim_opaque *out_id)
{
	slim_int result;

	SLIM_ASSERT(in_info->fDERCert != slim_nil);
	SLIM_ASSERT(in_info->fDERCertLen > 0);
	SLIM_ASSERT(out_store_type != slim_nil);
	SLIM_ASSERT(out_id != slim_nil);
	SLIM_ASSERT(*out_store_type == SLIM_CERT_STORE_TYPE_NONE);

	out_item->fFlag = in_info->fRecFlag;
	out_item->fCertType = in_info->fCertType;
	out_item->fStoreType = in_info->fStoreType;

	if (in_info->fName != slim_nil) {
		out_item->fName = (slim_byte *)in_info->fName;
		out_item->fNameLen = slim_strlen(in_info->fName);
	} else {
		out_item->fName = slim_nil;
		out_item->fNameLen = 0;
	}

	out_item->fData = in_info->fDERCert;
	out_item->fDataLen = in_info->fDERCertLen;

	switch (in_info->fCertType) {
	case SLIM_CERT_TYPE_ROOT:
	case SLIM_CERT_TYPE_CA:
	case SLIM_CERT_TYPE_SERVER:
	case SLIM_CERT_TYPE_CLIENT:
		result = TCertDBManager_PrepareImportCert(self, in_info, in_ow, out_item, out_store_type, out_id);
		break;
	case SLIM_CERT_TYPE_CRL:
		result = TCertDBManager_PrepareImportCRL(self, in_info, in_ow, out_item, out_store_type, out_id);
		break;
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_GENERIC;
		break;
	}

	return result;
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_CERTSTORE_E_FULL
		SLIM_CERTSTORE_E_DECODE
		SLIM_CERTSTORE_E_SAME
		SLIM_E_GENERIC
*/
slim_int
TCertDBManager_Import(TCertDBManager *self, TCertListImportInfo *in_info, slim_bool in_ow, slim_opaque *out_id, 
					  slim_int *out_old_store_type, slim_opaque *out_old_id)
{
	slim_bool need_remove;
	slim_int result;
	slim_int store_type;
	slim_opaque id;
	TCertStoreItem item;

	SLIM_ASSERT(in_info->fDERCert != slim_nil);
	SLIM_ASSERT(in_info->fDERCertLen > 0);

	if (out_old_store_type != slim_nil)
		*out_old_store_type = SLIM_CERT_STORE_TYPE_NONE;

	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return SLIM_E_GENERIC;

	store_type = SLIM_CERT_STORE_TYPE_NONE;

	result = TCertDBManager_PrepareImport(self, in_info, in_ow, &item, &store_type, &id);

	if (out_old_store_type != slim_nil)
		*out_old_store_type = store_type;
	if (out_old_id != slim_nil)
		*out_old_id = id;

	if (result != SLIM_E_OK)
		return result;

	if (store_type != SLIM_CERT_STORE_TYPE_NONE) {
		/* there exists same item */
		if (!in_ow)
			return SLIM_CERTSTORE_E_SAME;
		if (item.fStoreType == store_type) {
			/*
			 * update old item. so, in this case, 
			 * the function returns the same id as old one's.
			 */
			*out_id = id;
			return TCertDB_Update(self->fDB, &self->fDesc, store_type, id, &item);
		}
		need_remove = slim_true;
	} else {
		need_remove = slim_false;
	}

	result = TCertDB_Import(self->fDB, &self->fDesc, &item, out_id);
	if (need_remove && result == SLIM_E_OK)
		TCertDB_Remove(self->fDB, &self->fDesc, store_type, id);

	return result;
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_NOTFOUND
		SLIM_E_GENERIC
*/
slim_int
TCertDBManager_Remove(TCertDBManager *self, slim_int in_store_type, slim_opaque in_id)
{
	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return SLIM_E_GENERIC;

	return TCertDB_Remove(self->fDB, &self->fDesc, in_store_type, in_id);
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_NOTFOUND
		SLIM_E_GENERIC
*/
slim_int
TCertDBManager_Find(TCertDBManager *self, TCertFindInfo *in_info, 
					slim_int *out_store_type, slim_opaque *out_id)
{
	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return SLIM_E_GENERIC;

	return TCertDB_Find(self->fDB, &self->fDesc, in_info, out_store_type, out_id);
}

/*
	Return Value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_NOTFOUND
		SLIM_E_GENERIC
*/
slim_int
TCertDBManager_OpenItem(TCertDBManager *self, slim_int in_store_type, slim_opaque in_id, TCertStoreItem *out_item)
{
	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return SLIM_E_GENERIC;

	return TCertDB_OpenItem(self->fDB, &self->fDesc, in_store_type, in_id, out_item);
}

/*
	Return Value:
		None
*/
void
TCertDBManager_CloseItem(TCertDBManager *self, slim_int in_store_type, slim_opaque in_id, TCertStoreItem *in_item)
{
	if ((self->fFlag & SLIM_CERTDBM_FLAG_OPENED) == 0)
		return;

	TCertDB_CloseItem(self->fDB, &self->fDesc, in_store_type, in_id, in_item);
}

#endif /* SLIM_CONFIG_USE_SSL */
