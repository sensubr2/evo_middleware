/*
 * wm_security_glue.c
 * Copyright (C) 2004-2007 ACCESS CO.,LTD.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_security_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_security_glue_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

typedef struct TSlimCertPathDB_ {
	TCertList fPathList;
	TCertDB *fpCertDB;
	TRomCertStore *fpRomStore;
	TMemCertStore *fpMemStore;
} TSlimCertPathDB;

WM_PROTECTED TWMCertPathGlue
WMCertPathGlue_NewCertPath(TCertDB *in_db)
{
	TSlimCertPathDB *common;

	SLIM_ASSERT(slim_nil != in_db);

	common = (TSlimCertPathDB*)wm_memory_alloc(sizeof(TSlimCertPathDB));
	if (slim_nil == common) {
		return slim_nil;
	}
	common->fpCertDB = in_db;

	return (TWMCertPathGlue)common;
}

WM_PROTECTED void
TWMCertPathGlue_DeleteCertPath(TWMCertPathGlue self)
{
	TSlimCertPathDB *common;

	SLIM_ASSERT(slim_nil != self);

	common = (TSlimCertPathDB *)self;
	wm_memory_free(common);
}

WM_PROTECTED void
TWMCertPathGlue_RegistCertPath(TWMCertPathGlue self, TCertList in_cert)
{
	TSlimCertPathDB *common;

	SLIM_ASSERT(slim_nil != self);

	common = (TSlimCertPathDB *)self;
	common->fPathList = in_cert;
}

WM_PROTECTED slim_bool
TWMCertPathGlue_VerifyCertPathWithTime(TWMCertPathGlue self, TWMSecurityGlueRootCert *out_root_dsc, slim_time *in_time, slim_bool in_chk_expire)
{
	TSlimCertPathDB *common;
	TCert *last_cert;
	slim_int ret;
	TCert *subject;
	TCertDBManager certMgr;
    slim_bool retval;

	SLIM_ASSERT(slim_nil != self);
	SLIM_ASSERT(slim_nil != out_root_dsc);
	
	common = (TSlimCertPathDB *)self;
    retval = slim_false;

	TCertDBManager_Initialize(&certMgr, common->fpCertDB);
    ret = TCertDBManager_OpenDB(&certMgr, SLIM_CERT_STORE_TYPE_NONE);
	if (SLIM_E_OK != ret) {
		TCertDBManager_Finalize(&certMgr);
		return retval;
	}
    ret = TCertDBManager_VerifyCertList(&certMgr, common->fPathList, 0, slim_nil, in_time);
	if (SLIM_CERT_E_OK != (ret&SLIM_CERT_FATAL_ERR_MASK)) {
		goto bailout;
    }
	if (SLIM_CERT_E_EXPIRED == (ret&SLIM_CERT_E_EXPIRED)) {
		if (in_chk_expire != slim_false) {
			*out_root_dsc = WMCERTPTH_GLUE_CERT_EXPIRED;
			goto bailout;
		}
		ret &= ~SLIM_CERT_E_EXPIRED;
	}
	if (SLIM_CERT_E_ROOT_EXPIRED == (ret&SLIM_CERT_E_ROOT_EXPIRED)) {
		if (in_chk_expire != slim_false) {
			*out_root_dsc = WMCERTPTH_GLUE_CERT_EXPIRED;
			goto bailout;
		}
		ret &= ~SLIM_CERT_E_ROOT_EXPIRED;
	}
	if (SLIM_CERT_E_NOISSUER == ret) {
		WM_DP(("WMSecurtyGlue:[cert verify] no issuer"));
		if (SLIM_CERT_E_OK == TCertList_BeginDecodeLast(common->fPathList, &subject)) {
			if (TCert_IsRoot(subject)) {
				ret = SLIM_CERT_E_OK;
			}
			TCertList_EndDecode(common->fPathList, subject);
			if (SLIM_CERT_E_OK == ret){
				*out_root_dsc = WMCERTPTH_GLUE_SELF_ISSUER;
				retval = slim_false; /* MUST NOT return true, otherwise MIDP INCOMPLIENT!! */
				goto bailout;
			}
		} else {
			WM_DP(("WMSecurtyGlue:[cert verify] subject decode error"));
            goto bailout;
		}
	}
	if (ret != SLIM_CERT_E_OK) {
		WM_DP(("WMSecurtyGlue:[cert verify] verify error"));
        goto bailout;
	}
	
	if (TCertList_BeginDecodeLast(common->fPathList, &last_cert) == SLIM_CERT_E_OK) {
		TCertFindInfo info;
        slim_int type, result;
        slim_opaque id;
		info.fFrom = SLIM_CERT_TYPEFLAG_ROOT;
		info.fKeyType = SLIM_CERT_KEYTYPE_SUBJECT;
		info.fKey.uDN = &last_cert->fIssuer;
		result = TCertDBManager_Find(&certMgr, &info, &type, &id);
		TCertList_EndDecode(common->fPathList, last_cert);
		*out_root_dsc = (TWMSecurityGlueRootCert)id;
		retval = slim_true;
        goto bailout;
	}
	WM_DP(("WMSecurtyGlue:[cert verify] last cert decode error"));

bailout:
    TCertDBManager_CloseDB(&certMgr);
	TCertDBManager_Finalize(&certMgr);
    return retval;
}

WM_PROTECTED slim_int
TWMCertPathGlue_VerifyPackage(TWMCertPathGlue self, slim_char *in_jar, slim_int in_jar_size, slim_char *in_sign, slim_int in_sign_len)
{
	TSlimCertPathDB *common;
	TCert *first_cert;
	slim_int ret;

	SLIM_ASSERT(slim_nil != self);

	common = (TSlimCertPathDB *)self;

	if ((ret = TCertList_BeginDecodeFirst(common->fPathList, &first_cert)) == SLIM_CERT_E_OK) {
		ret = TRSAPublicKey_Verify(&first_cert->fPublicKey, SLIM_CRYPT_SIGN_ALGO_SHA1_RSA_SIGN,
								   in_jar, in_jar_size, in_sign, in_sign_len);
		TCertList_EndDecode(common->fPathList, first_cert);
	} else if (ret == SLIM_CERT_E_NOMEM) {
		ret = SLIM_E_NOMEM;
	} else {
		WM_DP(("WMSecurtyGlue:[data verify] first decode error"));
	}
	return ret;
}

/*
Local Variables:
mode: c
tab-width: 4
c-basic-offset: 4
indent-tabs-mode: t
End:
*/

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */
