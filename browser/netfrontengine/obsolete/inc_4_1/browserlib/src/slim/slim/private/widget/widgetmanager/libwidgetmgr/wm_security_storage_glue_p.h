/*
 * wm_security_storage_glue_p.h
 * Copyright (C) 2007 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined WM_SECURITY_STORAGE_GLUE_P_H
#define WM_SECURITY_STORAGE_GLUE_P_H

WM_PROTECTED slim_int iTWMSecurityStorageGlue_ImportCert(iTWMSecurityStorageGlue *iself, TCertListImportInfo *in_cert_array, slim_int in_array_size, slim_int in_domain_id);
WM_PROTECTED TWMSecurityStorageGlue WMSecurityStorageGlue_Initialize();
WM_PROTECTED void TWMSecurityStorageGlue_Finalize(TWMSecurityStorageGlue self);


#endif	/* !WM_SECURITY_STORAGE_GLUE_P_H */
