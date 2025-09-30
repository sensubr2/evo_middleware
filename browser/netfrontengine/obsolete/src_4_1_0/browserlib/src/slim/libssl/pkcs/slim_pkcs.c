/*
	slim_pkcs.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#if (defined(SLIM_CONFIG_USE_PKCS7) || defined(SLIM_CONFIG_USE_PKCS12))

/*-----------
	Common
 -----------*/

#define TPxImportMgr_IsWaitPassword(self)			SLIM_ASN1_BF_CHECK((self)->fFlag, SLIM_PX_IMPORTMGR_FLAG_WAIT_PASSWORD)
#define TPxImportMgr_IsWaitPrKey(self)				SLIM_ASN1_BF_CHECK((self)->fFlag, SLIM_PX_IMPORTMGR_FLAG_WAIT_PRKEY)
#define TPxImportMgr_IsWaitConfirm(self)			SLIM_ASN1_BF_CHECK((self)->fFlag, SLIM_PX_IMPORTMGR_FLAG_WAIT_CONFIRM)
#define TPxImportMgr_IsAllocPrKey(self)				SLIM_ASN1_BF_CHECK((self)->fFlag, SLIM_PX_IMPORTMGR_FLAG_ALLOC_PRKEY)

#define TPxImportMgr_SetWaitPassword(self, set)		SLIM_ASN1_BF_SET((self)->fFlag, SLIM_PX_IMPORTMGR_FLAG_WAIT_PASSWORD, set)
#define TPxImportMgr_SetWaitPrKey(self, set)		SLIM_ASN1_BF_SET((self)->fFlag, SLIM_PX_IMPORTMGR_FLAG_WAIT_PRKEY, set)
#define TPxImportMgr_SetWaitConfirm(self, set)		SLIM_ASN1_BF_SET((self)->fFlag, SLIM_PX_IMPORTMGR_FLAG_WAIT_CONFIRM, set)
#define TPxImportMgr_SetAllocPrKey(self, set)		SLIM_ASN1_BF_SET((self)->fFlag, SLIM_PX_IMPORTMGR_FLAG_ALLOC_PRKEY, set)

#define TPxImportMgr_ChangeState(self, st)			{ (self)->fState = (st); }

static slim_int
TPxImportMgr_OnSort(TPxImportMgr *self)
{
	slim_int err;
	TRSAPrivateKey prkey;
	slim_bool sorted = slim_false;

	SLIM_ENTER(TPxImportMgr_OnSort);

	slim_memset(&prkey, 0, sizeof(TRSAPrivateKey));		

	if (TCertList_Length(self->fClientCertList) <= 0) {
		/* no certificates */
		err = SLIM_PX_E_NO_CERTS;
		TPxImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_PANIC);
	} else if (self->fClientPrKey == slim_nil) {
		/* Ugh!: currently, importing client cert chain is only supported */
		err = SLIM_PX_E_NO_PRKEYS;
	} 
#ifdef SLIM_CONFIG_CRYPT_USE_RSA
	else {
		TRSAPrivateKey_Initialize(&prkey);
		if (TRSAPrivateKey_Decode(&prkey, self->fClientPrKey, self->fClientPrKeyLen)) {
			sorted = TCertList_ConstructChain(self->fClientCertList, &prkey);	/* is not locate-safe */
		} else {
			sorted = slim_false;
		}
		TRSAPrivateKey_Finalize(&prkey);

		if (sorted) {
			err = SLIM_E_WOULDBLOCK;
			TPxImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_VERIFY);
		} else {
			err = SLIM_PX_E_BAD_CHAIN;
			TPxImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_PANIC);
		}
	}
#endif

	return err;
}

static slim_int
TPxImportMgr_OnVerify(TPxImportMgr *self)
{
	slim_time time;
	slim_bool time_avail;

	SLIM_ENTER(TPxImportMgr_OnVerify);

	time_avail = slim_time_currenttime(&time);
#ifdef SLIM_CONFIG_USE_SSL
	self->fVerificationResults = 
		TCertList_Verify(self->fClientCertList, 0, slim_nil, time_avail ? &time : slim_nil, slim_nil);
#else
	self->fVerificationResults = 0;
#endif

	TPxImportMgr_SetWaitConfirm(self, slim_true);
	TPxImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_IMPORT);

	return SLIM_PX_E_NEED_CONFIRM;
}

static slim_int
TPxImportMgr_OnImport(TPxImportMgr *self)
{
	slim_int i;
	slim_int index;
#ifdef SLIM_CONFIG_USE_SSL
	TCertListItem item;
#endif
	TCertListImportInfo info;
	slim_memset(&info, 0, sizeof(TCertListImportInfo));

	SLIM_ENTER(TPxImportMgr_OnImport);

	for (i = 0; i < TCertList_Length(self->fClientCertList); ++i) {
#ifdef SLIM_CONFIG_USE_SSL
		TCertList_GetItem(self->fClientCertList, i, &item);
#endif

		/* import into MEM store */
		info.fStoreType = SLIM_CERT_STORE_TYPE_MEM;
#ifdef SLIM_CONFIG_USE_SSL
		info.fCertType = (item.fFlag & SLIM_CERTLIST_CERTTYPE_MASK);
#endif
		info.fRecFlag = SLIM_CDBREC_FLAG_TRUST_FOR_CLIENT;
		info.fName = slim_nil;
#ifdef SLIM_CONFIG_USE_SSL
		info.fDERCert = slim_handle_lock(item.u.Hdl.fHdl);
		info.fDERCertLen = item.u.Hdl.fLen;
#endif

		if (info.fCertType == SLIM_CERT_TYPE_CLIENT) {
			info.fRecFlag |= SLIM_CDBREC_FLAG_EXTRACTABLE_PRKEY;
			info.fDERPrKey = self->fClientPrKey;
			info.fDERPrKeyLen = self->fClientPrKeyLen;
		} else {
			info.fDERPrKey = slim_nil;
			info.fDERPrKeyLen = 0;
		}

		index = TCertList_ImportCert(self->fBrowserCertList, &info, slim_true /* over-write */);

#ifdef SLIM_CONFIG_USE_SSL
		slim_handle_unlock(item.u.Hdl.fHdl);
#endif
	}

	TPxImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_PANIC);	/* for safety */

	return SLIM_E_OK;
}

static slim_int
TPxImportMgr_OnPanic(TPxImportMgr *self)
{
	SLIM_ENTER(TPxImportMgr_OnPanic);

	SLIM_ASSERT(slim_false);

	return SLIM_E_GENERIC;
}


/*-----------
	PKCS#7
 -----------*/
#ifdef SLIM_CONFIG_USE_PKCS7

struct TP7ImportMgr_ {
	TPxImportMgr fBase;
	TP7ContentInfo fContentInfo;
	TP7SignedData fSignedData;
	TP7ExtCertOrCert fCert;
	TASN1Iterator fIterator;
};
typedef struct TP7ImportMgr_ TP7ImportMgr;

static slim_bool
TP7ImportMgr_Start(TP7ImportMgr *self, slim_byte *in_content, slim_int in_content_len)
{
	SLIM_ENTER(TP7ImportMgr_Initialize);

	TP7ContentInfo_Initialize(&self->fContentInfo);

	return slim_true;
}

static void
TP7ImportMgr_End(TP7ImportMgr *self)
{
	SLIM_ENTER(TP7ImportMgr_End);

	TP7ContentInfo_Finalize(&self->fContentInfo);
}

#define TP7ImportMgr_ChangeState(self, st)		TPxImportMgr_ChangeState(&(self)->fBase, st)

static slim_int
TP7ImportMgr_OnDecode(TP7ImportMgr *self)
{
	slim_int err;

	SLIM_ENTER(TP7ImportMgr_OnDecode);

	err = TP7ContentInfo_Decode(&self->fContentInfo, self->fBase.fContent, self->fBase.fContentLen);
	if (err != SLIM_E_OK) {
		TP7ImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_PANIC);
		return SLIM_PX_E_DECODE;
	}

	if (!TP7ContentInfo_IsSignedData(&self->fContentInfo)) {
		TP7ImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_PANIC);
		return SLIM_E_GENERIC;
	}

	return TP7ContentInfo_DecodeContent(&self->fContentInfo, &self->fSignedData);
}

static slim_int
TP7ImportMgr_OnExtract(TP7ImportMgr *self)
{
	slim_int err, index;
	TP7ExtCertsOrCerts *certs;
	TP7ExtCertOrCert *cert;
	TASN1Iterator *iterator;

	SLIM_ENTER(TP7ImportMgr_OnExtract);

	certs = &self->fSignedData.fCertificates;
	cert = &self->fCert;
	iterator = &self->fIterator;

	TASN1Iterator_Initialize(iterator, certs);
	for (;;) {
		err = TASN1Iterator_Next(iterator, cert);
		if (err != SLIM_E_OK)
			break;

#ifdef SLIM_CONFIG_USE_SSL
		index = TCertList_AppendSS(
			self->fBase.fClientCertList, TASN1Object_Entity(cert), 
			TASN1Object_EntityLen(cert), SLIM_CERT_TYPE_CA);
#else
		index = 0;
#endif
		if (index < 0) {
			err = SLIM_E_NOMEM;
			break;
		}
	}
	TASN1Iterator_Finalize(iterator);

	if (err != SLIM_E_NOTFOUND) {
		TP7ImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_PANIC);
		return err;
	}

	TP7ImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_SORT);

	return SLIM_E_WOULDBLOCK;
}

static TPxImportMgr *
PxImportMgr_NewP7(void)
{
	TPxImportMgr *mgr;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_PKCS);
	mgr = slim_memory_zeroalloc(sizeof(TP7ImportMgr));
	SLIM_FROM_POP();
	if (mgr != slim_nil) {
		mgr->fStartProc = (TPxImportMgrStartProc)TP7ImportMgr_Start;
		mgr->fEndProc = (TPxImportMgrEndProc)TP7ImportMgr_End;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_DECODE] = (TPxImportMgrStateProc)TP7ImportMgr_OnDecode;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_AUTH] = (TPxImportMgrStateProc)TPxImportMgr_OnPanic;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_OPEN] = (TPxImportMgrStateProc)TPxImportMgr_OnPanic;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_EXTRACT] = (TPxImportMgrStateProc)TP7ImportMgr_OnExtract;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_CLOSE] = (TPxImportMgrStateProc)TPxImportMgr_OnPanic;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_SORT] = (TPxImportMgrStateProc)TPxImportMgr_OnSort;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_VERIFY] = (TPxImportMgrStateProc)TPxImportMgr_OnVerify;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_IMPORT] = (TPxImportMgrStateProc)TPxImportMgr_OnImport;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_PANIC] = (TPxImportMgrStateProc)TPxImportMgr_OnPanic;
	}

	return mgr;
}

#endif /* SLIM_CONFIG_USE_PKCS7 */


/*------------
	PKCS#12
 ------------*/
#ifdef SLIM_CONFIG_USE_PKCS12

struct TP12PFXImportMgr_ {
	TPxImportMgr fBase;
	slim_int fIntegrityMode;
	TP12PFX fPFX;
	TP12AuthSafe fAuthSafe;
	TP12AuthSafeIterator fAuthSafeIterator;
	TP12SafeContents fSafeContents;
	TASN1Iterator fSafeContentsIterator;
};
typedef struct TP12PFXImportMgr_ TP12PFXImportMgr;

#define TP12PFXImportMgr_IsWaitPassword(self)				TPxImportMgr_IsWaitPassword(&(self)->fBase)
#define TP12PFXImportMgr_IsWaitPrKey(self)					TPxImportMgr_IsWaitPrKey(&(self)->fBase)
#define TP12PFXImportMgr_IsWaitConfirm(self)				TPxImportMgr_IsWaitConfirm(&(self)->fBase)
#define TP12PFXImportMgr_IsAllocPrKey(self)					TPxImportMgr_IsAllocPrKey(&(self)->fBase)
#define TP12PFXImportMgr_IsBeginAuthSafeSeq(self)			SLIM_ASN1_BF_CHECK((self)->fBase.fFlag, SLIM_P12_IMPORTMGR_FLAG_BEGIN_AUTH_SAFE_SEQ)
#define TP12PFXImportMgr_IsAuthSafeAvail(self)				SLIM_ASN1_BF_CHECK((self)->fBase.fFlag, SLIM_P12_IMPORTMGR_FLAG_AUTHSAFE_AVAIL)
#define TP12PFXImportMgr_IsSafeContentsAvail(self)			SLIM_ASN1_BF_CHECK((self)->fBase.fFlag, SLIM_P12_IMPORTMGR_FLAG_SAFECONTENTS_AVAIL)

#define TP12PFXImportMgr_SetWaitPassword(self, set)			TPxImportMgr_SetWaitPassword(&(self)->fBase, set)
#define TP12PFXImportMgr_SetWaitPrKey(self, set)			TPxImportMgr_SetWaitPrKey(&(self)->fBase, set)
#define TP12PFXImportMgr_SetWaitConfirm(self, set)			TPxImportMgr_SetWaitConfirm(&(self)->fBase, set)
#define TP12PFXImportMgr_SetAllocPrKey(self, set)			TPxImportMgr_SetAllocPrKey(&(self)->fBase, set)
#define TP12PFXImportMgr_SetBeginAuthSafeSeq(self, set)		SLIM_ASN1_BF_SET((self)->fBase.fFlag, SLIM_P12_IMPORTMGR_FLAG_BEGIN_AUTH_SAFE_SEQ, set)
#define TP12PFXImportMgr_SetAuthSafeAvail(self, set)		SLIM_ASN1_BF_SET((self)->fBase.fFlag, SLIM_P12_IMPORTMGR_FLAG_AUTHSAFE_AVAIL, set)
#define TP12PFXImportMgr_SetSafeContentsAvail(self, set)	SLIM_ASN1_BF_SET((self)->fBase.fFlag, SLIM_P12_IMPORTMGR_FLAG_SAFECONTENTS_AVAIL, set)

#define TP12PFXImportMgr_ChangeState(self, st)				TPxImportMgr_ChangeState(&(self)->fBase, st)

static slim_int
TP12PFXImportMgr_ExtractKey(TP12PFXImportMgr *self, TP12SafeBag *in_safe_bag)
{
	slim_byte *key, *buf;
	slim_int key_len, key_type;
	slim_int err;

	SLIM_ENTER(TP12PFXImportMgr_ExtractKey);

	if (self->fBase.fClientPrKey != slim_nil)
		return SLIM_E_OK;

	err = TP12SafeBag_OpenBagValue(in_safe_bag, slim_nil, &key, &key_len, &key_type);
	if (err != SLIM_E_OK)
		return err;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_PKCS);
	buf = slim_memory_alloc(key_len);
	SLIM_FROM_POP();
	if (buf == slim_nil) {
		err = SLIM_E_NOMEM;
	} else {
		slim_memcpy(buf, key, key_len);
		self->fBase.fClientPrKey = buf;
		self->fBase.fClientPrKeyLen = key_len;
		TP12PFXImportMgr_SetAllocPrKey(self, slim_true);
	}

	TP12SafeBag_CloseBagValue(in_safe_bag, key, key_len);

	return err;
}

static slim_int
TP12PFXImportMgr_ExtractShroudedKey(TP12PFXImportMgr *self, TP12SafeBag *in_safe_bag)
{
	slim_byte *buf, *key;
	slim_int err, key_len, key_type;
	TPKCSKeyInfo key_info;

	SLIM_ENTER(TP12PFXImportMgr_ExtractShroudedKey);

	if (self->fBase.fClientPrKey != slim_nil)
		return SLIM_E_OK;

	if (self->fBase.fPassword == slim_nil)
		return SLIM_PX_E_NEED_PASSWORD;

	key_info.fData = self->fBase.fPassword;
	key_info.fSize = self->fBase.fPasswordLen;

	err = TP12SafeBag_OpenBagValue(in_safe_bag, &key_info, &key, &key_len, &key_type);
	if (err != SLIM_E_OK)
		return err;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_PKCS);
	buf = slim_memory_alloc(key_len);
	SLIM_FROM_POP();
	if (buf == slim_nil) {
		err = SLIM_E_NOMEM;
	} else {
		slim_memcpy(buf, key, key_len);
		self->fBase.fClientPrKey = buf;
		self->fBase.fClientPrKeyLen = key_len;
		TP12PFXImportMgr_SetAllocPrKey(self, slim_true);
	}

	TP12SafeBag_CloseBagValue(in_safe_bag, key, key_len);

	return err;
}

static slim_int
TP12PFXImportMgr_ExtractCert(TP12PFXImportMgr *self, TP12SafeBag *in_safe_bag)
{
	slim_byte *buf;
	slim_int err, len, type, flag;
	TCert *cert;

	SLIM_ENTER(TP12PFXImportMgr_ExtractCert);

	err = TP12SafeBag_OpenBagValue(in_safe_bag, slim_nil, &buf, &len, &type);
	if (err != SLIM_E_OK)
		return err;

	if (type != SLIM_A1OID_x509Certificate)
		return SLIM_PX_E_NOT_IMPLEMENTED;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_PKCS);
	cert = Cert_New();
	SLIM_FROM_POP();
	if (cert == slim_nil)
		return SLIM_E_NOMEM;

	err = TCert_Decode(cert, buf, len);
	if (err != SLIM_CERT_E_OK) {
		TCert_Delete(cert);
		return SLIM_PX_E_DECODE;
	}

	if (TCert_IsRoot(cert)) {
		flag = SLIM_CERT_TYPE_ROOT;
	} else {
		/* CA or Client.
			determine at ST_SORT by using a private key */
		flag = SLIM_CERT_TYPE_CA;
	}

	TCert_Delete(cert);

#ifdef SLIM_CONFIG_USE_SSL
	return (TCertList_AppendSS(self->fBase.fClientCertList, buf, len, flag)  >= 0 ? SLIM_E_OK : SLIM_E_NOMEM);
#else
	return SLIM_E_NOMEM;
#endif
}

static slim_int
TP12PFXImportMgr_ExtractCRL(TP12PFXImportMgr *self, TP12SafeBag *in_safe_bag)
{
	SLIM_ENTER(TP12PFXImportMgr_ExtractCRL);

	/* Ugh!: not implemented, yet... */
	return SLIM_E_OK;
}

static slim_int
TP12PFXImportMgr_ExtractSecret(TP12PFXImportMgr *self, TP12SafeBag *in_safe_bag)
{
	/* not supported in PKCS#12 v1.0 */
	SLIM_ENTER(TP12PFXImportMgr_ExtractSecret);

	return SLIM_E_OK;
}

static slim_int
TP12PFXImportMgr_ExtractSafeContents(TP12PFXImportMgr *self, TP12SafeBag *in_safe_bag)
{
	/* Ugh!: not supported */
	SLIM_ENTER(TP12PFXImportMgr_ExtractSafeContets);

	return SLIM_E_OK;
}

static slim_int
TP12PFXImportMgr_ExtractItem(TP12PFXImportMgr *self)
{
	slim_int err;
	TP12SafeBag safe_bag;

	SLIM_ENTER(TP12PFXImportMgr_ExtractItem);

	err = TASN1Iterator_Next(&self->fSafeContentsIterator, &safe_bag);
	if (err != SLIM_E_OK) {
		return err;
	}

	switch (TP12SafeBag_BagId(&safe_bag)) {
	case SLIM_A1OID_keyBag:
		/* Ugh!: a multiple private key is not supported */
		/* Ugh!: only first private key is imported */
		err = TP12PFXImportMgr_ExtractKey(self, &safe_bag);
		break;
	case SLIM_A1OID_pkcs8ShroudedKeyBag:
		/* Ugh! a multiple private key is not supported */
		/* Ugh!: only first private key is imported */
		err = TP12PFXImportMgr_ExtractShroudedKey(self, &safe_bag);
		break;
	case SLIM_A1OID_certBag:
		err = TP12PFXImportMgr_ExtractCert(self, &safe_bag);
		break;
	case SLIM_A1OID_crlBag:
		err = TP12PFXImportMgr_ExtractCRL(self, &safe_bag);
		break;
	case SLIM_A1OID_secretBag:
		err = TP12PFXImportMgr_ExtractSecret(self, &safe_bag);
		break;
	case SLIM_A1OID_safeContentsBag:
		err = TP12PFXImportMgr_ExtractSafeContents(self, &safe_bag);
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC;
		break;
	}

	return err;
}

static slim_int
TP12PFXImportMgr_Start(TP12PFXImportMgr *self, slim_byte *in_content, slim_int in_content_len)
{
	SLIM_ENTER(TP12PFXImportMgr_Start);

	TP12PFX_Initialize(&self->fPFX);
	TP12AuthSafe_Initialize(&self->fAuthSafe);

	return slim_true;
}

static void
TP12PFXImportMgr_End(TP12PFXImportMgr *self)
{
	SLIM_ENTER(TP12PFXImportMgr_End);

	if (TP12PFXImportMgr_IsSafeContentsAvail(self)) {
		TP12AuthSafeIterator_CloseSafeContents(&self->fAuthSafeIterator);
		TP12PFXImportMgr_SetSafeContentsAvail(self, slim_false);
	}

	if (TP12PFXImportMgr_IsBeginAuthSafeSeq(self)) {
		TP12AuthSafeIterator_Finalize(&self->fAuthSafeIterator);
		TP12PFXImportMgr_SetBeginAuthSafeSeq(self, slim_true);
	}

	TP12PFXImportMgr_SetAuthSafeAvail(self, slim_false);

	TP12AuthSafe_Finalize(&self->fAuthSafe);
	TP12PFX_Finalize(&self->fPFX);
}

static slim_int
TP12PFXImportMgr_OnDecode(TP12PFXImportMgr *self)
{
	slim_int err;

	SLIM_ENTER(TP12PFXImportMgr_OnDecode);

	err = TP12PFX_Decode(&self->fPFX, self->fBase.fContent, self->fBase.fContentLen);
	if (err != SLIM_E_OK) {
		TP12PFXImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_PANIC);
		return SLIM_PX_E_DECODE;
	}

	self->fIntegrityMode = TP12PFX_IntegrityMode(&self->fPFX);

	err = TP12PFX_DecodeAuthSafe(&self->fPFX, &self->fAuthSafe);
	if (err != SLIM_E_OK) {
		TP12PFXImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_PANIC);
		return err;
	}

	TP12PFXImportMgr_SetAuthSafeAvail(self, slim_true);
	TP12PFXImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_AUTH);

	return SLIM_E_WOULDBLOCK;
}

static slim_int
TP12PFXImportMgr_OnAuth(TP12PFXImportMgr *self)
{
	slim_int err;

	SLIM_ENTER(TP12PFXImportMgr_OnAuth);

	/* Ugh!:
		the password integrity mode is implemented.
		but the public key integrity mode is not implemented, yet... */
	if (self->fIntegrityMode != SLIM_P12_PASSWORD_INTEGRITY_MODE) {
		TP12PFXImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_PANIC);
		return SLIM_PX_E_NOT_IMPLEMENTED;
	}

	/* do authenticate */

	if (self->fBase.fPassword == slim_nil) {
		TP12PFXImportMgr_SetWaitPassword(self, slim_true);
	} else {
		err = TP12PFX_Authenticate(&self->fPFX, &self->fAuthSafe, self->fBase.fPassword, self->fBase.fPasswordLen);
		if (err == SLIM_E_OK) {
			TP12PFXImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_OPEN);
		} else {
			slim_memory_free(self->fBase.fPassword);
			self->fBase.fPassword = slim_nil;
		}
	}

	return SLIM_E_WOULDBLOCK;
}

static slim_int
TP12PFXImportMgr_OnOpen(TP12PFXImportMgr *self)
{
	slim_int err;
	TP7KeyInfo key_info;

	SLIM_ENTER(TP12PFXImportMgr_OnOpen);

	SLIM_ASSERT(!TP12PFXImportMgr_IsSafeContentsAvail(self));

	if (!TP12PFXImportMgr_IsBeginAuthSafeSeq(self)) {
		TP12AuthSafeIterator_Initialize(&self->fAuthSafeIterator, &self->fAuthSafe);
		TP12PFXImportMgr_SetBeginAuthSafeSeq(self, slim_true);
	}

	/* Ugh!:
		currently, we only support the password privacy mode */
	key_info.fType = SLIM_P7KEYINFO_TYPE_PASSWORD;
	key_info.fData = self->fBase.fPassword;
	key_info.fSize = self->fBase.fPasswordLen;

	err = TP12AuthSafeIterator_OpenSafeContents(
				&self->fAuthSafeIterator, 
				self->fBase.fPassword != slim_nil? &key_info : slim_nil, &self->fSafeContents);

	switch (err) {
	case SLIM_E_OK:
		TP12PFXImportMgr_SetSafeContentsAvail(self, slim_true);
		TP12PFXImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_EXTRACT);
		err = SLIM_E_WOULDBLOCK;
		break;
	case SLIM_E_NOTFOUND:
		/* all items in the AuthSafe have been extracted. finish to extract. */
		TP12AuthSafeIterator_Finalize(&self->fAuthSafeIterator);
		TP12PFXImportMgr_SetBeginAuthSafeSeq(self, slim_false);
		TP12PFXImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_SORT);
		err = SLIM_E_WOULDBLOCK;
		break;
	case SLIM_PX_E_DECRYPTION_ERROR:
		/* incorrect password. retry until canceled by user */
	case SLIM_PX_E_NEED_PASSWORD:
		TP12PFXImportMgr_SetWaitPassword(self, slim_true);
		err = SLIM_PX_E_NEED_PASSWORD;
		break;
	default:
		/* Ugh!: Should we try to import next SafeContents? */
		TP12AuthSafeIterator_Finalize(&self->fAuthSafeIterator);
		TP12PFXImportMgr_SetBeginAuthSafeSeq(self, slim_false);
		TP12PFXImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_PANIC);
		break;
	}

	return err;
}

static slim_int
TP12PFXImportMgr_OnExtract(TP12PFXImportMgr *self)
{
	slim_int err;

	SLIM_ENTER(TP12PFXImportMgr_OnExtract);

	TASN1Iterator_Initialize(&self->fSafeContentsIterator, &self->fSafeContents);
	for (;;) {
		err = TP12PFXImportMgr_ExtractItem(self);
		switch (err) {
		case SLIM_E_OK:
			/* continue to extract */
			break;
		case SLIM_E_NOTFOUND:
			/* all items in a SafeContents have been extracted */
			TP12PFXImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_CLOSE);
			err = SLIM_E_WOULDBLOCK;
			break;
		case SLIM_PX_E_DECRYPTION_ERROR:
			/* incorrect password. retry until canceled by user */
		case SLIM_PX_E_NEED_PASSWORD:
			TP12PFXImportMgr_SetWaitPassword(self, slim_true);
			err = SLIM_PX_E_NEED_PASSWORD;
			break;
		default:
			TP12PFXImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_PANIC);
			break;
		}

		if (err != SLIM_E_OK)
			break;
	}
	TASN1Iterator_Finalize(&self->fSafeContentsIterator);

	return err;
}

static slim_int
TP12PFXImportMgr_OnClose(TP12PFXImportMgr *self)
{
	SLIM_ENTER(TP12PFXImportMgr_OnClose);

	TP12AuthSafeIterator_CloseSafeContents(&self->fAuthSafeIterator);
	TP12PFXImportMgr_SetSafeContentsAvail(self, slim_false);

	/* the AuthSafe has some SafeContents which include some items.
		the sequence [OPEN -> EXTRACT -> CLOSE] is continued 
		until all items are extracted or an error happen */
	TP12PFXImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_OPEN);

	return SLIM_E_WOULDBLOCK;
}

static TPxImportMgr *
PxImportMgr_NewP12(void)
{
	TPxImportMgr *mgr;

	SLIM_ENTER(PxImportMgr_NewP12);

	SLIM_FROM_PUSH(SLIM_SSL_FROM_PKCS);
	mgr = slim_memory_zeroalloc(sizeof(TP12PFXImportMgr));
	SLIM_FROM_POP();
	if (mgr != slim_nil) {
		mgr->fStartProc = (TPxImportMgrStartProc)TP12PFXImportMgr_Start;
		mgr->fEndProc = (TPxImportMgrEndProc)TP12PFXImportMgr_End;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_DECODE] = (TPxImportMgrStateProc)TP12PFXImportMgr_OnDecode;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_AUTH] = (TPxImportMgrStateProc)TP12PFXImportMgr_OnAuth;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_OPEN] = (TPxImportMgrStateProc)TP12PFXImportMgr_OnOpen;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_EXTRACT] = (TPxImportMgrStateProc)TP12PFXImportMgr_OnExtract;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_CLOSE] = (TPxImportMgrStateProc)TP12PFXImportMgr_OnClose;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_SORT] = (TPxImportMgrStateProc)TPxImportMgr_OnSort;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_VERIFY] = (TPxImportMgrStateProc)TPxImportMgr_OnVerify;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_IMPORT] = (TPxImportMgrStateProc)TPxImportMgr_OnImport;
		mgr->fStateProcTable[SLIM_PX_IMPORTMGR_ST_PANIC] = (TPxImportMgrStateProc)TPxImportMgr_OnPanic;
	}

	return mgr;
}

#endif /* SLIM_CONFIG_USE_PKCS12 */


/*------------------------
	PKCS Import Manager
 ------------------------*/

TPxImportMgr *
PxImportMgr_New(slim_int in_type)
{
	TPxImportMgr *mgr;

	SLIM_ENTER(PxImportMgr_New);

	switch (in_type) {
#ifdef SLIM_CONFIG_USE_PKCS7
	case SLIM_PX_IMPORTMGR_TYPE_P7:
		mgr = PxImportMgr_NewP7();
		break;
#endif
#ifdef SLIM_CONFIG_USE_PKCS12
	case SLIM_PX_IMPORTMGR_TYPE_P12:
		mgr = PxImportMgr_NewP12();
		break;
#endif
	default:
		mgr = slim_nil;
		break;
	}

	return mgr;
}

void
TPxImportMgr_Delete(TPxImportMgr *self)
{
	SLIM_ENTER(TPxImportMgr_Delete);

	slim_memory_free(self);
}

void
TPxImportMgr_SetCertList(TPxImportMgr *self, TCertList in_list)
{
	SLIM_ENTER(TPxImportMgr_SetCertList);

	self->fBrowserCertList = in_list;
}

void
TPxImportMgr_SetPrivateKey(TPxImportMgr *self, slim_byte *in_prkey, slim_int in_prkey_len)
{
	/* Ugh!:
		is it possible to use this private as a decryption key 
		for PKCS#12 public-key privacry mode? */

	SLIM_ENTER(TPXImportMgr_SetPrivateKey);

	SLIM_ASSERT(self->fClientPrKey == slim_nil);
	if (self->fClientPrKey != slim_nil)
		return;

	self->fClientPrKey = in_prkey;
	self->fClientPrKeyLen = in_prkey_len;
}

void
TPxImportMgr_Confirm(TPxImportMgr *self, slim_bool in_confirm)
{
	SLIM_ENTER(TPxImportMgr_Confirm);

	TPxImportMgr_SetWaitConfirm(self, slim_false);

	if (!in_confirm) {
		TPxImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_PANIC);
	}
}

slim_bool
TPxImportMgr_SetPassword(TPxImportMgr *self, slim_char *in_pass, slim_int in_len)
{
	slim_int len;
	slim_byte *p;

	SLIM_ENTER(TPxImportMgr_SetPassword);

	TPxImportMgr_SetWaitPassword(self, slim_false);

	if (in_pass == slim_nil || in_len < 0) {
		/* canceled by user */
		TPxImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_PANIC);
		return slim_false;
	}

	len = (in_len > 0 ? in_len : 1);

	SLIM_FROM_PUSH(SLIM_SSL_FROM_PKCS);
	p = slim_memory_alloc(len);
	SLIM_FROM_POP();
	if (p == slim_nil) {
		TPxImportMgr_ChangeState(self, SLIM_PX_IMPORTMGR_ST_PANIC);
		return slim_false;
	}

	if (in_len > 0)
		slim_memcpy(p, in_pass, in_len);

	if (self->fPassword != slim_nil)
		slim_memory_free(self->fPassword);

	self->fPassword = p;
	self->fPasswordLen = in_len;

	return slim_true;
}

slim_bool
TPxImportMgr_Start(TPxImportMgr *self, slim_byte *in_content, slim_int in_content_len)
{
	slim_bool succeed;

	SLIM_ENTER(TPxImportMgr_Start);

	if (in_content == slim_nil || in_content_len <= 0)
		return slim_false;

	self->fFlag = SLIM_PX_IMPORTMGR_FLAG_NONE;
	self->fState = SLIM_PX_IMPORTMGR_ST_DECODE;
	self->fContent = in_content;
	self->fContentLen = in_content_len;
	self->fBrowserCertList = slim_nil;
	self->fClientCertList = slim_nil;
	self->fVerificationResults = SLIM_CERT_E_OK;
	self->fClientPrKey = slim_nil;
	self->fClientPrKeyLen = -1;
	self->fPassword = slim_nil;
	self->fPasswordLen = -1;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_PKCS);
	self->fClientCertList = CertList_New(SLIM_CERTLIST_TYPE_CLIENT);
	SLIM_FROM_POP();
	if (self->fClientCertList == slim_nil) {
		return slim_false;
	}

	if (self->fStartProc != slim_nil) {
		succeed = (*self->fStartProc)(self, in_content, in_content_len);
		if (!succeed)
			TCertList_Delete(self->fClientCertList);
		return succeed;
	}

	return slim_false;
}

void
TPxImportMgr_End(TPxImportMgr *self)
{
	SLIM_ENTER(TPxImportMgr_End);

	if (self->fClientCertList != slim_nil) {
		TCertList_Delete(self->fClientCertList);
		self->fClientCertList = slim_nil;
	}

	if (self->fClientPrKey != slim_nil) {
		if (TPxImportMgr_IsAllocPrKey(self))
			slim_memory_free(self->fClientPrKey);
		self->fClientPrKey = slim_nil;
		TPxImportMgr_SetAllocPrKey(self, slim_false);
	}

	if (self->fPassword != slim_nil) {
		slim_memory_free(self->fPassword);
		self->fPassword = slim_nil;
	}

	if (self->fEndProc != slim_nil)
		(*self->fEndProc)(self);
}

slim_int
TPxImportMgr_Progress(TPxImportMgr *self)
{
	SLIM_ENTER(TPxImportMgr_Progress);

	if (TPxImportMgr_IsWaitPassword(self))
		return SLIM_PX_E_NEED_PASSWORD;

	if (TPxImportMgr_IsWaitPrKey(self))
		return SLIM_PX_E_NEED_PRKEY;

	if (TPxImportMgr_IsWaitConfirm(self))
		return SLIM_PX_E_NEED_CONFIRM;

	if (self->fState < SLIM_PX_IMPORTMGR_ST_DECODE || self->fState > SLIM_PX_IMPORTMGR_ST_PANIC)
		self->fState = SLIM_PX_IMPORTMGR_ST_PANIC;

	return (*self->fStateProcTable[self->fState])(self);
}

#endif /* defined(SLIM_CONFIG_USE_PKCS7) || defined(SLIM_CONFIG_USE_PKCS12) */
