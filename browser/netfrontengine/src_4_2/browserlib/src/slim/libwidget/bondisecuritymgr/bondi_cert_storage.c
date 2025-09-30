/*
 * bondi_cert_storage.c
 * Copyright (C) 2009-2010 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#include <slim/widget/bondisecuritymgr/bondisecuritymgr.h>
#include <slim/private/widget/bondisecuritymgr/bondi_cert_storage.h>

static slim_bool
iTBONDICertStorage_InitializeDB(iTBONDICertStorage *iself)
{
	TCertDB *cert_db;

	if (!TRomCertStore_Initialize(&iself->fRomStore, SLIM_SSL_ROMSTORE_LIMIT_RECORDS)) {
		return slim_false;
	}
	if (!TMemCertStore_Initialize(&iself->fMemStore, SLIM_SSL_MEMSTORE_LIMIT_RECORDS)) {
		TRomCertStore_Finalize(&iself->fRomStore);
		return slim_false;
	}
	
	cert_db = &iself->fCertDB;

	TCertDB_Initialize(cert_db);
	TCertDB_RegisterStore(cert_db, SLIM_CERT_STORE_TYPE_ROM, &iself->fRomStore.fBase);
	TCertDB_RegisterStore(cert_db, SLIM_CERT_STORE_TYPE_MEM, &iself->fMemStore.fBase);
	return slim_true;
}


static void
iTBONDICertStorage_FinalizeDB(iTBONDICertStorage *iself)
{
	TMemCertStore_Finalize(&iself->fMemStore);
	TRomCertStore_Finalize(&iself->fRomStore);
	TCertDB_Finalize(&iself->fCertDB);
}

slim_int
TBONDICertStorage_ImportCert(TBONDICertStorage self, TCertListImportInfo *in_info)
{
	iTBONDICertStorage *iself;
	TCertDBManager certMgr;
	TCertList cert_list;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_info != slim_nil);

	iself = TBONDICertStorage_Lock(self);

	TCertDBManager_Initialize(&certMgr, &iself->fCertDB);
	
	ret = TCertDBManager_OpenDB(&certMgr, SLIM_CERTSTORE_OPENMODE_RW);
	if (ret != SLIM_E_OK) {
		SLIM_ASSERT(ret == SLIM_E_NOMEM);
		goto exit_0;
	}

	ret = TCertDBManager_MakeCertList(&certMgr, SLIM_CERT_TYPEFLAG_NONE, slim_true, &cert_list);
	if (ret != SLIM_E_OK) {
		SLIM_ASSERT(ret == SLIM_E_NOMEM);
		goto exit_1;
	}

	ret = TCertList_ImportCert(cert_list, in_info, slim_false);
	if (ret < 0) {
		switch (ret) {
		case SLIM_CERTLIST_E_NOMEM:
			ret = SLIM_E_NOMEM;
			break;
		case SLIM_CERTLIST_E_FULL:
			ret = SLIM_BONDI_E_CERT_FULL;
			break;
		case SLIM_CERTLIST_E_DECODE:
			ret = SLIM_BONDI_E_DECODE;
			break;
		case SLIM_CERTLIST_E_SAME:
			ret = SLIM_BONDI_E_SAME;
			break;
		default:
			ret = SLIM_E_GENERIC;
			break;
		}
	}

	TCertList_Delete(cert_list);
exit_1:
	TCertDBManager_CloseDB(&certMgr);
exit_0:
	TCertDBManager_Finalize(&certMgr);

	TBONDICertStorage_Unlock(self);

	return ret;
}

slim_int
TBONDICertStorage_ImportCertForContents(TBONDICertStorage self, TCertListImportInfo *in_info)
{
	iTBONDICertStorage *iself;
	TBONDIDERCert cert;
	iTBONDIDERCert *icert;
	slim_byte *value;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_info != slim_nil);

	iself = TBONDICertStorage_Lock(self);

	cert = (TBONDIDERCert)slim_handle_alloc(sizeof(iTBONDIDERCert));
	if (cert == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit;
	}
	icert = TBONDIDERCert_Lock(cert);
	icert->fDERCert = slim_handle_alloc(in_info->fDERCertLen);
	if (icert->fDERCert == slim_nil) {
		TBONDIDERCert_Unlock(cert);
		ret = SLIM_E_NOMEM;
		slim_handle_free((slim_handle)cert);
		goto exit;
	}
	value = (slim_byte*)slim_handle_locate(icert->fDERCert);
	slim_memcpy(value, in_info->fDERCert, in_info->fDERCertLen);
	slim_handle_unlocate(icert->fDERCert);
	icert->fDERCertLen = in_info->fDERCertLen;
	ret = TOpaqueArray_Append(&iself->fDERCertArray, (slim_opaque)cert);
	if (ret == -1) {
		slim_handle_free((slim_handle)icert->fDERCert);
		TBONDIDERCert_Unlock(cert);
		slim_handle_free((slim_handle)cert);
		ret = SLIM_E_NOMEM;
	} else {
		TBONDIDERCert_Unlock(cert);
	}

exit:
	TBONDICertStorage_Unlock(self);

	return ret;
}

slim_int
TBONDICertStorage_GetDERCertNum(TBONDICertStorage self)
{
	slim_int len;

	iTBONDICertStorage *iself;

	iself = TBONDICertStorage_Locate(self);
	len = TOpaqueArray_Length(&iself->fDERCertArray);
	TBONDICertStorage_Unlocate(self);

	return len;
}

slim_int
TBONDICertStorage_GetDERCert(TBONDICertStorage self, slim_int in_index, TBONDIDERCert *out_cert)
{
	iTBONDICertStorage *iself;
	slim_int len, index;

	iself = TBONDICertStorage_Lock(self);
	len = TOpaqueArray_Length(&iself->fDERCertArray);
	index = in_index - 1;
	if (len <= index) {
		TBONDICertStorage_Unlock(self);
		return SLIM_E_INVAL;
	}
	*out_cert = (TBONDIDERCert)TOpaqueArray_GetItem(&iself->fDERCertArray, index);
	TBONDICertStorage_Unlock(self);
	return SLIM_E_OK;
}

TBONDICertStorage
BONDICertStorage_New()
{
	TBONDICertStorage self;
	iTBONDICertStorage *iself;

	self = (TBONDICertStorage)slim_handle_alloc(sizeof(iTBONDICertStorage));
	if (slim_nil == self) {
		return slim_nil;
	}

	iself = TBONDICertStorage_Lock(self);
	if (!iTBONDICertStorage_InitializeDB(iself)) {
		goto err;
	}
	if (!TOpaqueArray_Initialize(&iself->fDERCertArray)) {
		goto err_1;
	}
	TBONDICertStorage_Unlock(self);
	return self;

err_1:
	iTBONDICertStorage_FinalizeDB(iself);
err:
	TBONDICertStorage_Unlock(self);
	slim_handle_free((slim_handle)self);
	return slim_nil;

}

void
TBONDICertStorage_Delete(TBONDICertStorage self)
{
	iTBONDICertStorage *iself;
	TBONDIDERCert der_cert;
	iTBONDIDERCert *ider_cert;

	SLIM_ASSERT(self != slim_nil);

	iself = TBONDICertStorage_Lock(self);
	der_cert = (TBONDIDERCert)TOpaqueArray_GetLastItem(&iself->fDERCertArray);
	while(der_cert != slim_nil) {
		if (der_cert != slim_nil) {
			ider_cert = TBONDIDERCert_Lock(der_cert);
			if (ider_cert->fDERCert != slim_nil) {
				slim_handle_free(ider_cert->fDERCert);
			}
			ider_cert->fDERCertLen = 0;
			TBONDIDERCert_Unlock(der_cert);
			slim_handle_free((slim_handle)der_cert);
		}
		TOpaqueArray_RemoveLast(&iself->fDERCertArray);
		der_cert = (TBONDIDERCert)TOpaqueArray_GetLastItem(&iself->fDERCertArray);
	}
	TOpaqueArray_Finalize(&iself->fDERCertArray);
	iTBONDICertStorage_FinalizeDB(iself);
	TBONDICertStorage_Unlock(self);
	slim_handle_free((slim_handle)self);
}

/**
 * @ Creates instance of TBONDICertStorage.
 *
 * @param[in] in_cert_storage  Instance of TBONDICertStorage.
 *
 * @return Instance of TBONDIVerifier  If succeeded.
 *         slim_nil  If failed.
 **/
TBONDIVerifier
BONDIVerifier_New(TBONDICertStorage in_cert_storage)
{
	TBONDIVerifier self;
	iTBONDIVerifier *iself;
	
	self = (TBONDIVerifier)slim_handle_alloc(sizeof(iTBONDIVerifier));
	if (self == slim_nil) {
		return slim_nil;
	}
	iself = TBONDIVerifier_Lock(self);
	iself->fCertStorage = in_cert_storage;
	iself->fCertChain = slim_nil;
	iself->fRootDsc = -1;
	iself->fCheckExpire = slim_true;
	
	TBONDIVerifier_Unlock(self);

	return self;
}

/**
 * @ Deletes instance of TBONDIVerifier.
 *
 * @param[in] self  Instance of TBONDIVerifier.
 **/
void
TBONDIVerifier_Delete(TBONDIVerifier self)
{
	SLIM_ASSERT(self != slim_nil);
	slim_handle_free((slim_handle)self);
}

/**
 * @ Sets certificate chain.
 *
 * @param[in] self  Instance of TBONDIVerifier.
 * @param[in] in_cert_list  certificate chain.
 *
 * @return SLIM_E_OK  If succeeded.
 *         BONDI_CERT_STORAGE_ILLEGAL_STATE  If state is illegal.
 **/
slim_int
TBONDIVerifier_SetCertList(TBONDIVerifier self, TCertList in_cert_list)
{
	iTBONDIVerifier *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TBONDIVerifier_Lock(self);
	if (iself->fCertChain != slim_nil) {
		TBONDIVerifier_Unlock(self);
		return BONDI_CERT_STORAGE_ILLEGAL_STATE;
	}
	iself->fCertChain = in_cert_list;
	TBONDIVerifier_Unlock(self);
	
	return SLIM_E_OK;
}

static slim_bool
iTBONDIVerifier_VerifyCertWithTime(iTBONDIVerifier *iself, slim_opaque *out_root_dsc, slim_time *in_time, slim_bool in_chk_expire)
{
	iTBONDICertStorage *icert_storage;
	TCertDBManager cert_mgr;
	TCertDB *cert_db;
	TCert *last_cert, *subject;
	slim_int ret;
	slim_bool retval;

	SLIM_ASSERT(out_root_dsc != slim_nil);
	
	retval = slim_false;

	icert_storage = TBONDICertStorage_Lock(iself->fCertStorage);

	cert_db = &icert_storage->fCertDB;

	TCertDBManager_Initialize(&cert_mgr, cert_db);
	ret = TCertDBManager_OpenDB(&cert_mgr, SLIM_CERT_STORE_TYPE_NONE);
	if (ret != SLIM_E_OK) {
		goto bailout0;
	}
	ret = TCertDBManager_VerifyCertList(&cert_mgr, iself->fCertChain, 0, slim_nil, in_time);
	if (SLIM_CERT_E_OK != (ret & SLIM_CERT_FATAL_ERR_MASK)) {
		goto bailout;
	}
	if (SLIM_CERT_E_EXPIRED == (ret & SLIM_CERT_E_EXPIRED)) {
		if (in_chk_expire) {
			*out_root_dsc = BONDI_CERT_STORAGE_EXPIRED;
			goto bailout;
		}
		ret &= ~SLIM_CERT_E_EXPIRED;
	}
	if (SLIM_CERT_E_ROOT_EXPIRED == (ret & SLIM_CERT_E_ROOT_EXPIRED)) {
		if (in_chk_expire) {
			*out_root_dsc = BONDI_CERT_STORAGE_EXPIRED;
			goto bailout;
		}
		ret &= ~SLIM_CERT_E_ROOT_EXPIRED;
	}
	if (SLIM_CERT_E_NOISSUER == ret) {
		SLIM_DP(("TBONDIVerifier:[cert verify] no issuer"));
		if (SLIM_CERT_E_OK == TCertList_BeginDecodeLast(iself->fCertChain, &subject)) {
			if (TCert_IsRoot(subject)) {
				ret = SLIM_CERT_E_OK;
			}
			TCertList_EndDecode(iself->fCertChain, subject);
			if (SLIM_CERT_E_OK == ret){
				*out_root_dsc = BONDI_CERT_STORAGE_SELF_ISSUER;
				retval = slim_false; /* MUST NOT return true, otherwise MIDP INCOMPLIENT!! */
				goto bailout;
			}
		} else {
			SLIM_DP(("TBONDIVerifier:[cert verify] subject decode error"));
			goto bailout;
		}
	}
	if (ret != SLIM_CERT_E_OK) {
		SLIM_DP(("TBONDIVerifier:[cert verify] verify error"));
		goto bailout;
	}
	
	if (TCertList_BeginDecodeLast(iself->fCertChain, &last_cert) == SLIM_CERT_E_OK) {
		TCertFindInfo info;
		slim_int type, result;
		slim_opaque id;
		info.fFrom = SLIM_CERT_TYPEFLAG_ROOT;
		info.fKeyType = SLIM_CERT_KEYTYPE_SUBJECT;
		info.fKey.uDN = &last_cert->fIssuer;
		result = TCertDBManager_Find(&cert_mgr, &info, &type, &id);
		TCertList_EndDecode(iself->fCertChain, last_cert);
		if (result != SLIM_E_OK) {
			SLIM_DP(("TBONDIVerifier:[cert verify] find error"));
			goto bailout;
		}
		*out_root_dsc = (slim_opaque)id;
		retval = slim_true;
		goto bailout;
	}
	SLIM_DP(("TBONDIVerifier:[cert verify] last cert decode error"));

bailout:
	TCertDBManager_CloseDB(&cert_mgr);
bailout0:
	TCertDBManager_Finalize(&cert_mgr);
	TBONDICertStorage_Unlock(iself->fCertStorage);
	return retval;
}

/**
 * @ Verify certificate chain.
 *
 * @param[in] in_security  Instance of TBONDISecurity.
 * @param[in] in_time  Current time.
 *
 * @return SLIM_E_OK  If verified.
 *         SLIM_E_NOMEM  If memory not enough.
 *         SLIM_E_INVAL  If certificate chain is incorrect.
 *         SLIM_BONDI_E_EXPIRED  If certificate is expired.
 *         SLIM_BONDI_E_SELFSIGN  If certificate is self-signature.
 **/
slim_int
TBONDIVerifier_Certify(TBONDIVerifier self, slim_time *in_time)
{
	iTBONDIVerifier *iself;
	slim_int ret, root_dsc = -1;
	slim_bool ret_bool;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TBONDIVerifier_Lock(self);

	if (iself->fCertChain == slim_nil) {
		TBONDIVerifier_Unlock(self);
		return SLIM_E_INVAL;
	}

	if (iself->fCheckExpire) {
		if (in_time == slim_nil) {
			TBONDIVerifier_Unlock(self);
			return SLIM_BONDI_E_EXPIRED;
		}
	}

	ret_bool = iTBONDIVerifier_VerifyCertWithTime(iself, (slim_opaque *)&root_dsc, in_time, iself->fCheckExpire);

	if (!ret_bool) {
		if (root_dsc == (slim_int)BONDI_CERT_STORAGE_EXPIRED) {
			ret = SLIM_BONDI_E_EXPIRED;
		} else if (root_dsc == (slim_int)BONDI_CERT_STORAGE_SELF_ISSUER) {
			ret = SLIM_BONDI_E_SELFSIGN;
		} else {
			ret = SLIM_E_INVAL;
		}
	} else {
		iself->fRootDsc = root_dsc;
		ret = SLIM_E_OK;
	}
	
	TBONDIVerifier_Unlock(self);
	
	return ret;
}

/**
 * @ Gets signature.
 *
 * @param[in] in_security  Instance of TBONDISecurity.
 * @param[in] in_enable  Configuration of expire check
 *
 * @return SLIM_E_OK  If succeeded.
 *         SLIM_E_INVAL  If verification of certificate has already started or completed.
 **/
slim_int
TBONDIVerifier_EnableExpireCheck(TBONDIVerifier self, slim_bool in_enable)
{
	iTBONDIVerifier *iself;

	SLIM_ASSERT(self != slim_nil);

	iself = TBONDIVerifier_Lock(self);

	if (iself->fRootDsc != -1) {
		TBONDIVerifier_Unlock(self);
		return SLIM_E_INVAL;
	}

	iself->fCheckExpire = in_enable;
	TBONDIVerifier_Unlock(self);

	return SLIM_E_OK;
}

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
