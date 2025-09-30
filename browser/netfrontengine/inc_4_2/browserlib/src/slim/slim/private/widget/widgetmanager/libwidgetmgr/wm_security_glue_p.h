/*
 * wm_security_glue_p.h
 * Copyright (C) 2007 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined WM_SECURITY_GLUE_P_H
#define WM_SECURITY_GLUE_P_H

WM_PROTECTED TWMCertPathGlue WMCertPathGlue_NewCertPath(TCertDB *in_db);
WM_PROTECTED void TWMCertPathGlue_DeleteCertPath(TWMCertPathGlue self);
WM_PROTECTED void TWMCertPathGlue_RegistCertPath(TWMCertPathGlue self, TCertList in_cert);
WM_PROTECTED slim_bool TWMCertPathGlue_VerifyCertPathWithTime(TWMCertPathGlue self, TWMSecurityGlueRootCert *out_root_dsc, slim_time *in_time, slim_bool in_chk_expire);
WM_PROTECTED slim_int TWMCertPathGlue_VerifyPackage(TWMCertPathGlue self, slim_char *in_jar, slim_int in_jar_size, slim_char *in_sign, slim_int in_sign_len);

#endif	/* !WM_SECURITY_GLUE_P_H */
