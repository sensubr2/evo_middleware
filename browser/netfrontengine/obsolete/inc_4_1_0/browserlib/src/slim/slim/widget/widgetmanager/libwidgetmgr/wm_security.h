/*
 * wm_security.h
 * Copyright (C) 2007 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined WM_SECURITY_H
#define WM_SECURITY_H

#include <slim/widget/widgetmanager/libwidgetmgr/wm.h>

SLIM_BEGIN_C_LINKAGE

/* **************** */
/*      define      */
/* **************** */

/* **************** */
/*      enum        */
/* **************** */

/* **************** */
/*      typedef     */
/* **************** */
typedef struct iTWMSecurity_ **TWMSecurity;
typedef struct iTWMVerifier_ **TWMVerifier;

/* **************** */
/*      struct      */
/* **************** */

/* ****************** */
/*      function      */
/* ****************** */
WM_API TWMSecurity WMSecurity_New(void);
WM_API void TWMSecurity_Delete(TWMSecurity self);
WM_API slim_int TWMSecurity_AddRootCert(TWMSecurity self, slim_int in_domain_id, TCertListImportInfo *in_domain_info, slim_int in_domain_info_size);
WM_API TWMVerifier WMVerifier_New(TWMSecurity in_security);
WM_API void TWMVerifier_Delete(TWMVerifier self);
WM_API slim_int TWMVerifier_SetCertList(TWMVerifier self, TCertList in_cert_list);
WM_API slim_int TWMVerifier_Certify(TWMVerifier self, slim_time *in_time);
WM_API slim_int TWMVerifier_SetSignature(TWMVerifier self, slim_byte *in_signature, slim_int in_signature_len);
WM_API slim_int TWMVerifier_SetPackage(TWMVerifier self, slim_vhandle in_jar, slim_int in_jar_size);
WM_API slim_int TWMVerifier_Verify(TWMVerifier self);
WM_API slim_int TWMVerifier_DomainID(TWMVerifier self);
WM_API slim_int TWMVerifier_EnableExpireCheck(TWMVerifier self, slim_bool in_enable);

SLIM_END_C_LINKAGE

#endif	/* !WM_SECURITY_H */
