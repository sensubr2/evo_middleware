/*
	nf_widget_peer.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_WIDGET

#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>

slim_int
widgetmgrCheckFeaturePeer(slim_opaque in_widget_class, slim_char *in_feature, slim_pix *out_pix)
{
#ifdef SLIM_CONFIG_USE_JS_CUSTOM
	TWidgetClass *widget_class;
	slim_int dir;
	TJSCustomManagerTraverse trav;
	TJSCustomProperty *property;
	slim_pix pix, root_pix;
	slim_bool ok, ignore_featuretag;

	widget_class = (TWidgetClass *)in_widget_class;
	root_pix = widget_class->fJSCustomClass.fJSCustomManager.fCustomObjRoot;
	pix = slim_pix_nil;
	ignore_featuretag = slim_false;

	TJSCustomManagerTraverse_Initialize(&trav, root_pix, SLIM_DOWN);

	ok = slim_false;
	while (!ok) {
		TJSCustomManagerTraverse_Next(&trav, &widget_class->fJSCustomClass.fJSCustomManager, &pix, &dir);
		if (TJSCustomManagerTraverse_Visited(&trav, root_pix, SLIM_UP)) {
			break;
		}
		if (dir != SLIM_DOWN) {
			continue;
		}
		property = TJSCustomManager_LockItem(&widget_class->fJSCustomClass.fJSCustomManager, pix);
		switch (property->uCommon.fType) {
		case SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT:
		case SLIM_JSCUSTOMPROPERTY_TYPE_METHOD:
		case SLIM_JSCUSTOMPROPERTY_TYPE_ATTRIBUTE:
			if (property->uCommon.fFeature != slim_nil) {
				ok = TFixedString_EqualCS(property->uCommon.fFeature, in_feature);
				ignore_featuretag = property->uCommon.fFlag & SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
			}
			break;
		default:
			break;
		}
		TJSCustomManager_UnlockItem(&widget_class->fJSCustomClass.fJSCustomManager, pix);
	}

	if (!ok) {
		return SLIM_E_NOTFOUND;
	}
	if (ignore_featuretag) {
		*out_pix = slim_pix_nil;
	} else {
		*out_pix = pix;
	}
	return SLIM_E_OK;
#else /* SLIM_CONFIG_USE_JSCUSTOM */
	return SLIM_E_OK;
#endif /* SLIM_CONFIG_USE_JSCUSTOM */
}

#ifdef SLIM_CONFIG_WIDGET_IMP_PEER_WITH_UCM

SLIM_API slim_int
slimWidgetOpenPreferenceFilePeer(slim_opaque in_storage, slim_opaque in_content_id,
	slim_int in_flag, slim_opaque *out_file)
{
	return UCM_OpenPreferenceFile(in_storage, in_content_id, in_flag, out_file);
}

SLIM_API slim_int
slimWidgetGetPreferenceFileSizePeer(slim_opaque in_storage, slim_opaque in_file, slim_int *out_len)
{
	return UCM_GetPreferenceFileSize(in_storage, in_file, out_len);
}

SLIM_API slim_int
slimWidgetReadPreferenceFilePeer(slim_opaque in_storage, slim_opaque in_file, slim_byte *out_buf,
	slim_int in_len, slim_int *out_len)
{
	return UCM_ReadPreferenceFile(in_storage, in_file, out_buf, in_len, out_len);
}

SLIM_API slim_int
slimWidgetWritePreferenceFilePeer(slim_opaque in_storage, slim_opaque in_file, slim_byte *in_buf,
	slim_int in_len, slim_int *out_len)
{
	return UCM_WritePreferenceFile(in_storage, in_file, in_buf, in_len, out_len);
}

SLIM_API void
slimWidgetClosePreferenceFilePeer(slim_opaque in_storage, slim_opaque in_file)
{
	UCM_ClosePreferenceFile(in_storage, in_file, slim_false);
}

slim_int
slimWidgetContentOpenPeer(slim_opaque in_userdata, slim_opaque in_content_id,
	slim_opaque *out_widget_handle)
{
	return UCM_WidgetContentOpen(in_userdata, in_content_id, out_widget_handle);
}

void
slimWidgetContentClosePeer(slim_opaque in_userdata, slim_opaque in_widget_handle)
{
	UCM_WidgetContentClose(in_userdata, in_widget_handle);
}

slim_int
slimWidgetContentLoadPeer(slim_opaque in_userdata, slim_opaque in_widget_handle)
{
	return UCM_WidgetContentLoad(in_userdata, in_widget_handle);
}

slim_int
slimWidgetContentProtectionDomainPeer(slim_opaque in_userdata, slim_opaque in_widget_handle,
	slim_int in_sig_type, slim_int *out_domain_id, slim_bool *out_trusted)
{
	return UCM_WidgetContentProtectionDomain(in_userdata, in_widget_handle, in_sig_type, out_domain_id,
		out_trusted);
}

slim_int
slimWidgetContentEntryOpenPeer(slim_opaque in_userdata, slim_opaque in_widget_handle,
	slim_opaque *out_entry_handle, slim_char *in_name, slim_int in_name_len)
{
	return UCM_WidgetContentEntryOpen(in_userdata, in_widget_handle, out_entry_handle, in_name,
		in_name_len);
}

slim_int
slimWidgetContentEntryReadPeer(slim_opaque in_userdata, slim_opaque in_widget_handle,
	slim_opaque in_entry_handle, slim_byte *out_buf, slim_int in_len, slim_int *out_len)
{
	return UCM_WidgetContentEntryRead(in_userdata, in_widget_handle, in_entry_handle, out_buf,
		in_len, out_len);
}

void
slimWidgetContentEntryClosePeer(slim_opaque in_userdata, slim_opaque in_widget_handle,
	slim_opaque in_entry_handle)
{
	UCM_WidgetContentEntryClose(in_userdata, in_widget_handle, in_entry_handle);
}

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE

slim_bool
slimWidgetPackageOpenPeer(slim_opaque in_storage, slim_opaque in_node_id, slim_opaque *out_package_handle)
{
	return UCM_WidgetPackageOpen(in_storage, in_node_id, out_package_handle);
}

slim_int
slimWidgetPackageReadPeer(slim_opaque in_storage, slim_opaque in_package_handle, slim_byte *out_buf, slim_int in_len)
{
	return UCM_WidgetPackageRead(in_storage, in_package_handle, out_buf, in_len);
}

void
slimWidgetPackageClosePeer(slim_opaque in_storage, slim_opaque in_package_handle)
{
	UCM_WidgetPackageClose(in_storage, in_package_handle);
}

#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
slim_int
slimWidgetDistributorFileIDPeer(slim_opaque in_storage, slim_opaque in_widget_handle)
{
	return UCM_WidgetContentDistributorFileID(in_storage, in_widget_handle);
}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#endif /* SLIM_CONFIG_WIDGET_IMP_PEER_WITH_UCM */

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_WIDGET */
