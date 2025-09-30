/*
	nsplugin.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_NSPLUGIN_H_PRIVATE
#define SLIM_WWW_NSPLUGIN_H_PRIVATE

#include <slim/www/aws.h>
#ifdef SLIM_CONFIG_USE_MEDIA
#include <slim/www/miglue.h>
#endif /* SLIM_CONFIG_USE_MEDIA */

SLIM_BEGIN_C_LINKAGE

#define TNSPlugin_TreeInitialize(self) (TTree_Initialize(&(self)->fTree.fBase))
#define TNSPlugin_TreeFinalize(self) (TTree_Finalize(&(self)->fTree.fBase))
#define TNSPlugin_MakeEmpty(self) (TTree_MakeEmpty(&(self)->fTree.fBase))
#define TNSPlugin_Root(self) (TTree_Root(&(self)->fTree.fBase))
#define TNSPlugin_Items(self) (TTree_Items(&(self)->fTree.fBase))
#define TNSPlugin_SetRoot(self,pix) (TTree_SetRoot(&(self)->fTree.fBase,(pix)))
#define TNSPlugin_ParentItem(self,pix) (TTree_Parent(&(self)->fTree.fBase,(pix)))
#define TNSPlugin_FirstChild(self,pix) (TTree_FirstChild(&(self)->fTree.fBase,(pix)))
#define TNSPlugin_LastChild(self,pix) (TTree_LastChild(&(self)->fTree.fBase,(pix)))
#define TNSPlugin_NextItem(self,pix) (TTree_Next(&(self)->fTree.fBase,(pix)))
#define TNSPlugin_PrevItem(self,pix) (TTree_Prev(&(self)->fTree.fBase,(pix)))
#define TNSPlugin_NewItem(self,size) (TTree_ZeroNewItem(&(self)->fTree.fBase,(size)))
#define TNSPlugin_ZeroNewItem(self,size) (TTree_ZeroNewItem(&(self)->fTree.fBase,(size)))
#define TNSPlugin_RemoveItem(self,pix) (TTree_Remove(&(self)->fTree.fBase,(pix)))
#define TNSPlugin_LockItem(self,pix) (TTree_LockItem(&(self)->fTree.fBase,(pix)))
#define TNSPlugin_UnlockItem(self,pix) (TTree_UnlockItem(&(self)->fTree.fBase,(pix)))
#define TNSPlugin_LocateItem(self,pix) (TTree_LocateItem(&(self)->fTree.fBase,(pix)))
#define TNSPlugin_UnlocateItem(self,pix) (TTree_UnlocateItem(&(self)->fTree.fBase,(pix)))
#define TNSPlugin_ChainChildLast(self,parent,pix) (TTree_ChainChildLast(&(self)->fTree.fBase,(parent),(pix)))
#define TNSPlugin_UnchainItem(self, pix) (TTree_Unchain(&(self)->fTree.fBase,(pix)))
#define TNSPlugin_GetItem(self,pix,buf,sz) (TTree_GetItem(&(self)->fTree.fBase,(pix),(buf),(sz)))
#define TNSPlugin_SetItem(self,pix,buf,sz) (TTree_SetItem(&(self)->fTree.fBase,(pix),(buf),(sz)))

/* internal function */

#define TNSPlugin_UncertainClass(self) (TNSPlugin_FirstChild((self), TNSPlugin_Root(self)))
#define TNSPlugin_FirstClass(self) (TNSPlugin_FirstChild((self), TNSPlugin_Root(self)))
#define TNSPlugin_IsUncertainClass(self, pix) (TNSPlugin_ParentItem(self, pix) == TNSPlugin_UncertainClass(self))
slim_pix TNSPlugin_FirstCertainClass(TNSPlugin *self);

/* api */

#define SLIM_NSPLUGIN_FLAG_NF3_WINDOW			0x00000001
#define SLIM_NSPLUGIN_FLAG_NETSCAPE_WINDOW		0x00000002
#define SLIM_NSPLUGIN_FLAG_NDCOBJECT_DELETED	0x00000004
#define SLIM_NSPLUGIN_FLAG_POST_START			0x00000008
#define SLIM_NSPLUGIN_FLAG_PERMIT_START			0x00000010
#define SLIM_NSPLUGIN_FLAG_INHIBIT_START		0x00000020
#define SLIM_NSPLUGIN_FLAG_CONSUME_STREAM		0x00000040
#define SLIM_NSPLUGIN_FLAG_IOSLEEP				0x00000080
#define SLIM_NSPLUGIN_FLAG_CURSOR_DIRTY			0x00000100
#define SLIM_NSPLUGIN_FLAG_STARTED				0x00000200	/* set before newp is called */
#define SLIM_NSPLUGIN_FLAG_DORMANT				0x00000400	/* set after destroy is called */
#define SLIM_NSPLUGIN_FLAG_WINDOWLESS			0x00000800

#ifdef SLIM_CONFIG_USE_NSPLUGIN
/* plugin class class */
slim_bool NSPlugin_Initialize(TNSPlugin *self, TBrowser *in_browser);
void NSPlugin_SetFuncTables(TNSPlugin *self);
void NSPlugin_Finalize(TNSPlugin *self);
slim_bool NSPlugin_SetUserAgent(TNSPlugin *self, slim_char *in_user_agent);

/* register class  */
/* Ugh!: bad place. application ? */
slim_bool TNSPlugin_RegisterSimpleClass(TNSPlugin *self);
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
slim_bool TNSPlugin_RegisterAVControlControlClass(TNSPlugin *self);
slim_bool TNSPlugin_RegisterNSClass(TNSPlugin *self);
#endif /*SLIM_CONFIG_CEA_2014_A_EXTENSION*/
/*#ifdef SLIM_CONFIG_WEB_MODE_IPLAYER*/
slim_bool TNSPlugin_RegistermpClass(TNSPlugin *self);
/*#endif*/

slim_pix TNSPlugin_FindClass(TNSPlugin *self, slim_split_ss *in_type, slim_split_ss *in_classid, slim_split_ss *in_src, slim_pix *out_type_pix);
void TNSPlugin_DeleteInstanceX(TNSPlugin *self, slim_pix in_pix);
void TNSPlugin_DeleteFile(TNSPlugin *self, slim_char *in_filename);

/* plugin instance */
slim_int TNSPlugin_StartInstance(TNSPlugin *self, slim_pix in_class_pix, slim_pix in_type_pix, TString in_classid, slim_pix in_instance_pix);
slim_int TNSPlugin_NewInstance(TNSPlugin *self, TBrowserPane *in_browser_pane, slim_pix in_page_embed_pix, TPageEmbedInfo *in_info, slim_pix *out_pix);
void TNSPlugin_DeleteInstance(TNSPlugin *self, slim_pix in_pix);
void TNSPlugin_ResizeWindow(TNSPlugin *self, slim_pix in_pix, slim_int in_width, slim_int in_height);
TAWSEmbedWindow TNSPlugin_Window(TNSPlugin *self, slim_pix in_pix);
void TNSPlugin_SetInstanceFlag(TNSPlugin *self, slim_pix in_pix, slim_int in_flag);
void TNSPlugin_InstanceSize(TNSPlugin *self, slim_pix in_pix, slim_int *out_width, slim_int *out_height);
slim_bool TNSPlugin_InstanceRect(TNSPlugin *self, slim_pix in_pix, TRect *out_rect, TPageEditor **out_editor);
void TNSPlugin_InvalRectInstance(TNSPlugin *self, slim_pix in_pix);
void TNSPlugin_SetPageEmbedPix(TNSPlugin *self, slim_pix in_instance_pix, slim_pix in_page_embed_pix);
slim_bool TNSPlugin_IsWindowLess(TNSPlugin *self, slim_pix in_pix);
slim_bool TNSPlugin_HandleEvent(TNSPlugin *self, slim_pix in_pix, TAWSEvent *in_event);
slim_bool TNSPlugin_HandleEvent2(TNSPlugin *self, slim_pix in_pix, TAWSEvent *in_event, slim_bool in_viewport_origin);
slim_int TNSPlugin_Progress(TNSPlugin *self);
#ifdef STB_PATCHES_REMOVE_DELAY_BETWEEN_RESIZE_PLUGIN_FOR_DELAY_INTERVAL
slim_int TNSPlugin_CheckProgress(TNSPlugin *self);
#endif /* STB_PATCHES_REMOVE_DELAY_BETWEEN_RESIZE_PLUGIN_FOR_DELAY_INTERVAL */
slim_int TNSPlugin_CalcSleepTime(TNSPlugin *self);
#else
#define NSPlugin_Initialize(self, in_browser)	(slim_true)
#define NSPlugin_SetFuncTables(self) {}
#define NSPlugin_Finalize(self)	{}
#define NSPlugin_SetUserAgent(self, in_user_agent)	(slim_true)
#define TNSPlugin_RegisterSimpleClass(self)	(slim_true)
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
#define TNSPlugin_RegisterAVControlControlClass(self) (slim_true)
#define TNSPlugin_RegisterNSClass(self) (slim_true)
#endif /*SLIM_CONFIG_CEA_2014_A_EXTENSION*/
#ifdef SLIM_CONFIG_WEB_MODE_IPLAYER
#define TNSPlugin_RegistermpClass(self) (slim_true)
#endif
#define TNSPlugin_FindClass(self, in_type, in_classid, in_src, type_pix)	(slim_pix_nil)
#define TNSPlugin_DeleteInstanceX(self, in_pix)	{}
#define TNSPlugin_DeleteFile(self, in_filename)	{}
#define TNSPlugin_StartInstance(self, class_pix, type_pix, classid, pix) (SLIM_E_INVAL)
#define TNSPlugin_NewInstance(self, in_browser_pane, in_page_embed_pix, in_info, out_pix)	(*(out_pix) = slim_pix_nil, SLIM_E_NOTFOUND)
#define TNSPlugin_DeleteInstance(self, in_pix) {}
#define TNSPlugin_ResizeWindow(self, in_pix, in_width, in_height) {}
#define TNSPlugin_Window(self, in_pix)	(slim_nil)
#define TNSPlugin_SetInstanceFlag(self, in_pix, flag) ((void)0)
#define TNSPlugin_InstanceSize(self, in_pix, out_width, out_height)	{*(out_width)=0; *(out_height)=0}
#define TNSPlugin_InvalRectInstance(self, pix) ((void)0)
#define TNSPlugin_SetPageEmbedPix(self, in_instance_pix, in_page_embed_pix)	{}
#define TNSPlugin_IsWindowLess(self, in_pix) (slim_false)
#define TNSPlugin_HandleEvent(self, in_pix, in_event)	(slim_true)
#define TNSPlugin_HandleEvent2(self, in_pix, in_event, in_viewport_origin)	(slim_true)
#define TNSPlugin_Progress(self)	(SLIM_INT_MAX)
#ifdef STB_PATCHES_REMOVE_DELAY_BETWEEN_RESIZE_PLUGIN_FOR_DELAY_INTERVAL
#define TNSPlugin_CheckProgress(self)	(SLIM_INT_MAX)
#endif /* STB_PATCHES_REMOVE_DELAY_BETWEEN_RESIZE_PLUGIN_FOR_DELAY_INTERVAL */
#define TNSPlugin_CalcSleepTime(self)	(SLIM_INT_MAX)
#endif

/* plugin stream */

/* */

#ifdef SLIM_CONFIG_USE_NSPLUGIN
void TNSPlugin_Refresh(TNSPlugin *self, slim_bool in_reload);
slim_int TNSPlugin_PluginArrayLength(TNSPlugin *self);
slim_pix TNSPlugin_SearchPluginByIndex(TNSPlugin *self, slim_int in_nth);
slim_pix TNSPlugin_SearchPluginByName(TNSPlugin *self, slim_char *in_name, slim_int in_name_len);
slim_int TNSPlugin_PluginLength(TNSPlugin *self, slim_pix in_plugin_class_pix);
slim_pix TNSPlugin_SearchMIMETypeByIndexOne(TNSPlugin *self, slim_pix in_plugin_class_pix, slim_int in_nth);
slim_pix TNSPlugin_SearchMIMETypeByTypeOne(TNSPlugin *self, slim_pix in_plugin_class_pix, slim_char *in_name, slim_int in_name_len);
slim_int TNSPlugin_MIMETypeArrayLength(TNSPlugin *self);
slim_pix TNSPlugin_SearchMIMETypeByIndex(TNSPlugin *self, slim_int in_nth);
slim_pix TNSPlugin_SearchMIMETypeByType(TNSPlugin *self, slim_char *in_name, slim_int in_name_len);
slim_pix TNSPlugin_MIMETypeEnabledPlugin(TNSPlugin *self, slim_pix in_type_pix);
void TNSPlugin_EnableMIMEType(TNSPlugin *self, slim_pix in_type_pix, slim_bool in_enable, slim_bool in_use_anyparser);
void TNSPlugin_EnableClassID(TNSPlugin *self, slim_char *in_classid, slim_int in_classid_len, slim_bool in_enable);
slim_bool TNSPlugin_IsMIMETypeEnabled(TNSPlugin *self, slim_int in_mimetype);
slim_pix TNSPlugin_ElementPluginPix(TNSPlugin *self, TPageEditor *in_editor, slim_pix in_element_pix);
slim_pix TNSPlugin_ElementPix(TNSPlugin *self, slim_pix in_pix, TPageEditor **out_editor);
slim_pix TNSPlugin_EmbedPix(TNSPlugin *self, slim_pix in_pix, TPageEditor **out_editor);
void TNSPlugin_RequestNativeFocus(TNSPlugin *self, slim_pix in_plugin_pix);
slim_int TNSPlugin_GetValue(TNSPlugin *self, slim_pix in_pix, slim_int in_type, void *out_value);
slim_int TNSPlugin_SetValue(TNSPlugin *self, slim_pix in_pix, slim_int in_type, void *in_value);
#else
#define TNSPlugin_Refresh(self, in_reload)	{}
#define TNSPlugin_PluginArrayLength(self)	(0)
#define TNSPlugin_SearchPluginByIndex(self, in_nth)	(slim_pix_nil)
#define TNSPlugin_SearchPluginByName(self, in_name, in_name_len)	(slim_pix_nil)
#define TNSPlugin_PluginLength(self, in_plugin_class_pix)	(0)
#define TNSPlugin_SearchMIMETypeByIndexOne(self, in_plugin_class_pix, in_nth) 	(slim_pix_nil)
#define TNSPlugin_SearchMIMETypeByTypeOne(self, in_plugin_class_pix, in_name, in_name_len)	(slim_pix_nil)
#define TNSPlugin_MIMETypeArrayLength(self)	(0)
#define TNSPlugin_SearchMIMETypeByIndex(self, in_nth)	(slim_pix_nil)
#define TNSPlugin_SearchMIMETypeByType(self, in_name, in_name_len)	(slim_pix_nil)
#define TNSPlugin_MIMETypeEnabledPlugin(self, in_type_pix)	(slim_pix_nil)
#define TNSPlugin_EnableMIMEType(self, in_mimetype, in_enable, in_use_anyparser) {}
#define TNSPlugin_EnableClassID(self, in_classid, in_classid_len, in_enable) {}
#define TNSPlugin_IsMIMETypeEnabled(self, in_mimetype)	(slim_false)
#define TNSPlugin_ElementPluginPix(self, editor, pix) (slim_pix_nil)
#define TNSPlugin_ElementPix(self, pix, editor) (slim_pix_nil)
#define TNSPlugin_EmbedPix(self, pix, editor) (slim_pix_nil)
#define TNSPlugin_RequestNativeFocus(self, pix) ((void)0)
#define TNSPlugin_GetValue(self, in_pix, in_type, out_value) (SLIM_E_GENERIC)
#define TNSPlugin_SetValue(self, in_pix, in_type, in_value) (SLIM_E_GENERIC)
#endif

/* for PageDepot */
slim_bool TPageDepot_InitNPStream(TPageDepot *self, slim_pix in_incl_pix, slim_pix in_page_embed_pix, slim_int in_flag);
slim_pix TPageDepot_FindPrimaryNPStream(TPageDepot *self, slim_pix in_page_embed_pix);
void TPageDepot_NPStreamDone(TPageDepot *self, TPageInclusion_NPStream *in_inclusion);

#ifdef SLIM_CONFIG_USE_NSPLUGIN
slim_bool TPageDepot_IsNPInclDisplayed(TPageDepot *self, slim_pix in_pix, slim_pix in_instance_pix, TRect *in_rect);
slim_bool TPageDepot_IsNPSInclDisplayed(TPageDepot *self, slim_pix in_pix, TPageInclusion_NPStream *in_incl, TRect *in_rect);
slim_int TPageDepot_RequestNPStreamX(TPageDepot *self, TURLString in_base, slim_char *in_url, slim_int in_url_len, slim_int in_mimetype, slim_pix in_page_embed_pix, slim_pix *out_pix);
slim_pix TPageDepot_MakeNPStreamInclusion(TPageDepot *self, TURLString in_url, TContent in_cont, slim_pix in_page_embed_pix);
slim_int TPageDepot_NPStreamProgress(TPageDepot *self, slim_pix in_pix, TPageInclusion_NPStream *in_inclusion);
slim_bool TPageDepot_NPInstanceIsReplied(TPageDepot *self, slim_pix in_pix);
void TPageDepot_StopNPStreamOne(TPageDepot *self, slim_pix in_pix);
slim_int TPageDepot_TidyNPStreamOne(TPageDepot *self, slim_pix in_pix, slim_int in_tidy_method);
void TPageDepot_DeleteNPInstance(TPageDepot *self);
void TPageDepot_TidyNPStream(TPageDepot *self, slim_int in_tidy_method);
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
void TPageDepot_DeleteNPInstanceWhenObjectDataChanged(TPageDepot *self, slim_pix in_pix);
void TPageDepot_TidyNPStreamWhenObjectDataChanged(TPageDepot *self, slim_pix in_pix, slim_int in_tidy_method);
#endif /* SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING */
void TPageDepot_NotifyDeletePageEmbed(TPageDepot *self, slim_pix in_page_embed_pix);
void TPageDepot_NPSDeleteTmpFile(TPageDepot *self, TPageInclusion_NPStream *in_incl);
void TPageDepot_HidePageEmbed(TPageDepot *self, slim_pix in_embed_pix);
void TPageDepot_HidePageEmbeds(TPageDepot *self);
void TPageDepot_URLNotifyUserBreak(TPageDepot *self, TPageInclusion_NPStream *in_incl);
void TPageDepot_URLNotifyNetworkErr(TPageDepot *self, TPageInclusion_NPStream *in_incl);
void TPageDepot_ScrollEmbedBy(TPageDepot *self, slim_int in_dx, slim_int in_dy);
void TPageDepot_DrawEmbed(TPageDepot *self, TAWSDrawContext in_dc, slim_pix in_page_embed_pix, TRect *in_r);
#else
#define TPageDepot_IsNPInclDisplayed(self,pix,incl,rect) (slim_false)
#define TPageDepot_IsNPSInclDisplayed(self,pix,incl,rect) (slim_false)
#define TPageDepot_RequestNPStreamX(self, in_base, in_url, in_url_len, in_mimetype, in_page_embed_pix, out_pix)	(*(out_pix)=slim_pix_nil, SLIM_E_INVAL)
#define TPageDepot_MakeNPStreamInclusion(self, in_url, in_cont, in_outline_pix)	(slim_pix_nil)
#define TPageDepot_NPStreamProgress(self, in_pix, in_inclusion)	(SLIM_INT_MAX)
#define TPageDepot_NPInstanceIsReplied(self, in_pix) (slim_true)
#define TPageDepot_TidyNPStreamOne(self, in_pix, in_tidy_method) (SLIM_E_OK)
#define TPageDepot_StopNPStreamOne(self, in_pix) {}
#define TPageDepot_DeleteNPInstance(self)	{}
#define TPageDepot_TidyNPStream(self, in_tidy_method) {}
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
#define TPageDepot_DeleteNPInstanceWhenObjectDataChanged {}
#define TPageDepot_TidyNPStreamWhenObjectDataChanged {}
#endif /* SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING */
#define TPageDepot_NotifyDeletePageEmbed(self, in_page_embed_pix)	((void)0)
#define TPageDepot_NPSDeleteTmpFile(self, in_incl)	{}
#define TPageDepot_HidePageEmbed(self, in_embed_pix)	{}
#define TPageDepot_HidePageEmbeds(self)	{}
#define TPageDepot_URLNotifyUserBreak(self, in_incl)	((void)0)
#define TPageDepot_URLNotifyNetworkErr(self, in_incl)	((void)0)
#define TPageDepot_ScrollEmbedBy(self, in_dx, in_dy) ((void)0)
#define TPageDepot_DrawEmbed(self, in_dc, in_page_embed_pix, in_r) ((void)0)
#endif

#define TPageDepot_RequestNPStream(self,in_base,in_url,in_url_len,out_pix) (TPageDepot_RequestNPStreamX((self),(in_base),(in_url),(in_url_len),SLIM_MIME_UNKNOWN,slim_pix_nil,(out_pix)))

#ifdef SLIM_CONFIG_USE_MEDIA
slim_bool TPageDepot_NotifyMediaCandidate(TPageDepot *self, slim_pix in_pix);
slim_int TNSPlugin_GetMIFuncs(TNSPlugin *self, slim_pix in_pix, MIFuncs **out_mi, slim_opaque *out_userdata);
#endif /* SLIM_CONFIG_USE_MEDIA */

SLIM_END_C_LINKAGE

#endif
