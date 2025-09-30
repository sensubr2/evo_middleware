/*
 * bondi_cert_storage.h
 * Copyright (C) 2009-2010 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#ifndef BONDI_CERTSTORAGE_H_PRIVATE
#define BONDI_CERTSTORAGE_H_PRIVATE

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY

SLIM_BEGIN_C_LINKAGE

#define BONDI_CERT_STORAGE_EXPIRED (slim_opaque)-2
#define BONDI_CERT_STORAGE_SELF_ISSUER (slim_opaque)-3
#define BONDI_CERT_STORAGE_ILLEGAL_STATE -4

#define TBONDICertStorage_Lock(h) ((iTBONDICertStorage *)slim_handle_lock((slim_handle)(h)))
#define TBONDICertStorage_Unlock(h) (slim_handle_unlock((slim_handle)(h)))
#define TBONDICertStorage_Locate(h) ((iTBONDICertStorage *)slim_handle_locate((slim_handle)(h)))
#define TBONDICertStorage_Unlocate(h) (slim_handle_unlocate((slim_handle)(h)))
#define TBONDIDERCert_Lock(h) ((iTBONDIDERCert *)slim_handle_lock((slim_handle)(h)))
#define TBONDIDERCert_Unlock(h) (slim_handle_unlock((slim_handle)(h)))
#define TBONDIDERCert_Locate(h) ((iTBONDIDERCert *)slim_handle_locate((slim_handle)(h)))
#define TBONDIDERCert_Unlocate(h) (slim_handle_unlocate((slim_handle)(h)))
#define TBONDIVerifier_Lock(h) ((iTBONDIVerifier *)slim_handle_lock((slim_handle)(h)))
#define TBONDIVerifier_Unlock(h) (slim_handle_unlock((slim_handle)(h)))
#define TBONDIVerifier_Locate(h) ((iTBONDIVerifier *)slim_handle_locate((slim_handle)(h)))
#define TBONDIVerifier_Unlocate(h) (slim_handle_unlocate((slim_handle)(h)))

struct iTBONDIDERCert_ {
	slim_handle fDERCert;
	slim_int fDERCertLen;
};
typedef struct iTBONDIDERCert_ iTBONDIDERCert;
typedef struct iTBONDIDERCErt_ **TBONDIDERCert;

struct iTBONDICertStorage_ {
	TCertDB fCertDB;
	TRomCertStore fRomStore;
	TMemCertStore fMemStore;
	TOpaqueArray fDERCertArray;
};
typedef struct iTBONDICertStorage_ iTBONDICertStorage;
typedef struct iTBONDICertStorage_ **TBONDICertStorage;

TBONDICertStorage BONDICertStorage_New();
void TBONDICertStorage_Delete(TBONDICertStorage self);
slim_int TBONDICertStorage_ImportCert(TBONDICertStorage self, TCertListImportInfo *in_info);
slim_int TBONDICertStorage_ImportCertForContents(TBONDICertStorage self, TCertListImportInfo *in_info);
slim_int TBONDICertStorage_GetDERCertNum(TBONDICertStorage self);
slim_int TBONDICertStorage_GetDERCert(TBONDICertStorage self, slim_int in_index, TBONDIDERCert *out_cert);

struct iTBONDIVerifier_ {
	TBONDICertStorage fCertStorage;
	TCertList fCertChain;
	slim_int fRootDsc;
	slim_bool fCheckExpire;
};
typedef struct iTBONDIVerifier_ iTBONDIVerifier;
typedef struct iTBONDIVerifier_ **TBONDIVerifier;

TBONDIVerifier BONDIVerifier_New(TBONDICertStorage in_security);
void TBONDIVerifier_Delete(TBONDIVerifier self);
slim_int TBONDIVerifier_SetCertList(TBONDIVerifier self, TCertList in_cert_list);
slim_int TBONDIVerifier_Certify(TBONDIVerifier self, slim_time *in_time);
slim_int TBONDIVerifier_EnableExpireCheck(TBONDIVerifier self, slim_bool in_enable);

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#endif /* BONDI_CERTSTORAGE_H_PRIVATE */
