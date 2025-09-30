/*
 * wm_security_p.h
 * Copyright (C) 2007 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined WM_SECURITY_P_H
#define WM_SECURITY_P_H

#include <slim/widget/widgetmanager/libwidgetmgr/wm_security.h>

SLIM_BEGIN_C_LINKAGE

/* **************** */
/*      define      */
/* **************** */
#define TWMSecurity_Lock(h) ((iTWMSecurity *)wm_handle_lock((slim_handle)(h)))
#define TWMSecurity_Unlock(h) (wm_handle_unlock((slim_handle)(h)))
#define TWMSecurity_Locate(h) ((iTWMSecurity *)wm_handle_locate((slim_handle)(h)))
#define TWMSecurity_Unlocate(h) (wm_handle_unlocate((slim_handle)(h)))
#define TWMVerifier_Lock(h) ((iTWMVerifier *)wm_handle_lock((slim_handle)(h)))
#define TWMVerifier_Unlock(h) (wm_handle_unlock((slim_handle)(h)))
#define TWMVerifier_Locate(h) ((iTWMVerifier *)wm_handle_locate((slim_handle)(h)))
#define TWMVerifier_Unlocate(h) (wm_handle_unlocate((slim_handle)(h)))

#define WMSecurityStorageGlue_New() ((TWMSecurityStorageGlue)(wm_handle_alloc(sizeof(iTWMSecurityStorageGlue))))
#define TWMSecurityStorageGlue_Free(h) (wm_handle_free((slim_handle)(h)))
#define TWMSecurityStorageGlue_Lock(h) ((iTWMSecurityStorageGlue *)wm_handle_lock((slim_handle)(h)))
#define TWMSecurityStorageGlue_Unlock(h) (wm_handle_unlock((slim_handle)(h)))

#define WMCERTPTH_GLUE_SELF_ISSUER ((TWMSecurityGlueRootCert)-2)
#define WMCERTPTH_GLUE_CERT_EXPIRED ((TWMSecurityGlueRootCert)-3)

/* **************** */
/*      enum        */
/* **************** */

/* **************** */
/*      typedef     */
/* **************** */
typedef slim_opaque TWMCertPathGlue;
typedef slim_opaque TWMSecurityGlueRootCert;

/* **************** */
/*      struct      */
/* **************** */
struct TWMCertInfo_ {
	TCertList fCertList;
	slim_int fDomainID;
};
typedef struct TWMCertInfo_ TWMCertInfo;

struct iTWMSecurityStorageGlue_ {
	TCertDB       fCertDB;
	TRomCertStore fRomStore;
	TMemCertStore fMemStore;
	TOpaqueArray  fCertArray;
};
typedef struct iTWMSecurityStorageGlue_ iTWMSecurityStorageGlue;

typedef iTWMSecurityStorageGlue **TWMSecurityStorageGlue;

typedef struct TWMRootCertInfo_ TWMRootCertInfo;

struct iTWMSecurity_ {
	TWMSecurityStorageGlue fSecurity;
};
typedef struct iTWMSecurity_ iTWMSecurity;

struct iTWMVerifier_ {
	TWMSecurity fSecurity;
	TCertList fCertChain;
	slim_int fRootDsc;
	slim_byte *fSignature;
	slim_int fSignatureLen;
	slim_vhandle fPackage;
	slim_int fPackageLen;
	slim_bool fCheckExpire;
};
typedef struct iTWMVerifier_ iTWMVerifier;

/* ****************** */
/*      function      */
/* ****************** */

SLIM_END_C_LINKAGE

#endif	/* !WM_SECURITY_P_H */
