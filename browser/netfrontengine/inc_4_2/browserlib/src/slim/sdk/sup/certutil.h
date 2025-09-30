/*
	certutil.h
	Copyright(c) 2004-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef CERTUTIL_H
#define CERTUTIL_H

SLIM_BEGIN_C_LINKAGE

typedef slim_bool (*PKCS12MakePasswordProc)(TString *out_pass, slim_opaque in_arg);
typedef slim_bool (*PKCS12ConfirmProc)(TCertList in_list, slim_int in_verify_result, slim_opaque in_arg);

slim_bool	TCert_Sup_IssuerName(TCert *self, slim_int in_attr, slim_char **out_buf, slim_int *out_len);
#define 	TCert_Sup_IssuerNameC(self, buf, len) TCert_Sup_IssuerName(self, SLIM_CERT_NAME_C, buf, len)
#define 	TCert_Sup_IssuerNameS(self, buf, len) TCert_Sup_IssuerName(self, SLIM_CERT_NAME_S, buf, len)
#define 	TCert_Sup_IssuerNameL(self, buf, len) TCert_Sup_IssuerName(self, SLIM_CERT_NAME_L, buf, len)
#define 	TCert_Sup_IssuerNameST(self, buf, len) TCert_Sup_IssuerName(self, SLIM_CERT_NAME_ST, buf, len)
#define 	TCert_Sup_IssuerNameO(self, buf, len) TCert_Sup_IssuerName(self, SLIM_CERT_NAME_O, buf, len)
#define 	TCert_Sup_IssuerNameOU(self, buf, len) TCert_Sup_IssuerName(self, SLIM_CERT_NAME_OU, buf, len)
#define 	TCert_Sup_IssuerNameCN(self, buf, len) TCert_Sup_IssuerName(self, SLIM_CERT_NAME_CN, buf, len)
#define 	TCert_Sup_IssuerNameEMAIL(self, buf, len) TCert_Sup_IssuerName(self, SLIM_CERT_NAME_EMAIL, buf, len)
slim_bool	TCert_Sup_SubjectName(TCert *self, slim_int in_attr, slim_char **out_buf, slim_int *out_len);
#define 	TCert_Sup_SubjectNameC(self, buf, len) TCert_Sup_SubjectName(self, SLIM_CERT_NAME_C, buf, len)
#define 	TCert_Sup_SubjectNameS(self, buf, len) TCert_Sup_SubjectName(self, SLIM_CERT_NAME_S, buf, len)
#define 	TCert_Sup_SubjectNameL(self, buf, len) TCert_Sup_SubjectName(self, SLIM_CERT_NAME_L, buf, len)
#define 	TCert_Sup_SubjectNameST(self, buf, len) TCert_Sup_SubjectName(self, SLIM_CERT_NAME_ST, buf, len)
#define 	TCert_Sup_SubjectNameO(self, buf, len) TCert_Sup_SubjectName(self, SLIM_CERT_NAME_O, buf, len)
#define 	TCert_Sup_SubjectNameOU(self, buf, len) TCert_Sup_SubjectName(self, SLIM_CERT_NAME_OU, buf, len)
#define 	TCert_Sup_SubjectNameCN(self, buf, len) TCert_Sup_SubjectName(self, SLIM_CERT_NAME_CN, buf, len)
#define 	TCert_Sup_SubjectNameEMAIL(self, buf, len) TCert_Sup_SubjectName(self, SLIM_CERT_NAME_EMAIL, buf, len)
TString		TCert_Sup_MakeIssuerNameString(TCert *self, slim_int in_attr);
#define		TCert_Sup_MakeIssuerNameStringC(self) TCert_Sup_MakeIssuerNameString(self, SLIM_CERT_NAME_C)
#define		TCert_Sup_MakeIssuerNameStringS(self) TCert_Sup_MakeIssuerNameString(self, SLIM_CERT_NAME_S)
#define		TCert_Sup_MakeIssuerNameStringL(self) TCert_Sup_MakeIssuerNameString(self, SLIM_CERT_NAME_L)
#define		TCert_Sup_MakeIssuerNameStringST(self) TCert_Sup_MakeIssuerNameString(self, SLIM_CERT_NAME_ST)
#define		TCert_Sup_MakeIssuerNameStringO(self) TCert_Sup_MakeIssuerNameString(self, SLIM_CERT_NAME_O)
#define		TCert_Sup_MakeIssuerNameStringOU(self) TCert_Sup_MakeIssuerNameString(self, SLIM_CERT_NAME_OU)
#define		TCert_Sup_MakeIssuerNameStringCN(self) TCert_Sup_MakeIssuerNameString(self, SLIM_CERT_NAME_CN)
#define		TCert_Sup_MakeIssuerNameStringEMAIL(self) TCert_Sup_MakeIssuerNameString(self, SLIM_CERT_NAME_EMAIL)
TString		TCert_Sup_MakeSubjectNameString(TCert *self, slim_int in_attr);
#define		TCert_Sup_MakeSubjectNameStringC(self) TCert_Sup_MakeSubjectNameString(self, SLIM_CERT_NAME_C)
#define		TCert_Sup_MakeSubjectNameStringS(self) TCert_Sup_MakeSubjectNameString(self, SLIM_CERT_NAME_S)
#define		TCert_Sup_MakeSubjectNameStringL(self) TCert_Sup_MakeSubjectNameString(self, SLIM_CERT_NAME_L)
#define		TCert_Sup_MakeSubjectNameStringST(self) TCert_Sup_MakeSubjectNameString(self, SLIM_CERT_NAME_ST)
#define		TCert_Sup_MakeSubjectNameStringO(self) TCert_Sup_MakeSubjectNameString(self, SLIM_CERT_NAME_O)
#define		TCert_Sup_MakeSubjectNameStringOU(self) TCert_Sup_MakeSubjectNameString(self, SLIM_CERT_NAME_OU)
#define		TCert_Sup_MakeSubjectNameStringCN(self) TCert_Sup_MakeSubjectNameString(self, SLIM_CERT_NAME_CN)
#define		TCert_Sup_MakeSubjectNameStringEMAIL(self) TCert_Sup_MakeSubjectNameString(self, SLIM_CERT_NAME_EMAIL)
TString		TCert_Sup_MakeSerialNumberString(TCert *self, slim_int in_max_len);
TString		TCert_Sup_MakeValidityString(TCert *self, slim_bool in_start, slim_char *in_format);
#define 	TCert_Sup_MakeValidityStartString(self, format) TCert_Sup_MakeValidityString(self, slim_true, format)
#define 	TCert_Sup_MakeValidityEndString(self, format) TCert_Sup_MakeValidityString(self, slim_false, format)
slim_int	TCertList_Sup_CertListItems(TCertList self, slim_int in_type);
slim_int	TCertList_Sup_BeginDecodeCertListItemAt(TCertList self, slim_int in_idx, slim_int in_type, TCert **out_cert);
#define		TCertList_Sup_EndDecodeCertListItem(self, cert) TCertList_EndDecode(self, cert)
slim_int	TCertList_Sup_ItemIndexForType(TCertList self, slim_int in_idx, slim_int in_type);
slim_int	TCertList_Sup_ImportPKCS12(TCertList self, slim_char *in_filename, PKCS12MakePasswordProc in_pass_proc, PKCS12ConfirmProc in_confirm_proc, slim_opaque in_arg);

SLIM_END_C_LINKAGE

#endif /* CERTUTIL_H */
