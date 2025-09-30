/*
 * wm_security.c
 * Copyright (C) 2007 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_security_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_security_storage_glue_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_security_glue_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

/**
 * @ Creates instance of TWMSecurity.
 *
 * @return Instance of TWMSecurity  If succeeded.
 *         slim_nil  If failed.
 **/
WM_API TWMSecurity
WMSecurity_New(void)
{
	TWMSecurity self;
	iTWMSecurity *iself;
	
	self = (TWMSecurity)wm_handle_alloc(sizeof(iTWMSecurity));
	if (self == slim_nil) {
		return slim_nil;
	}
	
	iself = TWMSecurity_Lock(self);
	iself->fSecurity = WMSecurityStorageGlue_Initialize();
	if (iself->fSecurity == slim_nil) {
		TWMSecurity_Unlock(self);
		wm_handle_free((slim_handle)self);
		return slim_nil;
	}
	TWMSecurity_Unlock(self);
	return self;
}

/**
 * @ Deletes instance of TWMSecurity.
 *
 * @param[in] self  Instance of TWMSecurity.
 **/
WM_API void
TWMSecurity_Delete(TWMSecurity self)
{
	iTWMSecurity *iself;
	
	SLIM_ASSERT(self != slim_nil);

	iself = TWMSecurity_Lock(self);
	TWMSecurityStorageGlue_Finalize(iself->fSecurity);
	TWMSecurity_Unlock(self);
	wm_handle_free((slim_handle)self);
}

/**
 * @ Add root certificate.
 *
 * @param[in] self  Instance of TWMSecurity.
 * @param[in] in_domain_id  Domain ID.
 * @param[in] in_domain_info  Array of root certificate info.
 * @param[in] in_domain_info_size  Array size of root certificate info.
 *
 * @return SLIM_E_OK  If succeeded.
 *         SLIM_E_INVAL If already add root certificate in same Domain ID, and fail importing certificate.
 *         SLIM_E_NOMEM If memory not enough.
 *         SLIM_WM_E_CERT_FULL If certDB is full.
 **/
WM_API slim_int
TWMSecurity_AddRootCert(TWMSecurity self, slim_int in_domain_id, TCertListImportInfo *in_domain_info, slim_int in_domain_info_size)
{
	iTWMSecurity *iself;
	iTWMSecurityStorageGlue *iSecurity;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMSecurity_Lock(self);
	
	iSecurity = TWMSecurityStorageGlue_Lock(iself->fSecurity);
	ret = iTWMSecurityStorageGlue_ImportCert(iSecurity, in_domain_info, in_domain_info_size, in_domain_id);
	TWMSecurityStorageGlue_Unlock(iself->fSecurity);
	
	TWMSecurity_Unlock(self);
	
	return ret;
}

/**
 * @ Creates instance of TWMSecurity.
 *
 * @param[in] in_security  Instance of TWMSecurity.
 *
 * @return Instance of TWMVerifier  If succeeded.
 *         slim_nil  If failed.
 **/
WM_API TWMVerifier
WMVerifier_New(TWMSecurity in_security)
{
	TWMVerifier self;
	iTWMVerifier *iself;
	
	self = (TWMVerifier)wm_handle_alloc(sizeof(iTWMVerifier));
	if (self == slim_nil) {
		return slim_nil;
	}
	iself = TWMVerifier_Lock(self);
	iself->fSecurity = in_security;
	iself->fCertChain = slim_nil;
	iself->fRootDsc = -1;
	iself->fSignature = slim_nil;
	iself->fSignatureLen = 0;
	iself->fPackage= slim_nil;
	iself->fPackageLen = 0;
	iself->fCheckExpire = slim_true;
	
	TWMVerifier_Unlock(self);

	return self;
}

/**
 * @ Deletes instance of TWMVerifier.
 *
 * @param[in] self  Instance of TWMVerifier.
 **/
WM_API void
TWMVerifier_Delete(TWMVerifier self)
{
	SLIM_ASSERT(self != slim_nil);
	wm_handle_free((slim_handle)self);
}

/**
 * @ Sets certificate chain.
 *
 * @param[in] self  Instance of TWMVerifier.
 * @param[in] in_cert_list  certificate chain.
 *
 * @return SLIM_E_OK  If succeeded.
 *         SLIM_WM_E_ILLEGAL_STATE  If state is illegal.
 **/
WM_API slim_int
TWMVerifier_SetCertList(TWMVerifier self, TCertList in_cert_list)
{
	iTWMVerifier *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMVerifier_Lock(self);
	if (iself->fCertChain != slim_nil) {
		TWMVerifier_Unlock(self);
		return SLIM_WM_E_ILLEGAL_STATE;
	}
	iself->fCertChain = in_cert_list;
	TWMVerifier_Unlock(self);
	
	return SLIM_E_OK;
}

/**
 * @ Verify certificate chain.
 *
 * @param[in] in_security  Instance of TWMSecurity.
 * @param[in] in_time  Current time.
 *
 * @return SLIM_E_OK  If verified.
 *         SLIM_E_NOMEM  If memory not enough.
 *         SLIM_E_INVAL  If certificate chain is incorrect.
 *         SLIM_WM_E_EXPIRED  If certificate is expired.
 *         SLIM_WM_E_SELFSIGN  If certificate is self-signature.
 **/
WM_API slim_int
TWMVerifier_Certify(TWMVerifier self, slim_time *in_time)
{
	iTWMVerifier *iself;
	iTWMSecurity *iSecurity;
	iTWMSecurityStorageGlue *iSecurityGlue;
	slim_int ret, root_dsc = -1;
	slim_bool ret_bool;
	TWMCertPathGlue path;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMVerifier_Lock(self);

	if (iself->fCertChain == slim_nil) {
		TWMVerifier_Unlock(self);
		return SLIM_E_INVAL;
	}

	if (iself->fCheckExpire) {
		if (in_time == slim_nil) {
			TWMVerifier_Unlock(self);
			return SLIM_WM_E_EXPIRED;
		}
	}

	iSecurity = TWMSecurity_Lock(iself->fSecurity);
	iSecurityGlue = TWMSecurityStorageGlue_Lock(iSecurity->fSecurity);
	path = WMCertPathGlue_NewCertPath(&iSecurityGlue->fCertDB);
	TWMCertPathGlue_RegistCertPath(path, iself->fCertChain);
	ret_bool = TWMCertPathGlue_VerifyCertPathWithTime(path, (TWMSecurityGlueRootCert *)&root_dsc, in_time, iself->fCheckExpire);
	
	if (ret_bool != slim_true) {
		if (root_dsc == (slim_int)WMCERTPTH_GLUE_CERT_EXPIRED) {
			ret = SLIM_WM_E_EXPIRED;
		} else if (root_dsc == (slim_int)WMCERTPTH_GLUE_SELF_ISSUER) {
			ret = SLIM_WM_E_SELFSIGN;
		} else {
			ret = SLIM_E_INVAL;
		}
	} else {
		iself->fRootDsc = root_dsc;
		ret = SLIM_E_OK;
	}
	
	TWMCertPathGlue_DeleteCertPath(path);
	TWMSecurityStorageGlue_Unlock(iSecurity->fSecurity);
	TWMSecurity_Unlock(iself->fSecurity);
	TWMVerifier_Unlock(self);
	
	return ret;
}

/**
 * @ Sets Signature.
 *
 * @param[in] in_security  Instance of TWMSecurity.
 * @param[in] in_signature  Signature.
 * @param[in] in_signature_len  Length of signature.
 *
 * @return SLIM_E_OK  If succeeded.
 *         SLIM_E_INVAL  If argument is illegal
 *         SLIM_WM_E_ILLEGAL_STATE  If state is illegal
 **/
WM_API slim_int 
TWMVerifier_SetSignature(TWMVerifier self, slim_byte *in_signature, slim_int in_signature_len)
{
	iTWMVerifier *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (in_signature == slim_nil || in_signature_len < 0) {
		return SLIM_E_INVAL;
	}
	
	iself = TWMVerifier_Lock(self);
	if (iself->fSignature != slim_nil) {
		TWMVerifier_Unlock(self);
		return SLIM_WM_E_ILLEGAL_STATE;
	}
	iself->fSignature = in_signature;
	iself->fSignatureLen = in_signature_len;
	TWMVerifier_Unlock(self);
	
	return SLIM_E_OK;
}

/**
 * @ Sets target of verifying signature.
 *
 * @param[in] in_security  Instance of TWMSecurity.
 * @param[in] in_package  Package for signature verification.
 * @param[in] in_package_size  Size of Package for signature verification.
 *
 * @return SLIM_E_OK  If succeeded.
 *         SLIM_E_INVAL  If argument is illegal
 *         SLIM_WM_E_ILLEGAL_STATE  If state is an illegal
 **/
WM_API slim_int 
TWMVerifier_SetPackage(TWMVerifier self, slim_vhandle in_package, slim_int in_package_size)
{
	iTWMVerifier *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (in_package == slim_nil || in_package_size < 0) {
		return SLIM_E_INVAL;
	}
	
	iself = TWMVerifier_Lock(self);
	if (iself->fPackage != slim_nil) {
		TWMVerifier_Unlock(self);
		return SLIM_WM_E_ILLEGAL_STATE;
	}
	iself->fPackage = in_package;
	iself->fPackageLen = in_package_size;
	TWMVerifier_Unlock(self);

	return SLIM_E_OK;
}

/**
 * @ Verify signature.
 *
 * @param[in] in_security  Instance of TWMSecurity.
 *
 * @return SLIM_E_OK  If verified.
 *         SLIM_E_NOMEM  If memory not enough.
 *         SLIM_E_INVAL  If the verification is failed, and the signature is incorrect.
 *         SLIM_WM_E_ILLEGAL_STATE  If certificate is not yet verified, and the signature, the Package and the certificate chain 
 *                                        are not yet set.
 **/
WM_API slim_int
TWMVerifier_Verify(TWMVerifier self)
{
	iTWMVerifier *iself;
	iTWMSecurity *iSecurity;
	iTWMSecurityStorageGlue *iSecurityGlue;
	TWMCertPathGlue path;
	slim_byte *package_data;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMVerifier_Lock(self);
	
	if (iself->fSignature == slim_nil || iself->fPackage == slim_nil 
		|| iself->fCertChain == slim_nil || iself->fRootDsc == -1) {
		TWMVerifier_Unlock(self);
		return SLIM_WM_E_ILLEGAL_STATE;
	}
	
	iSecurity = TWMSecurity_Lock(iself->fSecurity);
	iSecurityGlue = TWMSecurityStorageGlue_Lock(iSecurity->fSecurity);
	path = WMCertPathGlue_NewCertPath(&iSecurityGlue->fCertDB);
	TWMCertPathGlue_RegistCertPath(path, iself->fCertChain);
	package_data = wm_vhandle_lock(iself->fPackage);
	ret = TWMCertPathGlue_VerifyPackage(path, package_data, iself->fPackageLen, iself->fSignature, iself->fSignatureLen);
	wm_vhandle_unlock(iself->fPackage);
	TWMCertPathGlue_DeleteCertPath(path);
	TWMSecurityStorageGlue_Unlock(iSecurity->fSecurity);
	TWMSecurity_Unlock(iself->fSecurity);
	
	if (ret != SLIM_E_OK) {
		iself->fRootDsc = -1;
		if (ret != SLIM_E_NOMEM) {
			ret = SLIM_E_INVAL;
		}
	}
	
	TWMVerifier_Unlock(self);
	return ret;
}

/**
 * @ Gets signature.
 *
 * @param[in] in_security  Instance of TWMSecurity.
 *
 * @return 0<=  Domain ID.
 *         -1  If can't specify a domain.
 **/
WM_API slim_int
TWMVerifier_DomainID(TWMVerifier self)
{
	iTWMVerifier *iself;
	iTWMSecurity *iSecurity;
	iTWMSecurityStorageGlue *iSecurityGlue;
	slim_int i, domain_num;
	slim_int ret = -1;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMVerifier_Lock(self);
	if (iself->fCertChain == slim_nil || iself->fRootDsc == -1) {
		TWMVerifier_Unlock(self);
		return ret;
	}
	
	iSecurity = TWMSecurity_Lock(iself->fSecurity);
	iSecurityGlue = TWMSecurityStorageGlue_Lock(iSecurity->fSecurity);
	domain_num = TOpaqueArray_Length(&iSecurityGlue->fCertArray);

	for (i = 0; i < domain_num; i++) {
		slim_int j, len;
		TWMCertInfo *cert_info;

		cert_info = (TWMCertInfo *)TOpaqueArray_GetItem(&iSecurityGlue->fCertArray, i);
		if (slim_nil == cert_info) {
			continue;
		}
		
		len = TCertList_Length(cert_info->fCertList);
		for (j = 0; j < len; j++) {
			TCertListItem item;
			TCertList_GetItem(cert_info->fCertList, j, &item);
			if ((slim_int)(item.u.Rec.fID) == iself->fRootDsc) {
				ret = cert_info->fDomainID;
				goto found;
			}
		}
	}
	SLIM_ASSERT(ret == -1);
	
found:
	TWMSecurityStorageGlue_Unlock(iSecurity->fSecurity);
	TWMSecurity_Unlock(iself->fSecurity);
	TWMVerifier_Unlock(self);
	return ret;
}

/**
 * @ Gets signature.
 *
 * @param[in] in_security  Instance of TWMSecurity.
 * @param[in] in_enable  Configuration of expire check
 *
 * @return SLIM_E_OK  If succeeded.
 *         SLIM_E_INVAL  If verification of certificate has already started or completed.
 **/
WM_API slim_int
TWMVerifier_EnableExpireCheck(TWMVerifier self, slim_bool in_enable)
{
	iTWMVerifier *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMVerifier_Lock(self);

	if (iself->fRootDsc != -1) {
		TWMVerifier_Unlock(self);
		return SLIM_E_INVAL;
	}
	
	iself->fCheckExpire = in_enable;
	TWMVerifier_Unlock(self);
	
	return SLIM_E_OK;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef WM_TEST
#include <unittest/libwidgetmgrtest/wm_security_test.c>
#endif /* JAM_TEST */
