/*
 * wm_security_storage_glue.c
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

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

static slim_bool
iTWMSecurityStorageGlue_InitializeDB(iTWMSecurityStorageGlue *iself)
{
	TCertDB *db = &iself->fCertDB;

	if (!TRomCertStore_Initialize(&iself->fRomStore, SLIM_SSL_ROMSTORE_LIMIT_RECORDS)) {
		return slim_false;
	}
	if (!TMemCertStore_Initialize(&iself->fMemStore, SLIM_SSL_MEMSTORE_LIMIT_RECORDS)) {
		TRomCertStore_Finalize(&iself->fRomStore);
		return slim_false;
	}
	TCertDB_Initialize(db);
	TCertDB_RegisterStore(db, SLIM_CERT_STORE_TYPE_ROM, &iself->fRomStore.fBase);
	TCertDB_RegisterStore(db, SLIM_CERT_STORE_TYPE_MEM, &iself->fMemStore.fBase);
	return slim_true;
}


static void
iTWMSecurityStorageGlue_FinalizeDB(iTWMSecurityStorageGlue *iself)
{
	TCertDB_Finalize(&iself->fCertDB);
	TMemCertStore_Finalize(&iself->fMemStore);
	TRomCertStore_Finalize(&iself->fRomStore);
}

WM_PROTECTED slim_int
iTWMSecurityStorageGlue_ImportCert(iTWMSecurityStorageGlue *iself, TCertListImportInfo *in_cert_array, slim_int in_array_size, slim_int in_domain_id)
{
	TCertDBManager certMgr;
	slim_int i, ret, len;
	TWMCertInfo *cert_info;

	SLIM_ASSERT( slim_nil != iself );
	SLIM_ASSERT( in_cert_array );
	SLIM_ASSERT( 0 < in_array_size );
	
	len = TOpaqueArray_Length(&iself->fCertArray);
	for (i = 0;i < len;i++) {
		cert_info = (TWMCertInfo *)TOpaqueArray_GetItem(&iself->fCertArray, i);
		if (cert_info->fDomainID == in_domain_id) {
			return SLIM_E_INVAL;
		}
	}
	
	TCertDBManager_Initialize(&certMgr, &iself->fCertDB);
	
	ret = TCertDBManager_OpenDB(&certMgr, SLIM_CERTSTORE_OPENMODE_RW);
	if (ret != SLIM_E_OK) {
		SLIM_ASSERT(ret == SLIM_E_NOMEM);
		TCertDBManager_Finalize(&certMgr);
		return SLIM_E_NOMEM;
	}
	
	cert_info = (TWMCertInfo *)wm_memory_alloc(sizeof(TWMCertInfo));
	if (cert_info == slim_nil) {
		TCertDBManager_CloseDB(&certMgr);
		TCertDBManager_Finalize(&certMgr);
		return SLIM_E_NOMEM;
	}
	
	cert_info->fCertList = slim_nil;
	
	ret = TCertDBManager_MakeCertList(&certMgr, SLIM_CERT_TYPEFLAG_NONE, slim_true, &cert_info->fCertList);
	if (ret != SLIM_E_OK) {
		SLIM_ASSERT(ret == SLIM_E_NOMEM);
		wm_memory_free(cert_info);
		TCertDBManager_CloseDB(&certMgr);
		TCertDBManager_Finalize(&certMgr);
		return SLIM_E_NOMEM;
	}
	for (i = 0; i < in_array_size; i++) {
		ret = TCertList_ImportCert(cert_info->fCertList, &in_cert_array[i], slim_false);
		if (ret < 0) {
			if (ret == SLIM_CERTLIST_E_NOMEM) {
				ret = SLIM_E_NOMEM;
			} else if (ret == SLIM_CERTLIST_E_FULL) {
				ret = SLIM_WM_E_CERT_FULL;
			} else {
				ret = SLIM_E_INVAL;
			}
			break;
		}
	}
	if (i == in_array_size) {
		cert_info->fDomainID = in_domain_id;
		ret = TOpaqueArray_Append(&iself->fCertArray, (slim_opaque)cert_info);
		if (ret == -1) {
			ret = SLIM_E_NOMEM;
		} else {
			ret = SLIM_E_OK;
		}
	}
	if (ret != SLIM_E_OK) {
		TCertList_Delete(cert_info->fCertList);
		wm_memory_free(cert_info);
	}
	TCertDBManager_CloseDB(&certMgr);
	TCertDBManager_Finalize(&certMgr);
	return ret;
}

WM_PROTECTED TWMSecurityStorageGlue
WMSecurityStorageGlue_Initialize()
{
	iTWMSecurityStorageGlue *iself;
	TWMSecurityStorageGlue self;

	self = WMSecurityStorageGlue_New();
	if (slim_nil == self) {
		return slim_nil;
	}

	iself = TWMSecurityStorageGlue_Lock(self);
	if (!TOpaqueArray_Initialize(&iself->fCertArray)) {
		goto bailout_array;
	}
	if (!iTWMSecurityStorageGlue_InitializeDB(iself)) {
		goto bailout_db;
	}
	TWMSecurityStorageGlue_Unlock(self);
	return self;

 bailout_db:
	TOpaqueArray_Finalize(&iself->fCertArray);
 bailout_array:
	TWMSecurityStorageGlue_Unlock(self);
	TWMSecurityStorageGlue_Free(self);
	return slim_nil;

}

WM_PROTECTED void
TWMSecurityStorageGlue_Finalize(TWMSecurityStorageGlue self)
{
	slim_int i, len;
	TWMCertInfo *cert_info;
	iTWMSecurityStorageGlue *iself;

	SLIM_ASSERT( slim_nil != self );

	iself = TWMSecurityStorageGlue_Lock(self);
	len = TOpaqueArray_Length(&iself->fCertArray);
	for (i = len-1; 0 <= i; i--) {
		cert_info = (TWMCertInfo *)TOpaqueArray_GetItem(&iself->fCertArray, i);
		if (slim_nil != cert_info) {
			TCertList_Delete(cert_info->fCertList);
			wm_memory_free(cert_info);
		}
		TOpaqueArray_RemoveLast(&iself->fCertArray);
	}
	TOpaqueArray_Finalize(&iself->fCertArray);
	iTWMSecurityStorageGlue_FinalizeDB(iself);
	TWMSecurityStorageGlue_Unlock(self);
	TWMSecurityStorageGlue_Free(self);
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

/*
  Local Variables:
  mode: c
  tab-width: 4
  c-basic-offset: 4
  indent-tabs-mode: t
  End:
*/
