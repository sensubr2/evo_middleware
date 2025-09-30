/*
	cert_util.c
	Copyright(c) 2004-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
/* Use Sup Handler */
#include <slim/sup/certutil.h>

static SLIM_ROM slim_char cHexTable[] = "0123456789ABCDEF";

slim_bool
TCert_Sup_IssuerName(TCert *self, slim_int in_attr, slim_char **out_buf, slim_int *out_len)
{
	slim_bool ret;

	SLIM_ASSERT(in_attr == SLIM_CERT_NAME_C || in_attr == SLIM_CERT_NAME_S || in_attr == SLIM_CERT_NAME_L || in_attr == SLIM_CERT_NAME_ST ||
				in_attr == SLIM_CERT_NAME_O || in_attr == SLIM_CERT_NAME_OU || in_attr == SLIM_CERT_NAME_CN || in_attr == SLIM_CERT_NAME_EMAIL);

	ret = TCert_BeginPeekIssuerRDN(self, in_attr);
	if (ret) {
		*out_len = TCert_PeekIssuerRDN(self, out_buf);
		if (*out_len == -1) {
			*out_len = 0;
		}
		TCert_EndPeekIssuerRDN(self);
	}

	return ret;
}

slim_bool
TCert_Sup_SubjectName(TCert *self, slim_int in_attr, slim_char **out_buf, slim_int *out_len)
{
	slim_bool ret;

	SLIM_ASSERT(in_attr == SLIM_CERT_NAME_C || in_attr == SLIM_CERT_NAME_S || in_attr == SLIM_CERT_NAME_L || in_attr == SLIM_CERT_NAME_ST ||
				in_attr == SLIM_CERT_NAME_O || in_attr == SLIM_CERT_NAME_OU || in_attr == SLIM_CERT_NAME_CN || in_attr == SLIM_CERT_NAME_EMAIL);

	ret = TCert_BeginPeekSubjectRDN(self, in_attr);
	if (ret) {
		*out_len = TCert_PeekSubjectRDN(self, out_buf);
		if (*out_len == -1) {
			*out_len = 0;
		}
		TCert_EndPeekSubjectRDN(self);
	}

	return ret;
}

TString
TCert_Sup_MakeIssuerNameString(TCert *self, slim_int in_attr)
{
	slim_char *buf;
	slim_int len;

	SLIM_ASSERT(in_attr == SLIM_CERT_NAME_C || in_attr == SLIM_CERT_NAME_S || in_attr == SLIM_CERT_NAME_L || in_attr == SLIM_CERT_NAME_ST ||
				in_attr == SLIM_CERT_NAME_O || in_attr == SLIM_CERT_NAME_OU || in_attr == SLIM_CERT_NAME_CN || in_attr == SLIM_CERT_NAME_EMAIL);

	if (!TCert_Sup_IssuerName(self, in_attr, &buf, &len)) {
		return String_NewCS(SLIM_T(""));
	}

	return String_NewSS(buf, len);
}

TString
TCert_Sup_MakeSubjectNameString(TCert *self, slim_int in_attr)
{
	slim_char *buf;
	slim_int len;

	SLIM_ASSERT(in_attr == SLIM_CERT_NAME_C || in_attr == SLIM_CERT_NAME_S || in_attr == SLIM_CERT_NAME_L || in_attr == SLIM_CERT_NAME_ST ||
				in_attr == SLIM_CERT_NAME_O || in_attr == SLIM_CERT_NAME_OU || in_attr == SLIM_CERT_NAME_CN || in_attr == SLIM_CERT_NAME_EMAIL);

	if (!TCert_Sup_SubjectName(self, in_attr, &buf, &len)) {
		return String_NewCS(SLIM_T(""));
	}

	return String_NewSS(buf, len);
}

TString
TCert_Sup_MakeSerialNumberString(TCert *self, slim_int in_max_len)
{
	slim_int len;
	slim_int i;
	slim_char *s;
	TString str;
	TStringFormatCookie cookie;

	if (in_max_len < 0) {
		in_max_len = SLIM_INT_MAX;
	}

	len = TCert_PeekSerialNumber(self, &s);
	str = String_NewCS(SLIM_T(""));
	if (str == slim_nil) {
		SLIM_DP(("TCert_Sup_MakeSerialNumberString(): Out of memory."));
		return slim_nil;
	}

	TString_StartFormat(str, &cookie);
	len = SLIM_MIN(len, in_max_len);
	for (i = 0; i < len; i++) {
		if (!TString_FormatChar(str, &cookie, cHexTable[(s[i] >> 4) & 0x0f])) {
			goto error_exit;
		}
		if (!TString_FormatChar(str, &cookie, cHexTable[s[i] & 0x0f])) {
			goto error_exit;
		}
		if ((i + 1) != len) {
			if (!TString_FormatChar(str, &cookie, SLIM_C(':'))) {
				goto error_exit;
			}
		}
	}
	TString_EndFormat(str, &cookie);
	return str;

error_exit:
	SLIM_DP(("TCert_Sup_MakeSerialNumberString(): Failed to create string."));
	TString_EndFormat(str, &cookie);
	TString_Delete(str);
	return slim_nil;
}

TString
TCert_Sup_MakeValidityString(TCert *self, slim_bool in_start, slim_char *in_format)
{
	slim_time time;
	slim_date date;
	slim_char buf[128];
	TString str;
	TStringFormatCookie cookie;

	str = String_NewCS(SLIM_T(""));
	if (str == slim_nil) {
		SLIM_DP(("TCert_Sup_MakeValidityString(): Out of memory."));
		return slim_nil;
	}

	if (in_start) {
		TCert_PeekValidityStart(self, &time);
	} else {
		TCert_PeekValidityEnd(self, &time);
	}
	slim_time_utcdate(&time, &date);
	slim_time_format(buf, sizeof(buf), in_format, &date);

	TString_StartFormat(str, &cookie);
	if (!TString_FormatCS(str, &cookie, buf)) {
		goto error_exit;
	}
	TString_EndFormat(str, &cookie);
	return str;

error_exit:
	SLIM_DP(("TCert_Sup_MakeValidityString(): Failed to create string."));
	TString_EndFormat(str, &cookie);
	TString_Delete(str);
	return slim_nil;
}

slim_int
TCertList_Sup_CertListItems(TCertList self, slim_int in_type)
{
	slim_int i;
	slim_int length;
	slim_int count;

	length = TCertList_Length(self);
	count = 0;
	for (i = 0; i < length; i++) {
		if (!(TCertList_Flag(self, i) & SLIM_CERTLIST_FLAG_DELETED) && TCertList_CertType(self, i) == in_type) {
			count++;
		}
	}

	return count;
}

slim_int
TCertList_Sup_BeginDecodeCertListItemAt(TCertList self, slim_int in_idx, slim_int in_type, TCert **out_cert)
{
	slim_int idx;

	idx = TCertList_Sup_ItemIndexForType(self, in_idx, in_type);
	if (idx >= 0) {
		return TCertList_BeginDecode(self, idx, out_cert);
	}

	return SLIM_CERT_E_DECODE;
}

slim_int
TCertList_Sup_ItemIndexForType(TCertList self, slim_int in_idx, slim_int in_type)
{
	slim_int i;
	slim_int length;
	slim_int count;

	length = TCertList_Length(self);
	count = 0;
	for (i = 0; i < length; i++) {
		if (!(TCertList_Flag(self, i) & SLIM_CERTLIST_FLAG_DELETED) && TCertList_CertType(self, i) == in_type) {
			if (count == in_idx) {
				return i;
			}
			count++;
		}
	}
	return -1;
}

static slim_int
CertList_Sup_MakeBufferAndRead(slim_char *in_filename, slim_byte **out_content, slim_int *out_content_len)
{
	slim_int result;
	slim_int desc;
	slim_int len;
	slim_int remain;
	slim_int offset;
	slim_byte *content = slim_nil;
	slim_int content_len;

	desc = slimFileOpenPeer(in_filename, SLIM_STREAM_READ);
	if (desc == -1) {
		result = SLIM_E_NOTFOUND;
		goto error_exit;
	}
	content_len = 0;

	len = slimFileSeekPeer(desc,0,SLIM_SEEK_END);
	if(0 > len){
		slimFileClosePeer(desc);
		result = SLIM_FILEP_E_GENERIC;
		goto error_exit;

	}else{
		content_len += len;
	}
	
	slimFileClosePeer(desc);

	content = slim_memory_alloc(sizeof(slim_byte) * content_len);
	if (content == slim_nil) {
		result = SLIM_E_NOMEM;
		goto error_exit;
	}
	slim_memset(content, 0, content_len);

	desc = slimFileOpenPeer(in_filename, SLIM_STREAM_READ);
	if (desc == -1) {
		result = SLIM_E_NOTFOUND;
		goto error_exit;
	}

	remain = content_len;
	offset = 0;
	while ((len = slimFileReadPeer(desc, content + offset, remain)) != 0) {
		if (len == -1) {
			slimFileClosePeer(desc);
			result = SLIM_FILEP_E_READ;
			goto error_exit;
		}
		remain -= len;
		offset += len;
	}
	slimFileClosePeer(desc);

	if (out_content) {
		*out_content = content;
	}
	if (out_content_len) {
		*out_content_len = content_len;
	}
	return SLIM_E_OK;

error_exit:	
	if (content) {
		slim_memory_free(content);	
	}
	*out_content = slim_nil;
	*out_content_len = 0;
	
	return result;
}

#if defined(SLIM_CONFIG_USE_PKCS7) || defined(SLIM_CONFIG_USE_PKCS12)
static slim_int
TCertList_Sup_ImportPX(TCertList self, slim_int in_type, slim_char *in_filename, PKCS12MakePasswordProc in_pass_proc, PKCS12ConfirmProc in_confirm_proc, slim_opaque in_arg)
{
	TPxImportMgr *mgr;
	slim_int result;
	slim_byte *content;
	slim_int content_len;

	content = slim_nil;
	mgr = PxImportMgr_New(in_type);
	if (mgr == slim_nil) {
		result = SLIM_E_NOMEM;
		goto error_exit;
	}

	result = CertList_Sup_MakeBufferAndRead(in_filename, &content, &content_len);
	if (result != SLIM_E_OK) {
		goto error_exit;
	}

	if (!TPxImportMgr_Start(mgr, content, content_len)) {
		result = SLIM_E_GENERIC;
		goto error_exit;
	}
	TPxImportMgr_SetCertList(mgr, self);

	do {
		result = TPxImportMgr_Progress(mgr);
		switch (result) {
		case SLIM_PX_E_NEED_PASSWORD:
			if (in_pass_proc) {
				TString pass;
				slim_bool ok;
				slim_bool ret;

				ok = in_pass_proc(&pass, in_arg);
				if (ok) {
					ret = TPxImportMgr_SetPassword(mgr, TString_Lock(pass), TString_Length(pass));
					TString_Unlock(pass);
					TString_Delete(pass);
					if (!ret) {
						result = SLIM_E_GENERIC;
						goto error_exit;
					}
					result = SLIM_E_WOULDBLOCK;
				} else {
					result = SLIM_E_INVAL;
				}
			}
			break;
		case SLIM_PX_E_NEED_CONFIRM:
			if (in_confirm_proc) {
				TCertList list;
				slim_int verify_result;
				slim_bool ret;

				list = TPxImportMgr_ExtractedCertList(mgr);
				verify_result = TPxImportMgr_VerificationResults(mgr);
				ret = in_confirm_proc(list, verify_result, in_arg);
				TPxImportMgr_Confirm(mgr, ret);
				result = ret ? SLIM_E_WOULDBLOCK : SLIM_E_INVAL;
			}
			break;
		default:
			break;
		}
	} while (result == SLIM_E_WOULDBLOCK);
	TPxImportMgr_End(mgr);

	slim_memory_free(content);
	TPxImportMgr_Delete(mgr);
	return result;

error_exit:
	SLIM_DP(("Failed to import cert."));
	if (content) {
		slim_memory_free(content);
	}
	if (mgr) {
		TPxImportMgr_Delete(mgr);
	}
	return result;
}
#endif

slim_int
TCertList_Sup_ImportPKCS12(TCertList self, slim_char *in_filename, PKCS12MakePasswordProc in_pass_proc, PKCS12ConfirmProc in_confirm_proc, slim_opaque in_arg)
{
#if defined(SLIM_CONFIG_USE_PKCS7) || defined(SLIM_CONFIG_USE_PKCS12)
	return TCertList_Sup_ImportPX(self, SLIM_PX_IMPORTMGR_TYPE_P12, in_filename, in_pass_proc, in_confirm_proc, in_arg);
#else
	return SLIM_E_GENERIC;
#endif
}
