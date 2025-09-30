/*
	wm_peer_security.h
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef WM_PEER_SECURITY
#define WM_PEER_SECURITY

SLIM_BEGIN_C_LINKAGE

enum {
	WIDGETMGR_SECURITY_STORE_TYPE_ROM = 0,
	WIDGETMGR_SECURITY_STORE_TYPE_MEM,
	WIDGETMGR_SECURITY_STORE_TYPES
};

enum {
	WIDGETMGR_SECURITY_CERT_TYPE_ROOT = 0,
	WIDGETMGR_SECURITY_CERT_TYPE_CA,
	WIDGETMGR_SECURITY_CERT_TYPE_SERVER,
	WIDGETMGR_SECURITY_CERT_TYPE_CLIENT,
	WIDGETMGR_SECURITY_CERT_TYPE_CRL,
	WIDGETMGR_SECURITY_CERT_TYPES
};

struct TWMCertListImportInfo_{
	slim_int fStoreType;	/* Type of certificate store to record */
	slim_int fCertType;		/* Certificate Type */
	slim_char *fName;		/* Internal name assigned to certificate */
	slim_byte *fDERCert;	/* Binary data of DER-encoded certificate */
	slim_int fDERCertLen;
};
typedef struct TWMCertListImportInfo_ TWMCertListImportInfo;

slim_int widgetmgrGetWidgetCertNumPeer(slim_opaque in_userdata);
slim_int widgetmgrGetWidgetCertPeer(TWMCertListImportInfo *out_cert, slim_int in_domain_id, slim_opaque in_userdata);
void widgetmgrFreeWidgetCertPeer(TWMCertListImportInfo *in_cert, slim_int in_domain_id, slim_opaque in_userdata);

slim_int widgetmgrGetSSLCertPeer(TWMCertListImportInfo *out_cert, slim_int in_cid);
void widgetmgrFreeSSLCertPeer(TWMCertListImportInfo *in_cert, slim_int in_cid);

slim_int widgetmgrCheckFeaturePeer(slim_opaque in_widget_class, slim_char *in_feature, slim_pix *out_pix);

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY

enum {
	WIDGETMGR_SECURITYPOLICY_PERMIT = 0,
	WIDGETMGR_SECURITYPOLICY_DENY
};

/**
 * Create security execution instance
 */
SLIM_API slim_opaque widgetmgrCreateSecurityExecutionPeer(slim_opaque in_manager, slim_opaque in_user_data);

/**
 * Delete security execution instance
 */
SLIM_API void widgetmgrDeleteSecurityExecutionPeer(slim_opaque in_execution);

/**
 * Check security policy
 */
SLIM_API slim_int widgetmgrCheckSecurityPolicyPeer(slim_opaque in_widget_class, slim_opaque in_execution,
									slim_char *in_feature, slim_pix in_property_pix, slim_int *out_result);

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

SLIM_END_C_LINKAGE

#endif
