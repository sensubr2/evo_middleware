/*
	wdgtpeer.h
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WDGTPEER_H
#define SLIM_WDGTPEER_H

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#include <slim/widget/bondisecuritymgr/bondisecuritymgr.h>
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

SLIM_BEGIN_C_LINKAGE

/*
 * Widget Peer Functions
 *
 * You have to implement the following peer functions if you don't define
 * SLIM_CONFIG_WIDGET_IMP_PEER_WITH_UCM or SLIM_CONFIG_WIDGET_IMP_PEER_WITH_EXTERNAL.
 */

enum {
	SLIM_WIDGET_FILE_PACKAGE = 0,
	SLIM_WIDGET_FILE_PREFERENCE,
	SLIM_WIDGET_FILES
};

enum {
	SLIM_WIDGET_PACKAGE_TYPE_W3C = 0,
	SLIM_WIDGET_PACKAGE_TYPE_TAR,
	SLIM_WIDGET_PACKAGE_TYPES
};

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetOpenPreferenceFilePeer(slim_opaque in_storage,
	slim_opaque in_content_id, slim_int in_flag, slim_opaque *out_file);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetGetPreferenceFileSizePeer(slim_opaque in_storage, slim_opaque in_file,
	slim_int *out_len);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetReadPreferenceFilePeer(slim_opaque in_storage, slim_opaque in_file,
	slim_byte *out_buf, slim_int in_len, slim_int *out_len);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetWritePreferenceFilePeer(slim_opaque in_storage, slim_opaque in_file,
	slim_byte *in_buf, slim_int in_len, slim_int *out_len);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API void slimWidgetClosePreferenceFilePeer(slim_opaque in_storage, slim_opaque in_file);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetContentOpenPeer(slim_opaque in_storage, slim_opaque in_content_id,
	slim_opaque *out_widget_handle);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API void slimWidgetContentClosePeer(slim_opaque in_storage, slim_opaque in_widget_handle);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetContentLoadPeer(slim_opaque in_storage, slim_opaque in_widget_handle);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetContentProtectionDomainPeer(slim_opaque in_storage,
	slim_opaque in_widget_handle, slim_int in_sig_type, slim_int *out_domain_id, slim_bool *out_trusted);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetContentEntryOpenPeer(slim_opaque in_storage,
	slim_opaque in_widget_handle, slim_opaque *out_entry_handle, slim_char *in_name,
	slim_int in_name_len);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetContentEntryReadPeer(slim_opaque in_storage,
	slim_opaque in_widget_handle, slim_opaque in_entry_handle, slim_byte *out_buf, slim_int in_len,
	slim_int *out_len);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API void slimWidgetContentEntryClosePeer(slim_opaque in_storage, slim_opaque in_widget_handle,
	slim_opaque in_entry_handle);

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
slim_int slimWidgetDistributorFileIDPeer(slim_opaque in_storage, slim_opaque in_widget_handle);
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
slim_bool slimWidgetPackageOpenPeer(slim_opaque in_storage, slim_opaque in_node_id, slim_opaque *out_package_handle);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
slim_int slimWidgetPackageReadPeer(slim_opaque in_storage, slim_opaque in_package_handle, slim_byte *out_buf, slim_int in_len);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
void slimWidgetPackageClosePeer(slim_opaque in_storage, slim_opaque in_package_handle);

#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */

/*
 * Widget Peer Implementation with UCM
 *
 * You can use the following functions to implement the widget peer functions.
 *
 * You don't need to implement the widget peer function if and only if you define
 * SLIM_CONFIG_WIDGET_IMP_PEER_WITH_UCM.
 */
#ifdef SLIM_CONFIG_WIDGET_USE_UCM

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @see  slimWidgetContentOpenPeer()
 *
 * @endif
 */
SLIM_API slim_int UCM_WidgetContentOpen(slim_opaque in_storage, slim_opaque in_content_id,
	slim_opaque *out_widget_handle);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @see  slimWidgetContentClosePeer()
 *
 * @endif
 */
SLIM_API void UCM_WidgetContentClose(slim_opaque in_storage, slim_opaque in_widget_handle);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @see  slimWidgetContentLoadPeer()
 *
 * @endif
 */
SLIM_API slim_int UCM_WidgetContentLoad(slim_opaque in_storage, slim_opaque in_widget_handle);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
* @see  slimWidgetProtectionDomainPeer()
 *
 * @endif
 */
SLIM_API slim_int UCM_WidgetContentProtectionDomain(slim_opaque in_storage,	slim_opaque in_widget_handle,
	slim_int in_sig_type, slim_int *out_domain_id, slim_bool *out_trusted);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @see  slimWidgetContentEntryOpenPeer()
 *
 * @endif
 */
SLIM_API slim_int UCM_WidgetContentEntryOpen(slim_opaque in_storage, slim_opaque in_widget_handle,
	slim_opaque *out_entry_handle, slim_char *in_name, slim_int in_name_len);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @see  slimWidgetContentEntryReadPeer()
 *
 * @endif
 */
SLIM_API slim_int UCM_WidgetContentEntryRead(slim_opaque in_storage, slim_opaque in_widget_handle,
	slim_opaque in_entry_handle, slim_byte *out_buf, slim_int in_len, slim_int *out_len);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @see  slimWidgetContentEntryClosePeer()
 *
 * @endif
 */
SLIM_API void UCM_WidgetContentEntryClose(slim_opaque in_storage, slim_opaque in_widget_handle,
	slim_opaque in_entry_handle);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int UCM_OpenPreferenceFile(slim_opaque in_storage, slim_opaque in_content_id,
	slim_int in_flag, slim_opaque *out_file);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int UCM_GetPreferenceFileSize(slim_opaque in_storage, slim_opaque in_file,
	slim_int *out_len);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int UCM_ReadPreferenceFile(slim_opaque in_storage, slim_opaque in_file,
	slim_byte *out_buf, slim_int in_len, slim_int *out_len);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int UCM_WritePreferenceFile(slim_opaque in_storage, slim_opaque in_file,
	slim_byte *in_buf, slim_int in_len, slim_int *out_len);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API void UCM_ClosePreferenceFile(slim_opaque in_storage, slim_opaque in_file,
	slim_bool in_rollback);

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_bool UCM_WidgetPackageOpen(slim_opaque in_storage, slim_opaque in_node_id,
					slim_opaque *out_package_handle);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int UCM_WidgetPackageRead(slim_opaque in_storage, slim_opaque in_package_handle,
					slim_byte *out_buf, slim_int in_len);


/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API void UCM_WidgetPackageClose(slim_opaque in_storage, slim_opaque in_package_handle);

#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
* @see  slimWidgetDistributorFileIDPeer()
 *
 * @endif
 */
slim_int UCM_WidgetContentDistributorFileID(slim_opaque in_storage, slim_opaque in_widget_handle);
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#endif /* SLIM_CONFIG_WIDGET_USE_UCM */

#ifdef SLIM_CONFIG_WIDGET_IMP_PEER_WITH_EXTERNAL

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetOpenFilePeer(slim_opaque in_storage, slim_opaque in_content_id,
	slim_int in_flag, slim_int in_file, slim_opaque *out_file);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API void slimWidgetCloseFilePeer(slim_opaque in_storage, slim_opaque in_file);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetGetProtectionDomainIDPeer(slim_opaque in_storage,
	slim_opaque in_content_id, slim_int *out_domain_id);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetGetPackageTypePeer(slim_opaque in_storage, slim_opaque in_content_id,
	slim_int *out_type);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetGetFileSizePeer(slim_opaque in_storage, slim_opaque in_file,
	slim_int *out_len);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetReadFilePeer(slim_opaque in_storage, slim_opaque in_file,
	slim_byte *out_buf, slim_int in_len, slim_int *out_len);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int slimWidgetSeekFilePeer(slim_opaque in_storage, slim_opaque in_file,
	slim_int in_offset, slim_int in_origin, slim_int *out_offset);

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_bool External_WidgetPackageOpen(slim_opaque in_storage, slim_opaque in_node_id, slim_opaque *out_package_handle);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API slim_int External_WidgetPackageRead(slim_opaque in_storage, slim_opaque in_package_handle, slim_byte *out_buf, slim_int in_len);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * @endif
 */
SLIM_API void External_WidgetPackageClose(slim_opaque in_storage, slim_opaque in_package_handle);

#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */
#endif /* SLIM_CONFIG_WIDGET_IMP_PEER_WITH_EXTERNAL */


enum {
	SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW = 0 ,
	SLIM_WIDGET_SECURITYPOLICY_PERMISSION_PROHIBIT
};


#ifdef SLIM_CONFIG_USE_BONDI_SECURITY

enum {
	SLIM_BONDI_SECURITYPOLICY_PERMIT = 0 ,
	SLIM_BONDI_SECURITYPOLICY_DENY
};

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * Create security execution instance
 *
 * @endif
 */
SLIM_API slim_opaque slimWidgetCreateSecurityExecutionPeer(slim_opaque in_manager, slim_opaque in_user_data);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * Delete security execution instance
 *
 * @endif
 */
SLIM_API void slimWidgetDeleteSecurityExecutionPeer(slim_opaque in_execution);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * Check security policy by JS Property
 *
 * @endif
 */
SLIM_API slim_int slimWidgetCheckSecurityPolicyByPropertyPeer(slim_opaque in_execution, slim_char *in_feature, 
												slim_opaque in_jscustom_manager, slim_pix in_property_pix,
												slim_opaque in_argv, slim_int in_argc, slim_int *out_result);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * Check security policy by net access
 *
 * @endif
 */
SLIM_API slim_int slimWidgetCheckSecurityPolicyByNetaccessPeer(slim_opaque in_execution,
	TURLString in_url, slim_int in_method, slim_char *in_conn, slim_int *out_result);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * Check security policy by sheme
 *
 * @endif
 */
SLIM_API slim_int slimWidgetCheckSecurityPolicyBySchemePeer(slim_opaque in_execution, slim_int *out_result);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * Display user setting data stored by security policy prompt
 *
 * @endif
 */
SLIM_API slim_int slimWidgetPromptCacheInfoPeer(slim_opaque in_execution, TBONDISecurityPromptCacheInfo **out_info,
										 slim_int *out_num);
/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * Clear user setting data stored by security policy prompt
 *
 * @endif
 */
SLIM_API void slimWidgetClearPromptDataPeer(slim_opaque in_execution);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * show prompt dialog for network access
 *
 * @endif
 */
void slimWidgetShowBONDIPromptPeer(slim_opaque in_manager, slim_opaque in_execution, TBONDISecurityPromptInfo *in_prompt_info);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * get prompt result
 *
 * @endif
 */
slim_int slimWidgetGetPromptResultPeer(slim_opaque in_execution);

/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * set prompt result
 *
 * @endif
 */
void slimWidgetSetPromptResultPeer(slim_opaque in_execution, slim_int in_prompt_result);


/**
 * @if SLIM_DOCUMENT_USE_HEAD
 *
 * Get CN of root certificate from Security Manager
 *
 * @endif
 */
slim_int slimWidgetSecurityRootCNPeer(slim_opaque in_security_mgr, slim_int in_domain_id, TString *out_str);

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

SLIM_END_C_LINKAGE

#endif /* SLIM_WDGTPEER_H */
