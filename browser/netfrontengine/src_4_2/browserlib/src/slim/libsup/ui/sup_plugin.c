/*
	sup_plugin.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/private/token/htat.h>
#include <slim/private/token/hten.h>
#include <slim/libwww.h>
/* Use Sup Handler */
#include <slim/sup/supplug.h>

SLIM_PRIVATE SLIM_ROM slim_char simple_type[] = "application/x-not-support";
SLIM_PRIVATE slim_int gFlag = 0;

SLIM_PRIVATE slim_int
Sup_EnablePluginFocus(THTMLAttrBuilder *in_attr, THTMLElementInfo *in_info, slim_pix in_pix)
{
	slim_int ix = 0;

	ix = THTMLAttrBuilder_Items(in_attr);
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
	if (in_info->fBase.fID == SLIM_TKID_HTEL_embed || in_info->fBase.fID == SLIM_TKID_HTEL_object) {
#else /* SLIM_CONFIG_CEA_2014_A_EXTENSION */
	if (in_info->fBase.fID == SLIM_TKID_HTEL_embed) {
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */
		if (THTMLAttrBuilder_FindItemByTKID(in_attr, SLIM_TKID_HTAT_tabbable, slim_nil, slim_nil) < 0) {
			if (THTMLAttrBuilder_AddItemByTKID(in_attr, SLIM_TKID_HTAT_tabbable, slim_nil, 0) >= 0) {
				ix++;
			}
		}
	}
	return ix;
}

SLIM_PRIVATE slim_int
Sup_ReplaceUnsupported(THTMLAttrBuilder *in_attr,
					   THTMLElementInfo *in_info, 
					   slim_pix in_pix)
{
	TBrowser *browser;
	TNSPlugin *nsplugin;
	TTempHTMLAttrItem *item;
	slim_split_ss mimetype;
	slim_int ix;
	TTextHTMLParser *parser;

	if (in_info->fBase.fID == SLIM_TKID_HTEL_embed) {
		ix = THTMLAttrBuilder_FindItemByTKID(in_attr, SLIM_TKID_HTAT_type, 
											 &mimetype.s, &mimetype.len);
		if (ix >= 0) {
			parser = (TTextHTMLParser*)(in_attr->fUserData);
			browser = TContentParser_Browser(&parser->fBase);
			nsplugin = &browser->fNSPlugin;
			
/*kohi			if (TNSPlugin_FindClass(nsplugin, &mimetype, slim_nil, slim_nil) ==*/
				if (TNSPlugin_FindClass(nsplugin, &mimetype, slim_nil,slim_nil, slim_nil) ==
				slim_pix_nil) {
				item = THTMLAttrBuilder_LocateItem(in_attr, ix);
				item->fVal.s = (slim_char*)simple_type;
				item->fVal.len = sizeof(simple_type) - 1;
				THTMLAttrBuilder_UnlocateItem(in_attr, ix);
			}
		}
	}
	return THTMLAttrBuilder_Items(in_attr);
}


SLIM_PRIVATE slim_int
Sup_ReviseAttrs(THTMLAttrBuilder *in_attr, THTMLElementInfo *in_info, slim_pix in_pix)
{
	slim_int ix  = 0;
	slim_int ix2 = 0;

	if (gFlag & SUP_FOCUS_PLUGIN) {
		ix  = Sup_EnablePluginFocus(in_attr, in_info, in_pix);
	}
	if (gFlag & SUP_UNSUPPORTED_PLUGIN) {
		ix2 = Sup_ReplaceUnsupported(in_attr, in_info, in_pix);
	}
	return SLIM_MAX(ix, ix2); 
}

/* API */
void
TBrowser_Sup_EnablePluginFocus(TBrowser *self)
{
	gFlag |= SUP_FOCUS_PLUGIN;
	self->fPageDepotClass.fFlag |= SLIM_DEPOT_ENABLE_PLUGIN_TABBABLE;
	self->fTextHTMLParserClass.fAttrBuilderClass.fReviseAttrs = &Sup_ReviseAttrs;
}

void
TBrowser_Sup_EnableUnsupportedPluginNotification(TBrowser *self)
{
	gFlag |= SUP_UNSUPPORTED_PLUGIN;
	self->fTextHTMLParserClass.fAttrBuilderClass.fReviseAttrs = &Sup_ReviseAttrs;
}
