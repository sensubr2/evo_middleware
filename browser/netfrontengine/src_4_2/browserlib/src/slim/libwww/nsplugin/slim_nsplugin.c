/*
	slim_nsplugin.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/npglue.h>
#ifdef SLIM_CONFIG_USE_MEDIA
#include <slim/mediaplayer/mp_peer.h>
#endif /* SLIM_CONFIG_USE_MEDIA */
#ifdef BROWSERLIB_CONFIG_USE_JAD
#include <slim/package/libbrow/brwjad.h>
#endif

#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
THTTPChannel_ConnectCallback TNSPlugin_ConnectCallback;
THTTPChannel_ConnectCallback *fTNSPlugin_ConnectCallback = &TNSPlugin_ConnectCallback;
slim_opaque fTNSPlugin_ConnectCallbackAux = slim_nil;
void TPageDepot_RestoreCallback(TPageDepot *self);
#endif

slim_pix
TNSPlugin_FirstCertainClass(TNSPlugin *self)
{
	slim_pix classe;
	classe = TNSPlugin_FirstChild(self, TNSPlugin_Root(self));
	return TNSPlugin_NextItem(self, classe);
}

static slim_pix
TNSPlugin_FirstMIMEType(TNSPlugin *self, slim_pix in_plugin_class_pix)
{
	TNSPlugin_Class *plugin_class;
	slim_pix type_pix;

	plugin_class = TNSPlugin_LocateItem(self, in_plugin_class_pix);
	type_pix = TNSPlugin_FirstChild(self, plugin_class->fMIMETypeRootPix);
	TNSPlugin_UnlocateItem(self, in_plugin_class_pix);
	return type_pix;
}

static slim_pix
TNSPlugin_FirstClassID(TNSPlugin *self, slim_pix in_plugin_class_pix)
{
	TNSPlugin_Class *plugin_class;
	slim_pix pix;

	plugin_class = TNSPlugin_LocateItem(self, in_plugin_class_pix);
	if(plugin_class->fClassIDRootPix)
		pix = TNSPlugin_FirstChild(self, plugin_class->fClassIDRootPix);
	else
		pix = slim_pix_nil;
	TNSPlugin_UnlocateItem(self, in_plugin_class_pix);
	return pix;
}

#define TNSPlugin_SearchPluginByClassIDOne(self, in_plugin_class_pix, in_classid, in_classid_len) TNSPlugin_SearchXByClassIDOne(self, in_plugin_class_pix, in_classid, in_classid_len, slim_true)
#define TNSPlugin_SearchClassIDByClassIDOne(self, in_plugin_class_pix, in_classid, in_classid_len) TNSPlugin_SearchXByClassIDOne(self, in_plugin_class_pix, in_classid, in_classid_len, slim_false)
#define TNSPlugin_SearchPluginByClassID(self, in_classid, in_classid_len) TNSPlugin_SearchXByClassID(self, in_classid, in_classid_len, slim_true)
#define TNSPlugin_SearchClassIDByClassID(self, in_classid, in_classid_len) TNSPlugin_SearchXByClassID(self, in_classid, in_classid_len, slim_false)

static slim_pix
TNSPlugin_SearchXByClassIDOne(TNSPlugin *self, slim_pix in_plugin_class_pix, slim_char *in_classid, slim_int in_classid_len, slim_bool in_search_plugin)
{
	slim_pix pix;
	TNSPlugin_ClassID *item;

	pix = TNSPlugin_FirstClassID(self, in_plugin_class_pix);
	while(pix) {
		item = TNSPlugin_LocateItem(self, pix);
		if (TFixedString_IEqualSS(item->fClassID, in_classid, in_classid_len)) {
			TNSPlugin_UnlocateItem(self, pix);
			if (in_search_plugin)
				return in_plugin_class_pix;
			else
				return pix;
		}
		TNSPlugin_UnlocateItem(self, pix);
		pix = TNSPlugin_NextItem(self, pix);
	}
	return slim_pix_nil;
}

static slim_pix
TNSPlugin_SearchXByClassID(TNSPlugin *self, slim_char *in_classid, slim_int in_classid_len, slim_bool in_search_plugin)
{
	slim_pix plugin_class_pix, pix;

	plugin_class_pix = TNSPlugin_FirstCertainClass(self);
	while(plugin_class_pix) {
		pix = TNSPlugin_SearchXByClassIDOne(self, plugin_class_pix, in_classid, in_classid_len, in_search_plugin);
		if (pix)
			return pix;
		plugin_class_pix = TNSPlugin_NextItem(self, plugin_class_pix);
	}
	return slim_pix_nil;
}

void
TNSPlugin_EnableClassID(TNSPlugin *self, slim_char *in_classid, slim_int in_classid_len, slim_bool in_enable)
{
	slim_pix pix;
	TNSPlugin_ClassID *item;

	pix = TNSPlugin_SearchClassIDByClassID(self, in_classid, in_classid_len);
	if (pix) {
		item = TNSPlugin_LockItem(self, pix);
		if (in_enable)
			item->fFlag &= ~SLIM_NSPLUGIN_CLASSID_DISABLED;
		else
			item->fFlag |= SLIM_NSPLUGIN_CLASSID_DISABLED;
		TNSPlugin_UnlockItem(self, pix);
	}
}

static slim_bool
TNSPlugin_IsClassIDEnabled(TNSPlugin *self, slim_pix in_classid_pix)
{
	slim_bool enabled;
	TNSPlugin_ClassID *item;

	item = TNSPlugin_LocateItem(self, in_classid_pix);
	enabled = (item->fFlag & SLIM_NSPLUGIN_CLASSID_DISABLED) ? slim_false : slim_true;
	TNSPlugin_UnlocateItem(self, in_classid_pix);
	return enabled;
}

void
TNSPlugin_LockInfo(TNSPlugin *self, slim_pix in_instance, TPageInclusion_NPStream *in_inclusion,
				   TNSPluginInfo *out_info)
{
	slim_pix plugin_class_pix;

	out_info->fStream = slim_nil;
	if (in_inclusion) {
		out_info->fStream = (TNSPlugin_Stream*)in_inclusion->fNPStream;
		out_info->fNPStream = &out_info->fStream->fNPStream;
		out_info->fNPStream->url = (const char*)TURLString_Lock(in_inclusion->fBase.fRequestURL);
	}

	plugin_class_pix = TNSPlugin_ParentItem(self, in_instance);
	SLIM_ASSERT(plugin_class_pix);
	SLIM_ASSERT(plugin_class_pix != TNSPlugin_UncertainClass(self));
	out_info->fInstance = TNSPlugin_LockItem(self, in_instance);
	out_info->fClass = TNSPlugin_LockItem(self, plugin_class_pix);
	out_info->fNPP = out_info->fInstance->fNPInstance;
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	if (!self->fAttributeChanging)
#endif
	out_info->fNPP->ndata = out_info->fInstance;
}

void
TNSPlugin_UnlockInfo(TNSPlugin *self, slim_pix in_instance, TPageInclusion_NPStream *in_inclusion,
					 TNSPluginInfo *in_info)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TNSPlugin_ParentItem(self, in_instance);
#else
	slim_pix plugin_class_pix;
	
	plugin_class_pix = TNSPlugin_ParentItem(self, in_instance);
	SLIM_ASSERT(plugin_class_pix);
	TNSPlugin_UnlockItem(self, plugin_class_pix);
#endif
	TNSPlugin_UnlockItem(self, in_instance);

	if (in_inclusion) {
		TURLString_Unlock(in_inclusion->fBase.fRequestURL);
		in_info->fNPStream->url = slim_nil;
	}
}

static void
TNSPlugin_UpdateCursor(TNSPlugin *self, slim_pix in_pix, slim_bool in_is_mousemove)
{
	TNSPluginInfo info;
	TAWSCursorInfo cursor_info;
	TPageEditor *editor;
	slim_pix element_pix;

	element_pix = TNSPlugin_ElementPix(self, in_pix, &editor);
	if (element_pix == slim_pix_nil)
		return;

	TNSPlugin_LockInfo(self, in_pix, slim_nil, &info);
	if (in_is_mousemove) {
		if (editor->fPane->fBrowserWindow->fCursorPane != editor->fPane ||
			editor->fCursorPageInputPix != slim_pix_nil ||
			editor->fCursorPluginPix != in_pix) {
			if (editor->fPane->fBrowserWindow->fCursorPane != slim_nil &&
				editor->fPane->fBrowserWindow->fCursorPane != editor->fPane) {
				TPageEditor_ClearCursorContextShape(TBrowserPane_PageEditor(editor->fPane->fBrowserWindow->fCursorPane));
			}
			TPageEditor_SetCursorContextShape(editor, slim_pix_nil, in_pix, info.fInstance->fCursorShape, info.fInstance->fCursorUserData);
		}
	}
	if (TBrowserPane_BrowserPref(info.fInstance->fBrowserPane)->fEnableCursor
		&& editor->fPane->fBrowserWindow->fCursorPane == editor->fPane
		&& editor->fCursorPluginPix == in_pix) {
		SLIM_ASSERT(editor->fCursorPageInputPix == slim_pix_nil);
		if (in_is_mousemove || (info.fInstance->fFlag & SLIM_NSPLUGIN_FLAG_CURSOR_DIRTY) != SLIM_FLAG_NONE) {
			info.fInstance->fFlag &= ~SLIM_NSPLUGIN_FLAG_CURSOR_DIRTY;
			cursor_info.fStyleShape = TPageEditor_GetCursorStyleShape(editor, element_pix);
			cursor_info.fContextShape = editor->fCursorContextShape;
			cursor_info.fAWSControl = slim_nil;
			cursor_info.fOptionIndex = -1;
			cursor_info.fAWSOptGroup = slim_nil;
			cursor_info.fAWSEmbedWindow = info.fInstance->fAWSEmbedWindow;
			cursor_info.fUserData = editor->fCursorContextAux;
			TBrowserPane_AWSSetCursor(info.fInstance->fBrowserPane, &cursor_info);
		}
	}
	TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
}

/* mimetype */

static slim_pix
TNSPlugin_NewMIMEType(TNSPlugin *self, slim_pix in_class_pix, slim_split_ss *in_mimetype,
					  slim_split_ss *in_suffixes, slim_split_ss *in_desc)
{
	TFixedString mimetype, suffixes;
	TString desc;
	TNSPlugin_MIMEType *item;
	slim_int mimetype_id;
	slim_pix pix, handler_pix, prev_handler_pix;

	mimetype = slim_nil;
	suffixes = slim_nil;
	desc = slim_nil;
	handler_pix = ContentHandler_FindInternalHandler(&self->fBrowser->fContentHandlerClass,
						(TContentParserClass *)&self->fBrowser->fObjectAnyParserClass,
						&self->fBrowser->fNetDocProcessorClass);
	SLIM_ASSERT(handler_pix != slim_pix_nil);
	mimetype = FixedString_NewSS(in_mimetype->s, in_mimetype->len);
	if (!mimetype)
		goto memory_error;
	suffixes = FixedString_NewSS(in_suffixes->s, in_suffixes->len);
	if (!suffixes)
		goto memory_error;
	desc = String_NewSS(in_desc->s, in_desc->len);
	if (!desc)
		goto memory_error;
	pix = TNSPlugin_NewItem(self, sizeof(TNSPlugin_MIMEType));
	if (!pix)
		goto memory_error;
	item = TNSPlugin_LockItem(self, pix);
	item->fFlag = SLIM_FLAG_NONE;
	item->fClassPix = in_class_pix;
	item->fMIMEType = mimetype;
	item->fSuffixes = suffixes;
	item->fDescription = desc;
	mimetype_id = MIMEInfo_IDFindSS(&self->fBrowser->fMIMEInfoClass, in_mimetype->s, in_mimetype->len);
	if (mimetype_id == SLIM_MIME_UNKNOWN ||
		!ContentHandler_SetHandler(&self->fBrowser->fContentHandlerClass, mimetype_id,
								   handler_pix, &prev_handler_pix))
		item->fExtHandlerPix = slim_pix_nil;
	else
		item->fExtHandlerPix = prev_handler_pix;
	TNSPlugin_UnlockItem(self, pix);
	return pix;

memory_error:
	if (mimetype)
		TFixedString_Delete(mimetype);
	if (suffixes)
		TFixedString_Delete(suffixes);
	if (desc)
		TString_Delete(desc);
	return slim_pix_nil;
}

static void
TNSPlugin_TidyMIMETypeRoot(TNSPlugin *self, slim_pix in_type_root_pix)
{
	slim_pix type_pix;
	TNSPlugin_MIMEType *type;
	type_pix = TNSPlugin_FirstChild(self, in_type_root_pix);
	while(type_pix) {
		type = TNSPlugin_LocateItem(self, type_pix);
		TFixedString_Delete(type->fMIMEType);
		TFixedString_Delete(type->fSuffixes);
		TString_Delete(type->fDescription);
		TNSPlugin_UnlocateItem(self, type_pix);
		type_pix = TNSPlugin_NextItem(self, type_pix);
	}
}

/* classid */

static slim_pix
TNSPlugin_NewClassID(TNSPlugin *self, slim_pix in_class_pix, slim_split_ss *in_classid)
{
	TFixedString clsid;
	TNSPlugin_ClassID *item;
	slim_pix pix;

	clsid = FixedString_NewSS(in_classid->s, in_classid->len);
	if (!clsid)
		goto memory_error;
	pix = TNSPlugin_NewItem(self, sizeof(TNSPlugin_ClassID));
	if (!pix)
		goto memory_error;
	item = TNSPlugin_LockItem(self, pix);
	item->fFlag = SLIM_FLAG_NONE;
	item->fClassID = clsid;
	TNSPlugin_UnlockItem(self, pix);
	return pix;

memory_error:
	if (clsid)
		TFixedString_Delete(clsid);
	return slim_pix_nil;
}

static void
TNSPlugin_TidyClassIDRoot(TNSPlugin *self, slim_pix in_classid_root_pix)
{
	slim_pix pix;
	TNSPlugin_ClassID *item;
	pix = TNSPlugin_FirstChild(self, in_classid_root_pix);
	while(pix) {
		item = TNSPlugin_LocateItem(self, pix);
		TFixedString_Delete(item->fClassID);
		TNSPlugin_UnlocateItem(self, pix);
		pix = TNSPlugin_NextItem(self, pix);
	}
}

/* file */

static void
TPageDepot_NPSCloseTmpFile(TPageDepot *self, TPageInclusion_NPStream *in_incl, slim_char **out_npfilename)
{
	TPageInclNPStream_TmpFile *tmpfile;

	tmpfile = TPageDepot_LockItem(self, in_incl->fTmpFile);

	SLIM_ASSERT(tmpfile->fFD != -1);
	SLIM_LOG_FUNCENTER(File, Close, tmpfile->fFD, ("(NPSCloseTmpFile)"));
	slimFileClosePeer(tmpfile->fFD);
	SLIM_LOG_FUNCEXIT((""));
	tmpfile->fFD = -1;

	SLIM_ASSERT(tmpfile->fNPFilename != slim_nil);
	*out_npfilename = tmpfile->fNPFilename;

	TPageDepot_UnlockItem(self, in_incl->fTmpFile);
}

void
TPageDepot_NPSDeleteTmpFile(TPageDepot *self, TPageInclusion_NPStream *in_incl)
{
	slim_char *filename;
	TAWSEmbedInterface *embedif;
	TPageInclNPStream_TmpFile *tmpfile;

	embedif = self->fPane->fBrowserWindow->fAWSEmbedInterface;
	tmpfile = TPageDepot_LockItem(self, in_incl->fTmpFile);

	if(tmpfile->fFD != -1){
		SLIM_LOG_FUNCENTER(File, Close, tmpfile->fFD, ("(NSPDeleteTmpFile)"));
		slimFileClosePeer(tmpfile->fFD);
		SLIM_LOG_FUNCEXIT((""));
	}
	if(tmpfile->fFilename){
		filename = TString_Lock(tmpfile->fFilename);
		SLIM_LOG_FUNCENTER(File, Delete, 0, ("%s (NSPDeleteTmpFile)", filename));
		slimFileDeletePeer(filename);
		SLIM_LOG_FUNCEXIT((""));
		TString_Unlock(tmpfile->fFilename);
		TString_Delete(tmpfile->fFilename);
	}
	if(tmpfile->fNPFilename){
		SLIM_LOG_FUNCENTER(AWSE, FreeTmpFilename, 0, ("%s", tmpfile->fNPFilename));
		(*embedif->fFreeTmpFilename)(tmpfile->fNPFilename);
		SLIM_LOG_FUNCEXIT((""));
	}
	TPageDepot_UnlockItem(self, in_incl->fTmpFile);
	TPageDepot_RemoveItem(self, in_incl->fTmpFile);
	in_incl->fTmpFile = slim_pix_nil;
}

static slim_int
TPageDepot_NPSOpenTmpFile(TPageDepot *self, TPageInclusion_NPStream *in_incl)
{
	slim_char *filename;
	slim_int err;
	TAWSEmbedInterface *embedif;
	TPageInclNPStream_TmpFile *tmpfile;

	SLIM_ASSERT(in_incl->fTmpFile == slim_pix_nil);
	in_incl->fTmpFile = TPageDepot_NewItem(self, sizeof(*tmpfile));
	if(!in_incl->fTmpFile)
		return SLIM_E_NOMEM;

	embedif = self->fPane->fBrowserWindow->fAWSEmbedInterface;

	tmpfile = TPageDepot_LockItem(self, in_incl->fTmpFile);

	tmpfile->fFD = -1;
	tmpfile->fFilename = slim_nil;

	err = SLIM_E_NOMEM;
	SLIM_LOG_FUNCENTER(AWSE, AllocTmpFilename, 0, (""));
	tmpfile->fNPFilename = (*embedif->fAllocTmpFilename)();
	SLIM_LOG_FUNCEXIT(("ret=%s", tmpfile->fNPFilename));
	if (!tmpfile->fNPFilename)
		goto err_exit;

	tmpfile->fFilename = String_NewCS(tmpfile->fNPFilename);
	if(!tmpfile->fFilename)
		goto err_exit;

	filename = TString_Lock(tmpfile->fFilename);

#ifndef SLIM_CONFIG_NSPLUGIN_UNIX
	{
		slim_char *s = filename;
		for(; *s; s++) {
			if (*s == SLIM_C('\\'))
				*s = SLIM_C('/');
			else if (*s == SLIM_C(':'))
				*s = SLIM_C('|');
		}
	}
#endif

	SLIM_LOG_FUNCENTER(File, Open, 0, ("writeopen %s (NPSOpenTmpFile)", filename));
	tmpfile->fFD = slimFileOpenPeer(filename, SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_EXCLUSIVE);
	SLIM_LOG_FUNCEXIT(("ret=%d", tmpfile->fFD));
	TString_Unlock(tmpfile->fFilename);

	if (tmpfile->fFD == -1) {
		err = SLIM_E_GENERIC;
		goto err_exit;
	}

	TPageDepot_UnlockItem(self, in_incl->fTmpFile);
	return SLIM_E_OK;

err_exit:
	TPageDepot_UnlockItem(self, in_incl->fTmpFile);
	TPageDepot_NPSDeleteTmpFile(self, in_incl);
	return err;
}

static slim_int
TPageDepot_NPSWriteTmpFile(TPageDepot *self, TPageInclusion_NPStream *in_incl, void *in_data, slim_int in_len)
{
	slim_int written;
	TPageInclNPStream_TmpFile *tmpfile;

	if(!in_incl->fTmpFile)
		return -1;
	tmpfile = TPageDepot_LockItem(self, in_incl->fTmpFile);
	SLIM_LOG_FUNCENTER(File, Write, tmpfile->fFD, ("size=%d", in_len));
	written = slimFileWritePeer(tmpfile->fFD, in_data, in_len);
	SLIM_LOG_FUNCEXIT(("ret=%d", written));
	TPageDepot_UnlockItem(self, in_incl->fTmpFile);
	return written;
}

/* API */

slim_bool
NSPlugin_Initialize(TNSPlugin *self, TBrowser *in_browser)
{
	slim_bool b;
	slim_pix root, uncertain;

	self->fUserAgent = slim_nil;
	self->fBrowser = in_browser;

#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
    self->fState = SLIM_NPSTREAMINC_NEWSTREAM;
    self->fAttributeChanging = slim_false;
    self->fSavedInstance = slim_nil;
    self->fConnectCallback = slim_nil;        /* pointer to callback function */
    self->fConnectCallbackAux = slim_nil;     /* pointer to callback function data */
#endif


	SLIM_FROM_PUSH(SLIM_NSPLUGIN_FROM_BROWSER);
	b = TNSPlugin_TreeInitialize(self);
	SLIM_FROM_POP();
	if (!b)
		return slim_false;
	root = TNSPlugin_NewItem(self, sizeof(TNSPlugin_ClassClass));
	if (!root)
		goto mem_err;
	TNSPlugin_SetRoot(self, root);

	/* uncertain class */
	uncertain = TNSPlugin_NewItem(self, sizeof(TNSPlugin_Class));
	if (!uncertain)
		goto mem_err;
	TNSPlugin_ChainChildLast(self, root, uncertain);

	NSPlugin_SetFuncTables(self);

	return slim_true;

mem_err:
	TNSPlugin_TreeFinalize(self);
	return slim_false;
}

void
TNSPlugin_DeleteNDCObject(TNSPlugin *self, slim_pix in_object_pix)
{
	TNSPlugin_NDCObject *object;
	slim_nsplugin_delete_ndc_object_proc delete_proc;
#ifdef STB_PATCHES_216a
	slim_nsplugin_delete_ndc_object_notify_proc notify_proc=slim_nil;
#endif /* STB_PATCHES_216a */

	object = TNSPlugin_LocateItem(self, in_object_pix);
	delete_proc = object->fDeleteObjectProc;
#ifdef STB_PATCHES_216a
	if(object->fNotifyDeleteProc)
		notify_proc = object->fNotifyDeleteProc;
#endif /* STB_PATCHES_216a */
	TNSPlugin_UnlocateItem(self, in_object_pix);
#ifdef STB_PATCHES_216a
	if(notify_proc)
		(*notify_proc)(self, in_object_pix);
#endif /* STB_PATCHES_216a */
	(*delete_proc)(self, in_object_pix);
}

void
NSPlugin_Finalize(TNSPlugin *self)
{
	slim_pix plugin_class_pix;
	TNSPlugin_Class *plugin_class;

	if (self->fUserAgent)
		slim_memory_free(self->fUserAgent);
	plugin_class_pix = TNSPlugin_FirstCertainClass(self);
	while(plugin_class_pix) {
		plugin_class = TNSPlugin_LockItem(self, plugin_class_pix);
		if (plugin_class->fDLLName)
			TFixedString_Delete(plugin_class->fDLLName);
		plugin_class->fDLLName = slim_nil;
		if (plugin_class->fName)
			TString_Delete(plugin_class->fName);
		plugin_class->fName = slim_nil;
		if (plugin_class->fDescription)
			TString_Delete(plugin_class->fDescription);
		plugin_class->fDescription = slim_nil;
		if (plugin_class->fMIMEType)
			TString_Delete(plugin_class->fMIMEType);
		plugin_class->fMIMEType = slim_nil;
		if (plugin_class->fSuffixes)
			TString_Delete(plugin_class->fSuffixes);
		plugin_class->fSuffixes = slim_nil;
		if (plugin_class->fFileOpenName)
			TString_Delete(plugin_class->fFileOpenName);
		plugin_class->fFileOpenName = slim_nil;
		if (plugin_class->fClassID)
			TString_Delete(plugin_class->fClassID);
		plugin_class->fClassID = slim_nil;
		TNSPlugin_TidyMIMETypeRoot(self, plugin_class->fMIMETypeRootPix);
		if (plugin_class->fClassIDRootPix)
			TNSPlugin_TidyClassIDRoot(self, plugin_class->fClassIDRootPix);
		TNSPlugin_UnlockItem(self, plugin_class_pix);
		plugin_class_pix = TNSPlugin_NextItem(self, plugin_class_pix);
	}
	TNSPlugin_TreeFinalize(self);
}

slim_bool
NSPlugin_SetUserAgent(TNSPlugin *self, slim_char *in_user_agent)
{
	if (self->fUserAgent)
		slim_memory_free(self->fUserAgent);
	SLIM_FROM_PUSH(SLIM_NSPLUGIN_FROM_BROWSER);
	self->fUserAgent = slim_memory_alloc(slim_strlen(in_user_agent) + 1);
	SLIM_FROM_POP();
	if (self->fUserAgent) {
		slim_strcpy(self->fUserAgent, in_user_agent);
		return slim_true;
	}
	return slim_false;
}

/* plugin class */

slim_bool
TNSPlugin_RegisterClass(TNSPlugin *self, TNSPlugin_Class *in_class)
{
	slim_pix class_pix, type_root_pix, pix, clsid_root_pix;
	TNSPlugin_Class *plugin_class;
	slim_bool found1, found2, found3;
	slim_split_ss type_ss[2], ext_ss[2], desc_ss[2], clsid_ss[2];
	slim_char *type_s, *suff_s, *name_s, *id_s;

	SLIM_ASSERT(in_class->fMIMEType && in_class->fSuffixes && in_class->fFileOpenName);
	SLIM_ASSERT(in_class->fClassInitProc && in_class->fClassFinProc);
	SLIM_ASSERT(in_class->fDLLName || in_class->fNPPFuncs.newp);
	SLIM_ASSERT(in_class->fDLLName || in_class->fNPPFuncs.destroy);
	SLIM_ASSERT(in_class->fDLLName || in_class->fNPPFuncs.setwindow);
	SLIM_ASSERT(in_class->fDLLName || in_class->fNPPFuncs.newstream);
	SLIM_ASSERT(in_class->fDLLName || in_class->fNPPFuncs.destroystream);
	SLIM_ASSERT(in_class->fDLLName || in_class->fNPPFuncs.asfile);
	SLIM_ASSERT(in_class->fDLLName || in_class->fNPPFuncs.write);
	SLIM_ASSERT(in_class->fDLLName || in_class->fNPPFuncs.writeready);
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	SLIM_ASSERT(in_class->fDLLName || in_class->fNPPFuncs.attributechange);
#endif
	SLIM_ASSERT(in_class->fSize >= sizeof(TNSPlugin_Class));

	class_pix = TNSPlugin_NewItem(self, in_class->fSize);
	if (!class_pix)
		return slim_false;
	clsid_root_pix = slim_pix_nil;
	
	/* MIMEType */
	type_root_pix = TNSPlugin_NewItem(self, 1);
	if (!type_root_pix)
		goto memory_error;
	type_s = TString_Lock(in_class->fMIMEType);
	suff_s = TString_Lock(in_class->fSuffixes);
	name_s = TString_Lock(in_class->fDescription);
	SLIM_SPLIT_SS_SET(type_ss[0], type_s, slim_strlen(type_s));
	SLIM_SPLIT_SS_SET(ext_ss[0], suff_s, slim_strlen(suff_s));
	SLIM_SPLIT_SS_SET(desc_ss[0], name_s, slim_strlen(name_s));
	do {
		found1 = slim_splboth_char(type_ss, SLIM_C('|'));
		found2 = slim_splboth_char(ext_ss, SLIM_C('|'));
		found3 = slim_splboth_char(desc_ss, SLIM_C('|'));
		slim_ss_zapwhite(&type_ss[1].s, &type_ss[1].len);
		slim_ss_zapwhite(&ext_ss[1].s, &ext_ss[1].len);
		slim_ss_zapwhite(&desc_ss[1].s, &desc_ss[1].len);
		pix = TNSPlugin_NewMIMEType(self, class_pix, &type_ss[1], &ext_ss[1], &desc_ss[1]);
		if (!pix) {
			TString_Unlock(in_class->fDescription);
			TString_Unlock(in_class->fSuffixes);
			TString_Unlock(in_class->fMIMEType);
			goto memory_error;
		}
		TNSPlugin_ChainChildLast(self, type_root_pix, pix);
	} while(found1 && found2);
	TString_Unlock(in_class->fDescription);
	TString_Unlock(in_class->fSuffixes);
	TString_Unlock(in_class->fMIMEType);

	/* ClassID */
	if (in_class->fClassID) {
		clsid_root_pix = TNSPlugin_NewItem(self, 1);
		if (!clsid_root_pix)
			goto memory_error;
		id_s = TString_Lock(in_class->fClassID);
		SLIM_SPLIT_SS_SET(clsid_ss[0], id_s, slim_strlen(id_s));
		do {
			found1 = slim_splboth_char(clsid_ss, SLIM_C('|'));
			slim_ss_zapwhite(&clsid_ss[1].s, &clsid_ss[1].len);
			pix = TNSPlugin_NewClassID(self, class_pix, &clsid_ss[1]);
			if (!pix) {
				TString_Unlock(in_class->fClassID);
				goto memory_error;
			}
			TNSPlugin_ChainChildLast(self, clsid_root_pix, pix);
		} while(found1);
		TString_Unlock(in_class->fClassID);
	} else {
		clsid_root_pix = slim_pix_nil;
	}
	
	plugin_class = TNSPlugin_LocateItem(self, class_pix);
	slim_memcpy(plugin_class, in_class, in_class->fSize);
	plugin_class->fMIMETypeRootPix = type_root_pix;
	plugin_class->fClassIDRootPix = clsid_root_pix;
	TNSPlugin_UnlocateItem(self, class_pix);
	TNSPlugin_ChainChildLast(self, TNSPlugin_Root(self), class_pix);
	return slim_true;

memory_error:
	if (type_root_pix)
		TNSPlugin_TidyMIMETypeRoot(self, type_root_pix);
	if (clsid_root_pix)
		TNSPlugin_TidyClassIDRoot(self, clsid_root_pix);
	if (class_pix)
		TNSPlugin_RemoveItem(self, class_pix);
	return slim_false;
}

slim_pix
TNSPlugin_FindClass(TNSPlugin *self, slim_split_ss *in_type, slim_split_ss *in_classid, slim_split_ss *in_src, slim_pix *out_type_pix)
{
	slim_pix plugin_class_pix, type_pix, clsid_pix;
	TNSPlugin_MIMEType *type;

	if (in_classid && in_classid->s) {
		plugin_class_pix = TNSPlugin_SearchPluginByClassID(self, in_classid->s, in_classid->len);
		if (plugin_class_pix) {
			clsid_pix = TNSPlugin_SearchClassIDByClassIDOne(self, plugin_class_pix, in_classid->s, in_classid->len);
			if (clsid_pix && TNSPlugin_IsClassIDEnabled(self, clsid_pix)) {
				if (out_type_pix)
					*out_type_pix = slim_pix_nil;
				return plugin_class_pix;
			}
		}
	}
	if (in_type && in_type->len && in_type->s) {
		type_pix = TNSPlugin_SearchMIMETypeByType(self, in_type->s, in_type->len);
		if (type_pix) {
			plugin_class_pix = TNSPlugin_MIMETypeEnabledPlugin(self, type_pix);
			if (out_type_pix)
				*out_type_pix = type_pix;
			return plugin_class_pix;
		}
	}
	if (in_src && in_src->s) {
		plugin_class_pix = TNSPlugin_FirstCertainClass(self);
		while(plugin_class_pix) {
			type_pix = TNSPlugin_FirstMIMEType(self, plugin_class_pix);
			while(type_pix) {
				type = TNSPlugin_LocateItem(self, type_pix);
				TNSPlugin_UnlocateItem(self, type_pix);
#ifdef SLIM_CONFIG_DEBUG				
				{
					slim_char* smt = TFixedString_Locate(type->fMIMEType);
					slim_char* suf = TFixedString_Locate(type->fSuffixes);
					SLIM_DP(("[br] mimetype %s", smt));
					SLIM_DP(("[br] suffix %s", suf));
					TFixedString_Unlocate(type->fSuffixes);
					TFixedString_Unlocate(type->fMIMEType);
				}
#endif		
				if (!(type->fFlag & SLIM_NSPLUGIN_MIMETYPE_DISABLED)) {
					if (out_type_pix){ 
						*out_type_pix = type_pix;
						if (in_type->s != 0)
						{
							/* compare the first mimetype */
							slim_char* sMimetype = TFixedString_Locate(type->fMIMEType);
							TFixedString_Unlocate(type->fMIMEType);
							if (slim_strncmp(sMimetype,in_type->s, slim_strlen(in_type->s)) == 0)
								return plugin_class_pix;
						}
					}
				}
				else /* disable mimetype check suffix*/
				{
					
					if (slim_inet_check_suffix(in_src->s, in_src->len, TFixedString_Locate(type->fSuffixes))) {
						if (out_type_pix){ 
							*out_type_pix = type_pix;
						return plugin_class_pix;
					}
				}
				}
				
				type_pix = TNSPlugin_NextItem(self, type_pix);
			}
			plugin_class_pix = TNSPlugin_NextItem(self, plugin_class_pix);
		}
	}
	if (out_type_pix)
		*out_type_pix = slim_pix_nil;
	return slim_pix_nil;
}

/* plugin instance */

static slim_pix
TNSPlugin_NewInstanceX(TNSPlugin *self, TBrowserPane *in_browser_pane, TPageEmbedInfo *in_info)
{
	slim_pix pix, object_root_pix;
	NPWindow *window;
	TNSPlugin_Instance *plugin_instance;
	NPP npp;

	window = slim_nil;
	npp = slim_nil;
	object_root_pix = slim_pix_nil;

	SLIM_FROM_PUSH(SLIM_NSPLUGIN_FROM_BROWSER);
	window = slim_memory_zeroalloc(sizeof(NPWindow));
	SLIM_FROM_POP();
	if (!window)
		goto memory_error;
	SLIM_FROM_PUSH(SLIM_NSPLUGIN_FROM_BROWSER);
	npp = slim_memory_zeroalloc(sizeof(NPP_t));
	SLIM_FROM_POP();
	if (!npp)
		goto memory_error;
	object_root_pix = TNSPlugin_NewItem(self, 1);
	if (!object_root_pix)
		goto memory_error;

#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	self->fState = SLIM_NPSTREAMINC_NEWSTREAM;
#endif

	pix = TNSPlugin_NewItem(self, sizeof(TNSPlugin_Instance));
	if (pix) {
		plugin_instance = TNSPlugin_LocateItem(self, pix);
		plugin_instance->fNPInstance = npp;
		plugin_instance->fFlag = SLIM_FLAG_NONE;
		plugin_instance->fAWSEmbedWindow = slim_nil;
		plugin_instance->fCompatWindow = slim_nil;
		plugin_instance->fNSPlugin = self;
		plugin_instance->fBrowserPane = in_browser_pane;
		plugin_instance->fNPInstancePix = pix;
		plugin_instance->fNPWindow = window;
		/* move */
		plugin_instance->fAttr = in_info->fAttr;
		plugin_instance->fArgc = in_info->fArgc;
		plugin_instance->fArgn = in_info->fArgn;
		plugin_instance->fArgv = in_info->fArgv;
		in_info->fAttr = slim_nil;
		in_info->fArgn = slim_nil;
		in_info->fArgv = slim_nil;
		plugin_instance->fHidden = in_info->fHidden;
		plugin_instance->fWidth = in_info->fWidth;
		plugin_instance->fHeight = in_info->fHeight;
		plugin_instance->fNDCObject = slim_pix_nil;
		plugin_instance->fNDCObjectList = object_root_pix;
		plugin_instance->fCursorShape = SLIM_CURSOR_SHAPE_DEFAULT;
		plugin_instance->fCursorUserData = slim_nil;
		TNSPlugin_UnlocateItem(self, pix);
	} else {
		goto memory_error;
	}
	return pix;

memory_error:
	if (window)
		slim_memory_free(window);
	if (npp)
		slim_memory_free(npp);
	if (object_root_pix)
		TNSPlugin_RemoveItem(self, object_root_pix);
	return slim_pix_nil;
}

void
TNSPlugin_DeleteInstanceX(TNSPlugin *self, slim_pix in_pix)
{
	TNSPlugin_Instance *plugin_instance;
	TPageEmbed *page_embed;
	slim_pix pix, next_pix;

	plugin_instance = TNSPlugin_LocateItem(self, in_pix);
	if (plugin_instance->fPageEmbedPix) {
		page_embed = TPageDepot_LocateItem(&plugin_instance->fBrowserPane->fPageDepot, plugin_instance->fPageEmbedPix);
		SLIM_ASSERT(page_embed->fPluginPix == in_pix);
		page_embed->fPluginPix = slim_pix_nil;
		TPageDepot_UnlocateItem(&plugin_instance->fBrowserPane->fPageDepot, plugin_instance->fPageEmbedPix);
	}
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	if ((NPP) self->fSavedInstance != plugin_instance->fNPInstance)
	{ /* ST20 compiler does not like nested "if" without brackets */
		if (self->fState != SLIM_NPSTREAMINC_DESTROYNEWSTREAM)
			slim_memory_free(plugin_instance->fNPInstance);
		else
			self->fState = SLIM_NPSTREAMINC_NEWSTREAM;
	} /* ST20 compiler does not like nested "if" without brackets */
#else
		slim_memory_free(plugin_instance->fNPInstance);
#endif
	slim_memory_free(plugin_instance->fNPWindow);
	if (plugin_instance->fAttr)
		slim_memory_free(plugin_instance->fAttr);
	if (plugin_instance->fArgn)
		slim_memory_free(plugin_instance->fArgn);
	if (plugin_instance->fArgv)
		slim_memory_free(plugin_instance->fArgv);
	if (plugin_instance->fNDCObject)
		TNSPlugin_DeleteNDCObject(self, plugin_instance->fNDCObject);
	pix = TNSPlugin_FirstChild(self, plugin_instance->fNDCObjectList);
	while(pix) {
		next_pix = TNSPlugin_NextItem(self, pix);
		TNSPlugin_DeleteNDCObject(self, pix);
		pix = next_pix;
	}
	TNSPlugin_RemoveItem(self, plugin_instance->fNDCObjectList);
	TNSPlugin_UnlocateItem(self, in_pix);
	TNSPlugin_RemoveItem(self, in_pix);
}

static slim_bool
TNSPlugin_CompatFlag(TNSPlugin *self, slim_pix in_pix)
{
	TNSPlugin_Class *plugin_class;
	TNSPlugin_Instance *plugin_instance;
	slim_pix plugin_class_pix;
	slim_bool b;

	plugin_class_pix = TNSPlugin_ParentItem(self, in_pix);
	plugin_instance = TNSPlugin_LocateItem(self, in_pix);
	plugin_class = TNSPlugin_LocateItem(self, plugin_class_pix);
	if (plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_NF3_WINDOW)
		b = slim_false; /* nf3 compatible window */
	else if (plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_NETSCAPE_WINDOW)
		b = slim_true; /* netscape compatible window */
	else if (plugin_class->fDLLName)
		b = slim_true; /* netscape compatible window */
	else
		b = slim_false; /* nf3 compatible window */
	TNSPlugin_UnlocateItem(self, plugin_class_pix);
	TNSPlugin_UnlocateItem(self, in_pix);
	return b;
}

static void
TNSPlugin_SetWindow(TNSPlugin *self, slim_pix in_pix, TAWSEmbedWindow in_embed, TAWSEmbedInfo *in_embed_info)
{
	TNSPluginInfo info;
	NPWindow *window;

	TNSPlugin_LockInfo(self, in_pix, slim_nil, &info);

	info.fInstance->fAWSEmbedWindow = in_embed;
	window = info.fInstance->fNPWindow;
	window->window = in_embed_info->fCompatWindow;
	window->x = 0;
	window->y = 0;
	window->width = info.fInstance->fWidth;
	window->height = info.fInstance->fHeight;
#ifdef SLIM_CONFIG_NSPLUGIN_UNIX
	window->ws_info = in_embed_info->fWSInfo;
#endif
	window->type = NPWindowTypeWindow;

	/* NPP_SetWindow() */
	SLIM_NSP_DP(("NPP_SetWindow(); %s", info.fClass->fNPMIMEType));
	(*info.fClass->fNPPFuncs.setwindow)(info.fNPP, window);

	TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
}

#ifndef SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS
static void
TNSPlugin_SetWindow2(TNSPlugin *self, slim_pix in_pix, TAWSPane in_awspane)
{
	TNSPluginInfo info;
	NPWindow *window;

	TNSPlugin_LockInfo(self, in_pix, slim_nil, &info);

	info.fInstance->fAWSEmbedWindow = slim_nil;
	window = info.fInstance->fNPWindow;
	window->window = (TAWSEmbedWindow)in_awspane;
	window->x = 0;
	window->y = 0;
	window->width = info.fInstance->fWidth;
	window->height = info.fInstance->fHeight;
#ifdef SLIM_CONFIG_NSPLUGIN_UNIX
	window->ws_info = slim_nil;
#endif
	window->type = NPWindowTypeDrawable;

	/* NPP_SetWindow() */
	SLIM_NSP_DP(("NPP_SetWindow(); %s", info.fClass->fNPMIMEType));
	(*info.fClass->fNPPFuncs.setwindow)(info.fNPP, window);

	TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
}
#else
#define TNSPlugin_SetWindow2(self, in_pix, in_awspane) ((void)0)
#endif /* !SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS */

static slim_bool
TNSPlugin_InitializeInstance(TNSPlugin *self, slim_pix in_pix)
{
	TNSPluginInfo info;
	slim_pix plugin_class_pix, type_pix;
	TPageEditor *editor;
	NPError err;
	TAWSEmbedInfo awsinfo;
	TAWSEmbedWindow embed_window;
	TAWSEmbedInterface *embedif;
	TNSPlugin_MIMEType *type;
	uint16 mode;

	TNSPlugin_LockInfo(self, in_pix, slim_nil, &info);

	if(info.fClass->fFlag & SLIM_NSPLUGIN_CLSFLG_CONSUME_STREAM){
		info.fInstance->fFlag |= SLIM_NSPLUGIN_FLAG_CONSUME_STREAM;
	}

	embedif = info.fInstance->fBrowserPane->fBrowserWindow->fAWSEmbedInterface;

	plugin_class_pix = TNSPlugin_ParentItem(self, in_pix);
	if (TNSPlugin_FirstChild(self, plugin_class_pix) ==
		TNSPlugin_LastChild(self, plugin_class_pix)) {
		/* NP_Initialize(void) */
		SLIM_NSP_DP(("NP_Initialize(); %s", info.fClass->fNPMIMEType));
		if (!(*info.fClass->fClassInitProc)(self, plugin_class_pix, info.fClass))
			goto class_err;
	}

	/* NPP_New() */
	SLIM_NSP_DP(("NPP_New(); %s", info.fClass->fNPMIMEType));
	/* Ugh!: */
	type_pix = TNSPlugin_FirstMIMEType(self, plugin_class_pix);
	if (type_pix == slim_pix_nil) {
		SLIM_TRACE();
		goto class_err;
	}
	type = TNSPlugin_LockItem(self, type_pix);
	if (info.fInstance->fBrowserPane->fPageDepot.fFlag & SLIM_DEPOT_BY_ANYPARSER)
		mode = NP_FULL;
	else
		mode = NP_EMBED;
	info.fInstance->fFlag |= SLIM_NSPLUGIN_FLAG_STARTED;

#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	if (self->fSavedInstance != slim_nil) {
		slim_memcpy(self->fSavedInstance, info.fNPP, sizeof(NPP_t));
		slim_memory_free(info.fNPP);
		info.fNPP = (NPP) self->fSavedInstance;
		info.fInstance->fNPInstance = (NPP) self->fSavedInstance;
		
		if (info.fClass->fNPPFuncs.attributechange)
			info.fClass->fNPPFuncs.attributechange(info.fNPP, NP_ACFINISHED);
		mode |= NP_ATTRIBUTECHANGE;
		
		err = (*info.fClass->fNPPFuncs.newp)((NPMIMEType)TFixedString_Lock(type->fMIMEType), info.fNPP,
			mode, (uint16)info.fInstance->fArgc, (char**)info.fInstance->fArgn,
			(char**)info.fInstance->fArgv, slim_nil);
		self->fAttributeChanging = slim_false; 
	}
	else
	{
		slim_char* mtype;
		info.fNPP->pdata = slim_nil;
		mtype = TFixedString_Lock(type->fMIMEType);
		/* tag name video or object */
		err = (*info.fClass->fNPPFuncs.newp)((NPMIMEType)mtype, info.fNPP,
			mode, (uint16)info.fInstance->fArgc, (char**)info.fInstance->fArgn,
			(char**)info.fInstance->fArgv, slim_nil);
	}
#else
#ifndef SLIM_CONFIG_USE_HBBTV
	info.fNPP->pdata = slim_nil;
#endif
	err = (*info.fClass->fNPPFuncs.newp)((NPMIMEType)TFixedString_Lock(type->fMIMEType), info.fNPP,
		mode, (uint16)info.fInstance->fArgc, (char**)info.fInstance->fArgn,
		(char**)info.fInstance->fArgv, slim_nil);
#endif  // SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	TFixedString_Unlock(type->fMIMEType);
	TNSPlugin_UnlockItem(self, type_pix);

	if (err != NPERR_NO_ERROR)
		goto instance_err;

	if (info.fInstance->fHidden) {
		/* nop */
	} else if (info.fInstance->fFlag & SLIM_NSPLUGIN_FLAG_WINDOWLESS) {
		TNSPlugin_SetWindow2(self, in_pix, TBrowserPane_AWSPane(info.fInstance->fBrowserPane));
	} else {
		/* new window */
		editor = &info.fInstance->fBrowserPane->fPageLayout.fPageEditor;
		awsinfo.fFullScreen = (mode == NP_FULL) ? slim_true : slim_false;
		awsinfo.fNetscapeCompat = TNSPlugin_CompatFlag(self, in_pix);
		SLIM_LOG_FUNCENTER(AWSE, NewWindow, 0, ("width=%d height=%d", info.fInstance->fWidth, info.fInstance->fHeight));
		embed_window = (*embedif->fNewWindowProc)(editor->fAWSPane,
			info.fInstance->fWidth, info.fInstance->fHeight, editor->fPane, in_pix, &awsinfo);
		SLIM_LOG_FUNCEXIT(("ret=%d", embed_window));
		if (embed_window) {
			TNSPlugin_SetWindow(self, in_pix, embed_window, &awsinfo);
		} else {
			TBrowser_PostError(info.fInstance->fBrowserPane->fBrowserWindow->fApp,
				SLIM_BROWSER_ERROR_TYPE_APP, slim_nil, SLIM_BROWSER_ERROR_NOMEMORY_AWS,
				slim_nil, SLIM_BROWSER_ERROR_AWS_EMBEDWINDOW);
		}
	}

	TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
	return slim_true;

instance_err:
	if (TNSPlugin_FirstChild(self, plugin_class_pix) ==
		TNSPlugin_LastChild(self, plugin_class_pix)) {
		/* NP_Shutdown(void) */
		SLIM_NSP_DP(("NP_Shutdown(); %s", info.fClass->fNPMIMEType));
		(*info.fClass->fClassFinProc)(self, plugin_class_pix, info.fClass);
	}
class_err:
	info.fInstance->fFlag |= SLIM_NSPLUGIN_FLAG_INHIBIT_START|SLIM_NSPLUGIN_FLAG_DORMANT;
	TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
	return slim_false;
}

static void
TPageDepot_StartPrimaryNPStreamProgress(TPageDepot *self, slim_pix in_page_embed_pix)
{
	slim_pix stream_pix, instance_pix;
	TPageEmbed *page_embed;
	TPageInclusion_NPStream *inclusion_npstream;

	page_embed = TPageDepot_LocateItem(self, in_page_embed_pix);
	instance_pix = page_embed->fPluginPix;
	stream_pix = page_embed->fNPStreamInclusionPix;
	TPageDepot_UnlocateItem(self, in_page_embed_pix);

	if (stream_pix) {
		inclusion_npstream = TPageDepot_LocateItem(self, stream_pix);
		SLIM_ASSERT(!inclusion_npstream->fNPInstancePix || instance_pix == inclusion_npstream->fNPInstancePix);
		inclusion_npstream->fNPInstancePix = instance_pix;
		TPageDepot_UnlocateItem(self, stream_pix);
	}
}

slim_int
TNSPlugin_StartInstance(TNSPlugin *self, slim_pix in_class_pix, slim_pix in_type_pix,
	TString in_classid, slim_pix in_instance_pix)
{
	TNSPlugin_Instance *plugin_instance;
	TPageInclusion_NPStream *inclusion;
	TNSPlugin_MIMEType *type;
	slim_char *str;
	slim_int err, type_id, len;
	TURLString url;
	TPageDepot *depot;
	slim_pix element_pix, event_target_pix, stream_pix, page_embed_pix;
	TPageEditor *editor;
	TEditorItem_Element *element;
	TPageEventTarget *event_target;
	TNSPlugin_Class *plugin_class;
	TPageEmbed *page_embed;

	plugin_instance = TNSPlugin_LockItem(self, in_instance_pix);
	if (plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_DORMANT) {
		TNSPlugin_UnlockItem(self, in_instance_pix);
		return SLIM_E_INVAL;
	}
	depot = TBrowserPane_PageDepot(plugin_instance->fBrowserPane);
	if (!(plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_POST_START)) {
		if (in_type_pix != slim_pix_nil) {
			type = TNSPlugin_LocateItem(self, in_type_pix);
			str = TFixedString_Lock(type->fMIMEType);
			len = TFixedString_Length(type->fMIMEType);
			type_id = MIMEInfo_IDFindSS(&self->fBrowser->fMIMEInfoClass, str, len);
			TFixedString_Unlock(type->fMIMEType);
			TNSPlugin_UnlocateItem(self, in_type_pix);
		} else {
			type_id = SLIM_MIME_UNCERTAIN;
		}
		page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
		stream_pix = page_embed->fNPStreamInclusionPix;
		TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);
		url = slim_nil;
		if (stream_pix) {
			inclusion = TPageDepot_LocateItem(depot, stream_pix);
			url = inclusion->fBase.fRequestURL;
			TPageDepot_UnlocateItem(depot, stream_pix);
		}

		plugin_class = TNSPlugin_LockItem(self, in_class_pix);
		if (!TBrowser_PostStartPlugin(self->fBrowser, self, in_class_pix, in_instance_pix, plugin_instance->fBrowserPane, type_id, in_classid, url, plugin_class->fName, plugin_class->fDescription))
			plugin_instance->fFlag |= SLIM_NSPLUGIN_FLAG_POST_START|SLIM_NSPLUGIN_FLAG_INHIBIT_START;
		else 
			plugin_instance->fFlag |= SLIM_NSPLUGIN_FLAG_POST_START;
		TNSPlugin_UnlockItem(self, in_class_pix);
	}
	if (plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_INHIBIT_START)
		err = SLIM_E_INVAL;
	else if (plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_PERMIT_START) {
		element_pix = TNSPlugin_ElementPix(self, in_instance_pix, &editor);
		if (element_pix) {
			element = TPageEditor_LocateItem(editor, element_pix);
			event_target_pix = element->fEventTarget;
			TPageEditor_UnlocateItem(editor, element_pix);
			if (event_target_pix) {
				event_target = TPageDepot_LocateItem(depot, event_target_pix);
				event_target->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_DISABLED;
				TPageDepot_UnlocateItem(depot, event_target_pix);
			}
			err = SLIM_E_OK;
		} else {
			err = SLIM_E_GENERIC;
		}
	} else {
		err = SLIM_E_WOULDBLOCK;
	}
	TNSPlugin_UnlockItem(self, in_instance_pix);

	if (err == SLIM_E_OK) {
		TNSPlugin_ChainChildLast(self, in_class_pix, in_instance_pix);
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
		if (self->fAttributeChanging) 
			TPageDepot_RestoreCallback(depot);
#endif
		if (!TNSPlugin_InitializeInstance(self, in_instance_pix)) {
			TNSPlugin_ChainChildLast(self, TNSPlugin_UncertainClass(self), in_instance_pix);
			return SLIM_E_GENERIC;
		}
		plugin_instance = TNSPlugin_LocateItem(self, in_instance_pix);
		page_embed_pix = plugin_instance->fPageEmbedPix;
		TNSPlugin_UnlocateItem(self, in_instance_pix);
		TPageDepot_StartPrimaryNPStreamProgress(depot, page_embed_pix);
		return SLIM_E_OK;
	} else if (err != SLIM_E_WOULDBLOCK) {
		plugin_instance->fFlag |= SLIM_NSPLUGIN_FLAG_DORMANT;
	}
	return err;
}

slim_int
TNSPlugin_NewInstance(TNSPlugin *self, TBrowserPane *in_browser_pane,
	slim_pix in_page_embed_pix, TPageEmbedInfo *in_info, slim_pix *out_pix)
{
	TPageDepot *depot = TBrowserPane_PageDepot(in_browser_pane);
	slim_pix plugin_class_pix, pix, type_pix, stream_pix;
	slim_int err;
	TString classid;
	TPageEmbed *page_embed;
	TNSPlugin_Instance *plugin_instance;
	TPageInclusion_NPStream *inclusion;

	*out_pix = slim_pix_nil;

	/*what if the plugin already exists; copied from SVNRev. 12624*/
	/*-----------------------------------------*/
	plugin_class_pix = TNSPlugin_FindClass(self, &in_info->fType, &in_info->fClassID, &in_info->fSrc, &type_pix);
	if (plugin_class_pix)
	{
		pix = TNSPlugin_FirstChild(self, plugin_class_pix);
		while(pix) {
			plugin_instance = TNSPlugin_LockItem(self, pix);
			if (in_page_embed_pix == plugin_instance->fPageEmbedPix)
			{
				/* This should happen only in case of re-format*/
				/* Should we care about detailed info ? */
				TNSPlugin_UnlockItem(self, pix);
				*out_pix = pix;
				return SLIM_E_OK;
			}
			TNSPlugin_UnlockItem(self, pix);
			pix = TNSPlugin_NextItem(self, pix);
		}
	}
	/*-----------------------------------------*/
	pix = TNSPlugin_NewInstanceX(self, in_browser_pane, in_info);
	if (!pix)
		return SLIM_E_NOMEM;
	TNSPlugin_ChainChildLast(self, TNSPlugin_UncertainClass(self), pix);
	TNSPlugin_SetPageEmbedPix(self, pix, in_page_embed_pix);
	stream_pix = TPageDepot_FindPrimaryNPStream(depot, in_page_embed_pix);
	page_embed = TPageDepot_LocateItem(depot, in_page_embed_pix);
	page_embed->fPluginPix = pix;
	page_embed->fNPStreamInclusionPix = stream_pix;
	TPageDepot_UnlocateItem(depot, in_page_embed_pix);

	plugin_class_pix = TNSPlugin_FindClass(self, &in_info->fType, &in_info->fClassID, &in_info->fSrc, &type_pix);
	if (plugin_class_pix) {
		if (!type_pix) {
			classid = String_NewSS(in_info->fClassID.s, in_info->fClassID.len);
			if (!classid) {
				TNSPlugin_DeleteInstanceX(self, pix);
				return SLIM_E_NOMEM;
			}
		} else {
			classid = slim_nil;
		}
		err = TNSPlugin_StartInstance(self, plugin_class_pix, type_pix, classid, pix);
		if (classid)
			TString_Delete(classid);
		if (err != SLIM_E_OK && err != SLIM_E_WOULDBLOCK) {
			TNSPlugin_DeleteInstanceX(self, pix);
			return err;
		}
	} else {
		TPageDepot_StartPrimaryNPStreamProgress(depot, in_page_embed_pix);
		plugin_instance = TNSPlugin_LocateItem(self, pix);
		if (stream_pix != slim_pix_nil) {
			inclusion = TPageDepot_LocateItem(depot, stream_pix);
			if (inclusion->fStreamFlag & (SLIM_NPSTREAMINC_FLAG_ERROR|SLIM_NPSTREAMINC_FLAG_BREAK)) {
				plugin_instance->fFlag |= SLIM_NSPLUGIN_FLAG_DORMANT;
			}
			TPageDepot_UnlocateItem(depot, stream_pix);
		} else {
			plugin_instance->fFlag |= SLIM_NSPLUGIN_FLAG_DORMANT;
		}
		TNSPlugin_UnlocateItem(self, pix);
	}
	*out_pix = pix;
	return SLIM_E_OK;
}

/* Before calling TNSPlugin_DeleteInstance(), streams must be destroied. */

void
TNSPlugin_DeleteInstance(TNSPlugin *self, slim_pix in_pix)
{
	TNSPluginInfo info;
	slim_pix plugin_class_pix;
	TNSPlugin_Class *plugin_class;
	NPSavedData *save = slim_nil;
	TAWSEmbedInterface *embedif;

	plugin_class_pix = TNSPlugin_ParentItem(self, in_pix);

	/* NPP_Destroy() */
	TNSPlugin_LockInfo(self, in_pix, slim_nil, &info);
	embedif = info.fInstance->fBrowserPane->fBrowserWindow->fAWSEmbedInterface;
	SLIM_NSP_DP(("NPP_Destroy(); %s", info.fClass->fNPMIMEType));
#ifdef STB_PATCHES_194		
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	if (!self->fAttributeChanging)
#endif
#endif	
	(*info.fClass->fNPPFuncs.destroy)(info.fNPP, &save);
	info.fInstance->fFlag |= SLIM_NSPLUGIN_FLAG_DORMANT;
	if (info.fInstance->fAWSEmbedWindow) {
		SLIM_LOG_FUNCENTER(AWSE, DeleteWindow, info.fInstance->fAWSEmbedWindow, (""));
		(*embedif->fDeleteWindowProc)(info.fInstance->fAWSEmbedWindow);
		SLIM_LOG_FUNCEXIT((""));
	}
	TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
	TNSPlugin_DeleteInstanceX(self, in_pix);
	if (save) {
		if (save->buf)
			NPN_MemFree(save->buf);
		NPN_MemFree(save);
	}
	if (!TNSPlugin_FirstChild(self, plugin_class_pix)) {
		plugin_class = TNSPlugin_LockItem(self, plugin_class_pix);
		/* NP_Shutdown(void) */
		SLIM_NSP_DP(("NP_Shutdown(); %s", plugin_class->fNPMIMEType));
		(*plugin_class->fClassFinProc)(self, plugin_class_pix, plugin_class);
		TNSPlugin_UnlockItem(self, plugin_class_pix);
	}
}

void
TNSPlugin_ResizeWindow(TNSPlugin *self, slim_pix in_pix, slim_int in_width, slim_int in_height)
{
	TNSPluginInfo info;
	NPWindow *window;
	TAWSEmbedInterface *embedif;
	TAWSPane awspane;
	TAWSEmbedWindow embed_window;

	if (!in_pix)
		return;
	info.fInstance = TNSPlugin_LockItem(self, in_pix);
	info.fInstance->fWidth = in_width;
	info.fInstance->fHeight = in_height;
	TNSPlugin_UnlockItem(self, in_pix);

	if (TNSPlugin_IsUncertainClass(self, in_pix))
		return;

	TNSPlugin_LockInfo(self, in_pix, slim_nil, &info);
	embedif = info.fInstance->fBrowserPane->fBrowserWindow->fAWSEmbedInterface;
	awspane = info.fInstance->fBrowserPane->fAWSPane;
	embed_window = info.fInstance->fAWSEmbedWindow;
	if (embed_window) {
		SLIM_LOG_FUNCENTER(AWSE, ResizeWindow, embed_window, ("width=%d height=%d", info.fInstance->fWidth, info.fInstance->fHeight));
		(*embedif->fResizeWindowProc)(awspane, embed_window, info.fInstance->fWidth, info.fInstance->fHeight);
		SLIM_LOG_FUNCEXIT((""));
	}
	if (embed_window || info.fInstance->fFlag & SLIM_NSPLUGIN_FLAG_WINDOWLESS) {
		/* SLIM_NSPLUGIN_FLAG_WINDOWLESS is set and this is not uncertain
		   class, setwindow is already called. */
		window = info.fInstance->fNPWindow;
		window->width = info.fInstance->fWidth;
		window->height = info.fInstance->fHeight;
		(*info.fClass->fNPPFuncs.setwindow)(info.fNPP, window);
	}
	TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
}

TAWSEmbedWindow
TNSPlugin_Window(TNSPlugin *self, slim_pix in_pix)
{
	TAWSEmbedWindow embed_window;
	TNSPlugin_Instance *plugin_instance;

	plugin_instance = TNSPlugin_LocateItem(self, in_pix);
	embed_window = plugin_instance->fAWSEmbedWindow;
	TNSPlugin_UnlocateItem(self, in_pix);
	return embed_window;
}

void
TNSPlugin_SetInstanceFlag(TNSPlugin *self, slim_pix in_pix, slim_int in_flag)
{
	TNSPlugin_Instance *plugin_instance;

	plugin_instance = TNSPlugin_LocateItem(self, in_pix);
	plugin_instance->fFlag |= in_flag;
	TNSPlugin_UnlocateItem(self, in_pix);
}

void
TNSPlugin_InstanceSize(TNSPlugin *self, slim_pix in_pix, slim_int *out_width, slim_int *out_height)
{
	TNSPlugin_Instance *plugin_instance;

	if (!in_pix) {
		*out_width = 0;
		*out_height = 0;
		return;
	}

	plugin_instance = TNSPlugin_LocateItem(self, in_pix);
	*out_width = plugin_instance->fWidth;
	*out_height = plugin_instance->fHeight;
	TNSPlugin_UnlocateItem(self, in_pix);
}

slim_bool
TNSPlugin_InstanceRect(TNSPlugin *self, slim_pix in_pix, TRect *out_rect, TPageEditor **out_editor)
{
	TPageEditor *editor;
	TEditorItem_Embed *embed;
	slim_pix box_pix;

	box_pix = TNSPlugin_EmbedPix(self, in_pix, &editor);
	if (box_pix == slim_pix_nil)
		return slim_false;

	embed = TPageEditor_LocateItem(editor, box_pix);
	*out_rect = embed->fInnerRect;
	TRect_Offset(out_rect, embed->fRect.fX, embed->fRect.fY);
	TPageEditor_OffsetRectAsRelativeInline(editor, embed->fInline, out_rect);
	TPageEditor_UnlocateItem(editor, box_pix);
	TPageEditor_TransCoordToDoc(editor, TPageEditor_ParentItem(editor, box_pix), &out_rect->fX, &out_rect->fY);
	if (out_editor != slim_nil) {
		*out_editor = editor;
	}
	return slim_true;
}

static slim_bool
TNSPlugin_InstanceRectOfViewport(TNSPlugin *self, slim_pix in_pix, TRect *out_rect)
{
	TPageEditor *editor;

	if (!TNSPlugin_InstanceRect(self, in_pix, out_rect, &editor)) {
		return slim_false;
	}

	TRect_Offset(out_rect, -editor->fPageLayout->fDisplayLeft, -editor->fPageLayout->fDisplayTop);
	return slim_true;
}

void
TNSPlugin_InvalRectInstance(TNSPlugin *self, slim_pix in_pix)
{
	TNSPlugin_Instance *plugin_instance;
	TRect rect;
	TBrowserPane *pane;

	if (TNSPlugin_InstanceRectOfViewport(self, in_pix, &rect)) {
		plugin_instance = TNSPlugin_LocateItem(self, in_pix);
		pane = plugin_instance->fBrowserPane;
		TNSPlugin_UnlocateItem(self, in_pix);
		TBrowserPane_AWSInvalRect(pane, &rect);
	}
}

void
TNSPlugin_SetPageEmbedPix(TNSPlugin *self, slim_pix in_instance_pix, slim_pix in_page_embed_pix)
{
	TNSPlugin_Instance *plugin_instance;

	plugin_instance = TNSPlugin_LocateItem(self, in_instance_pix);
	plugin_instance->fPageEmbedPix = in_page_embed_pix;
	TNSPlugin_UnlocateItem(self, in_instance_pix);
}

slim_bool
TNSPlugin_IsWindowLess(TNSPlugin *self, slim_pix in_pix)
{
	TNSPlugin_Instance *instance;
	slim_bool result;
	instance = TNSPlugin_LocateItem(self, in_pix);
	result = instance->fFlag & SLIM_NSPLUGIN_FLAG_WINDOWLESS;
	TNSPlugin_UnlocateItem(self, in_pix);
	return result;
}

slim_bool
TNSPlugin_HandleEvent(TNSPlugin *self, slim_pix in_pix, TAWSEvent *in_event)
{
	TNSPluginInfo info;
	int16 b = slim_false;
	slim_pix element_pix, event_target_pix;
	TEditorItem_Element *element;
	TPageEditor *editor;

	element_pix = TNSPlugin_ElementPix(self, in_pix, &editor);
	if (in_event->fType == SLIM_EVENT_MOUSEDOWN) {
		if (element_pix == slim_pix_nil)
			return slim_false;
		element = TPageEditor_LocateItem(editor, element_pix);
		event_target_pix = element->fEventTarget;
		TPageEditor_UnlocateItem(editor, element_pix);
		TBrowserWindow_SetFocus(editor->fPane->fBrowserWindow, editor->fPane, event_target_pix);
	}

	TNSPlugin_LockInfo(self, in_pix, slim_nil, &info);
	/* NPP_HandleEvent() */
	SLIM_NSP_DP(("NPP_HandleEvent(); %s", info.fClass->fNPMIMEType));
#ifdef STB_PATCHES_194
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	if (!self->fAttributeChanging)
#endif
#endif
	if (info.fClass->fNPPFuncs.event) {
		b = (*info.fClass->fNPPFuncs.event)(info.fNPP, in_event);
		if (!b) {
			TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
			return slim_false;
		}
		TNSPlugin_UpdateCursor(self, in_pix, (in_event->fType == SLIM_EVENT_MOUSEMOVE));
	}
	TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);

	if (in_event->fType != SLIM_EVENT_PAINT) {
		TPageEditor_NotifyPluginUIEvent(editor, in_event, in_pix);
	}
	return slim_true;
}

slim_bool
TNSPlugin_HandleEvent2(TNSPlugin *self, slim_pix in_pix, TAWSEvent *in_event, slim_bool in_viewport_origin)
{
	TNSPluginInfo info;
	int16 b = slim_false;
	TAWSEvent temp_event;
	NPWindow *npwindow;

	TNSPlugin_LockInfo(self, in_pix, slim_nil, &info);
	if (in_viewport_origin) {
		slim_memcpy(&temp_event, in_event, sizeof (TAWSEvent));
		npwindow = info.fInstance->fNPWindow;
		temp_event.fX -= npwindow->x;
		temp_event.fY -= npwindow->y;
		in_event = &temp_event;
	}
	/* NPP_HandleEvent() */
	SLIM_NSP_DP(("NPP_HandleEvent(); %s", info.fClass->fNPMIMEType));
#ifdef STB_PATCHES_194		
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	if (!self->fAttributeChanging)
#endif
#endif
	if (info.fClass->fNPPFuncs.event) {
		b = (*info.fClass->fNPPFuncs.event)(info.fNPP, in_event);
		if (!b) {
			TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
			return slim_false;
		}
		TNSPlugin_UpdateCursor(self, in_pix, (in_event->fType == SLIM_EVENT_MOUSEMOVE));
	}
	TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);

	return slim_true;
}

#ifdef SLIM_CONFIG_USE_MEDIA
static slim_bool
TNSPlugin_IsMediaPluginInstance(TNSPlugin *self, slim_pix in_pix)
{
	TNSPluginInfo info;

	TNSPlugin_LockInfo(self, in_pix, slim_nil, &info);
	if (!(info.fClass->fFlag & SLIM_NSPLUGIN_CLSFLG_MEDIA_PLUGIN)) {
		TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
		return slim_false;
	}
	TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);

	return slim_true;
}

static slim_bool
TNSPlugin_IsPluginInstanceReady(TNSPlugin *self, slim_pix in_pix)
{
	TNSPlugin_Instance *instance;

	instance = TNSPlugin_LocateItem(self, in_pix);
	if ((instance->fFlag & (SLIM_NSPLUGIN_FLAG_POST_START|SLIM_NSPLUGIN_FLAG_PERMIT_START|SLIM_NSPLUGIN_FLAG_INHIBIT_START))
		== SLIM_NSPLUGIN_FLAG_POST_START) {
		TNSPlugin_UnlocateItem(self, in_pix);
		return slim_false;
	}
	TNSPlugin_UnlocateItem(self, in_pix);
	
	return slim_true;
}




#endif /* SLIM_CONFIG_USE_MEDIA */

slim_int
TNSPlugin_Progress(TNSPlugin *self)
{
	slim_pix pix, plugin_class_pix, object_pix, next_pix;
	TNSPlugin_Instance *plugin_instance;
	slim_int tick, flag;
	TNSPlugin_NDCObject *object;

	plugin_class_pix = TNSPlugin_FirstCertainClass(self);
	while(plugin_class_pix) {
		SLIM_LOG_MSG(("plugin_class_pix %d", plugin_class_pix));
		pix = TNSPlugin_FirstChild(self, plugin_class_pix);
		while(pix) {
			plugin_instance = TNSPlugin_LockItem(self, pix);
			SLIM_LOG_MSG(("plugin_instance %d", plugin_instance));
			if (plugin_instance->fTimerProc) {
				tick = slimGetTickCount();
				if ((plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_IOSLEEP) ||
					(plugin_instance->fExpire - tick <= 0)){
					/* slim_embed_timer_proc() */
					SLIM_NSP_DP(("slim_embed_timer_proc()"));
					if (!(plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_IOSLEEP))
						plugin_instance->fExpire = tick + plugin_instance->fHZ;
					plugin_instance->fNPInstance->ndata = plugin_instance;
					SLIM_LOG_FUNCENTER(TNSPlugin_Instance, TimerProc, plugin_instance->fNPInstance, (""));
					(*plugin_instance->fTimerProc)(plugin_instance->fNPInstance);
					SLIM_LOG_FUNCEXIT((""));
					TNSPlugin_UpdateCursor(self, pix, slim_false);
				}
			}
			if (plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_NDCOBJECT_DELETED) {
				SLIM_LOG_MSG(("plugin_instance(%d)->fFlag & SLIM_NSPLUGIN_FLAG_NDCOBJECT_DELETED", plugin_instance));
				object_pix = TNSPlugin_FirstChild(self, plugin_instance->fNDCObjectList);
				while(object_pix) {
					next_pix = TNSPlugin_NextItem(self, object_pix);
					object = TNSPlugin_LocateItem(self, object_pix);
					flag = object->fFlag;
					TNSPlugin_UnlocateItem(self, object_pix);
					if (flag & SLIM_NSPLUGIN_NDCOBJ_DISABLE)
						TNSPlugin_DeleteNDCObject(self, object_pix);
					object_pix = next_pix;
				}
				plugin_instance->fFlag &= ~SLIM_NSPLUGIN_FLAG_NDCOBJECT_DELETED;
			}

			TNSPlugin_UnlockItem(self, pix);
			pix = TNSPlugin_NextItem(self, pix);
		}
		plugin_class_pix = TNSPlugin_NextItem(self, plugin_class_pix);
	}
	return SLIM_INT_MAX;
}


slim_int
TNSPlugin_CalcSleepTime(TNSPlugin *self)
{
	slim_pix pix, plugin_class_pix;
	TNSPlugin_Instance *plugin_instance;
	slim_int sleep, min_sleep, tick;

	min_sleep = SLIM_INT_MAX;
	tick = slimGetTickCount();
	plugin_class_pix = TNSPlugin_FirstCertainClass(self);
	while(plugin_class_pix) {
		pix = TNSPlugin_FirstChild(self, plugin_class_pix);
		while(pix) {
			plugin_instance = TNSPlugin_LocateItem(self, pix);
			if (plugin_instance->fTimerProc && !(plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_IOSLEEP)) {
				sleep = plugin_instance->fExpire - tick;
				if (sleep <= 0) {
					TNSPlugin_UnlocateItem(self, pix);
					return 0;
				}
				if (min_sleep > sleep)
					min_sleep = sleep;
			}
			TNSPlugin_UnlocateItem(self, pix);
			pix = TNSPlugin_NextItem(self, pix);
		}
		plugin_class_pix = TNSPlugin_NextItem(self, plugin_class_pix);
	}
	return min_sleep;
}

void
TPageDepot_HidePageEmbed(TPageDepot *self, slim_pix in_pix)
{
	TNSPlugin *plugin;
	TAWSEmbedInterface *embedif;
	TNSPlugin_Instance *plugin_instance;
	TPageEmbed *embed;
	TPageEditor *editor;

	if (in_pix == slim_pix_nil)
		return;

	embed = TPageDepot_LockItem(self, in_pix);
	if (embed->fPluginPix){
		editor = TPageDepot_PageEditor(self);
		if (editor->fCursorPluginPix == embed->fPluginPix) {
			TPageEditor_ClearCursorContextShape(editor);
		}

		plugin = TPageEditor_NSPlugin(TPageDepot_PageEditor(self));
		plugin_instance = TNSPlugin_LockItem(plugin, embed->fPluginPix);

		embedif = plugin_instance->fBrowserPane->fBrowserWindow->fAWSEmbedInterface;
		if (plugin_instance->fAWSEmbedWindow) {
			SLIM_LOG_FUNCENTER(AWSE, ShowWindow, plugin_instance->fAWSEmbedWindow, ("false"));
			(*embedif->fShowWindowProc)(plugin_instance->fBrowserPane->fAWSPane, slim_nil,
										plugin_instance->fAWSEmbedWindow, slim_false);
			SLIM_LOG_FUNCEXIT((""));
		}
		embed->fEmbedFlag &= ~SLIM_PAGEEMBED_FLAG_VISIBLE_VIEWABLE;
		TNSPlugin_UnlockItem(plugin, embed->fPluginPix);
	}
	TPageDepot_UnlockItem(self, in_pix);
}

void
TPageDepot_HidePageEmbeds(TPageDepot *self)
{
	TNSPlugin *plugin;
	TNSPlugin_Instance *plugin_instance;
	TDepotTree *tree;
	TDepotTreeVisit visit;
	TPageEmbed *embed;
	TAWSEmbedInterface *embedif;
	TPageOutline *outline;
	TOutlineItem_Element *item;
	TPageEditor *editor;
	TPageLayout *layout;
	TRect r;
	slim_pix element_pix, inline_pix;

	outline = TPageDepot_PageOutline(self);
	editor = TPageDepot_PageEditor(self);
	layout = editor->fPageLayout;
	TPageLayout_ContentRect(layout, &r);
	TRect_Offset(&r, layout->fDisplayLeft, layout->fDisplayTop);
	plugin = TPageEditor_NSPlugin(TPageDepot_PageEditor(self));
	tree = &self->fTree;
	if (TDepotTree_BeginVisit(tree, self->fPageEmbedList, &visit)){
		for (embed = TDepotTree_VisitFirstChild(tree, &visit); embed; embed = TDepotTree_VisitNext(tree, &visit)){
			if (embed->fPluginPix != slim_pix_nil
				&& embed->fOutlinePix != slim_pix_nil
				&& (embed->fEmbedFlag & SLIM_PAGEEMBED_FLAG_VISIBLE_VIEWABLE)) {
				item = TPageOutline_LocateItem(outline, embed->fOutlinePix);
				element_pix = item->fEditorElement;
				TPageOutline_UnlocateItem(outline, embed->fOutlinePix);
				if (element_pix != slim_pix_nil) {
					inline_pix = TPageEditor_ElementBoxPix(editor, element_pix);
					if (inline_pix == slim_pix_nil
						|| !TPageEditor_ChildIsViewable(editor, inline_pix, &r)) {
						plugin_instance = TNSPlugin_LockItem(plugin, embed->fPluginPix);
						if (plugin_instance->fAWSEmbedWindow) {
							embedif = plugin_instance->fBrowserPane->fBrowserWindow->fAWSEmbedInterface;
							SLIM_LOG_FUNCENTER(AWSE, ShowWindow, plugin_instance->fAWSEmbedWindow, ("false"));
							(*embedif->fShowWindowProc)(self->fPane->fAWSPane, slim_nil, plugin_instance->fAWSEmbedWindow, slim_false);
							SLIM_LOG_FUNCEXIT((""));
						}
						embed->fEmbedFlag &= ~SLIM_PAGEEMBED_FLAG_VISIBLE_VIEWABLE;
						if (editor->fCursorPluginPix == embed->fPluginPix) {
							TPageEditor_ClearCursorContextShape(editor);
						}
						TNSPlugin_UnlockItem(plugin, embed->fPluginPix);
					}
				}
			}
		}
	}
	TDepotTree_EndVisit(tree, &visit);
}

/* stream */

slim_bool
TPageDepot_InitNPStream(TPageDepot *self, slim_pix in_incl_pix, slim_pix in_page_embed_pix, slim_int in_flag)
{
	slim_pix entry_pix, outline_pix;
	TPageInclusion_NPStream *inclusion_npstream;
	TPageNPStreamEntry *entry;
	TPageEmbed *page_embed;

	if(!TPageDepot_ChangeInclusionTypePix(self, in_incl_pix, SLIM_PAGEINCL_TYPE_NSP_STREAM))
		return slim_false;

	inclusion_npstream = TPageDepot_LockItem(self, in_incl_pix);
	inclusion_npstream->fNPInstancePix = slim_pix_nil;
	inclusion_npstream->fStreamFlag = (in_flag & SLIM_NPSTREAMINC_FLAG_PRIMARY);
	inclusion_npstream->fState = SLIM_NPSTREAMINC_NEWSTREAM;
	inclusion_npstream->fStreamType = NP_NORMAL;
	inclusion_npstream->fNPStream = slim_nil;
	inclusion_npstream->fWriteLength = 0;
	inclusion_npstream->fNotifyData = slim_nil;
	inclusion_npstream->fTmpFile = slim_pix_nil;
	inclusion_npstream->fStreamContent = slim_nil;
	inclusion_npstream->fPageEmbed = in_page_embed_pix;
	TPageDepot_UnlockItem(self, in_incl_pix);

	if (in_flag & SLIM_NPSTREAMINC_FLAG_PRIMARY) {
		page_embed = TPageDepot_LocateItem(self, in_page_embed_pix);
		outline_pix = page_embed->fOutlinePix;
		TPageDepot_UnlocateItem(self, in_page_embed_pix);
		if (outline_pix) {
			entry_pix = TPageDepot_NewItem(self, sizeof(TPageNPStreamEntry));
			if (entry_pix) {
				entry = TPageDepot_LocateItem(self, entry_pix);
				entry->fCommon.fType = SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY;
				entry->fCommon.fOutlinePix = outline_pix;
				entry->fPageEmbed = in_page_embed_pix;
				TPageDepot_UnlocateItem(self, entry_pix);
				TPageDepot_ChainChildLast(self, self->fImageEntryList, entry_pix);
			}
		}
	}
	return slim_true;
}

slim_pix
TPageDepot_FindPrimaryNPStream(TPageDepot *self, slim_pix in_page_embed_pix)
{
	TPageInclusion_NPStream *inclusion;
	slim_bool found;
	slim_pix pix;

	found = slim_false;
	pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (pix){
		inclusion = TPageDepot_LocateItem(self, pix);
		found = (inclusion->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_NSP_STREAM) &&
			(inclusion->fStreamFlag & SLIM_NPSTREAMINC_FLAG_PRIMARY) &&
			(inclusion->fPageEmbed == in_page_embed_pix);
		TPageDepot_UnlocateItem(self, pix);
		if (found)
			break;
		pix = TPageDepot_NextItem(self, pix);
	}
	return pix;
}

/* only for requesting "data" of object or "src" of embed */
slim_int
TPageDepot_RequestNPStreamX(TPageDepot *self, TURLString in_base, slim_char *in_url,
	slim_int in_url_len, slim_int in_mimetype, slim_pix in_page_embed_pix, slim_pix *out_pix)
{
	slim_int err, chset;
	slim_pix incl_pix;
	TContentRequest req;
	TBrowserPane *pane;	
	TURLString target_url;

	self->fFlag |= SLIM_DEPOT_PANEHAS_NSP_STREAM;
	incl_pix = slim_pix_nil;
	if (!TBrowserPane_EnableEmbed(self->fPane))
		return SLIM_E_OK;

	pane = TPageDepot_Pane(self);
	chset = TBrowserPane_InternalCharSet(pane);
	err = slim_www_make_html_url(in_base, in_url, in_url_len, chset, &pane->fClass->fBrowser->fURLSchemeInfoClass, pane, &target_url, &chset);
	if(err != SLIM_E_OK){
		if(err == SLIM_E_NOMEM)
			return SLIM_E_NOMEM;
		return SLIM_E_INVAL;
	}

	if (!(self->fFlag & SLIM_DEPOT_BY_ANYPARSER) &&
		URLSchemeInfo_CompareURL(TBrowser_URLSchemeInfoClass(TBrowserPane_Browser(self->fPane)),
			target_url, TBrowserPane_URL(self->fPane), SLIM_URLSS_CMP_ALL)) {
		err = SLIM_E_INVAL;
	}else{
		err = TContentRequest_I18NInitializeUS(
			&req, &TPageDepot_Browser(self)->fContentClass,
			SLIM_CONTENT_ASBINARY|SLIM_CONTENT_CACHE_INHERIT, SLIM_CONTENT_METHOD_GET, 
			TBrowserPane_URL(pane), target_url, chset, 
			pane->fContent);
	}
	TURLString_Delete(target_url);
	if(err != SLIM_E_OK){
		if(err == SLIM_E_NOMEM)
			return SLIM_E_NOMEM;
		return SLIM_E_INVAL;
	}

	err = TPageDepot_RequestInclusion(self, &req, SLIM_PAGEINCL_TYPE_NSP_STREAM, in_mimetype, SLIM_DEPOT_REQINCL_SHARE_CONT, &incl_pix);
	TContentRequest_Finalize(&req);

	switch(err){
	case SLIM_PAGEINCL_E_ERROR:
		return SLIM_E_NOMEM;
	case SLIM_PAGEINCL_E_INVAL:
		return SLIM_E_INVAL;
	case SLIM_PAGEINCL_E_NEW:
		if(!TPageDepot_InitNPStream(self, incl_pix, in_page_embed_pix, SLIM_NPSTREAMINC_FLAG_PRIMARY)){
			TPageDepot_TidyInclusionPix(self, incl_pix);
			TPageDepot_RemoveItem(self, incl_pix);
			return SLIM_E_INVAL;
		}
		break;
	case SLIM_PAGEINCL_E_FOUND:
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}
	
	*out_pix = incl_pix;
	return SLIM_E_OK;
}

slim_pix
TPageDepot_MakeNPStreamInclusion(TPageDepot *self, TURLString in_url, TContent in_cont, slim_pix in_page_embed_pix)
{
	slim_pix pix;
	slim_int err;

	self->fFlag |= SLIM_DEPOT_PANEHAS_NSP_STREAM;
	err = TPageDepot_NewInclusion(self, SLIM_PAGEINCL_TYPE_NSP_STREAM, in_url, in_cont, SLIM_PAGEINCL_FLAG_CONTENT_DONE, &pix);
	if(err != SLIM_E_OK)
		return slim_pix_nil;

	if(!TPageDepot_InitNPStream(self, pix, in_page_embed_pix, SLIM_NPSTREAMINC_FLAG_PRIMARY)){
		TPageDepot_TidyInclusionPix(self, pix);
		TPageDepot_RemoveItem(self, pix);
		return slim_pix_nil;
	}

	return pix;
}

slim_bool
TPageDepot_IsNPInclDisplayed(TPageDepot *self, slim_pix in_pix, slim_pix in_instance_pix, TRect *in_rect)
{
	TPageEditor *editor;
	TPageLayout *layout;
	TNSPlugin *plugin;
	TRect view_r, embed_r, dummy_r;

	if (in_instance_pix == slim_pix_nil)
		return slim_false;

	editor = TPageDepot_PageEditor(self);
	layout = editor->fPageLayout;
	if(in_rect){
		view_r = *in_rect;
	}else{
		TRect_SetXYWH(&view_r, 0, 0, TPageLayout_ViewPortWidth(layout), TPageLayout_ViewPortHeight(layout));
	}

	plugin = TPageEditor_NSPlugin(editor);
	if (!TNSPlugin_InstanceRectOfViewport(plugin, in_instance_pix, &embed_r))
		return slim_false;
	return TRect_IntersectRect(&view_r, &embed_r, &dummy_r);
}


slim_bool
TPageDepot_IsNPSInclDisplayed(TPageDepot *self, slim_pix in_pix, TPageInclusion_NPStream *in_incl, TRect *in_rect)
{
	return TPageDepot_IsNPInclDisplayed(self, in_pix, in_incl->fNPInstancePix, in_rect);
}

static void
TPageDepot_URLNotify(TPageDepot *self, TPageInclusion_NPStream *in_incl, NPReason in_reason)
{
	char *url;
	TNSPlugin *plugin;
	TNSPluginInfo info;
	TNSPlugin_Instance *plugin_instance;

	switch (in_reason) {
	case NPRES_DONE:
		in_incl->fStreamFlag |= SLIM_NPSTREAMINC_FLAG_AVAILABLE;
		break;
	case NPRES_NETWORK_ERR:
		in_incl->fStreamFlag |= SLIM_NPSTREAMINC_FLAG_ERROR;
		break;
	case NPRES_USER_BREAK:
		in_incl->fStreamFlag |= SLIM_NPSTREAMINC_FLAG_BREAK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	plugin = TPageEditor_NSPlugin(TPageDepot_PageEditor(self));
	if ((in_incl->fStreamFlag & SLIM_NPSTREAMINC_FLAG_PRIMARY) &&
		(in_incl->fStreamFlag & (SLIM_NPSTREAMINC_FLAG_ERROR|SLIM_NPSTREAMINC_FLAG_BREAK))) {
		if (in_incl->fNPInstancePix != slim_pix_nil) {
			plugin_instance = TNSPlugin_LocateItem(plugin, in_incl->fNPInstancePix);
			if (!(plugin_instance->fFlag & (SLIM_NSPLUGIN_FLAG_POST_START|SLIM_NSPLUGIN_FLAG_STARTED))) {
				plugin_instance->fFlag |= SLIM_NSPLUGIN_FLAG_DORMANT;
			}
			TNSPlugin_UnlocateItem(plugin, in_incl->fNPInstancePix);
		}
	}

	if ((in_incl->fStreamFlag & SLIM_NPSTREAMINC_FLAG_URLNOTIFY)
		!= SLIM_NPSTREAMINC_FLAG_URLNOTIFY) {
		return;
	}

	/*
	 * We pass in_inclusion(slim_nil) to TNSPlugin_LockInfo/UnlockInfo
	 * to avoid nil access because TPageInclusion_NPStream::fNPStream may be nil.
	 */
	TNSPlugin_LockInfo(plugin, in_incl->fNPInstancePix, slim_nil, &info);
	if (info.fClass->fNPPFuncs.urlnotify) {
		url = (char *)TURLString_Lock(in_incl->fBase.fRequestURL);
		SLIM_NSP_DP(("NPP_URLNotify(); url %s, reason %d", url, in_reason));
		(*info.fClass->fNPPFuncs.urlnotify)(
			info.fNPP, url, in_reason, in_incl->fNotifyData);
		TURLString_Unlock(in_incl->fBase.fRequestURL);
	}
	TNSPlugin_UnlockInfo(plugin, in_incl->fNPInstancePix, slim_nil, &info);

	in_incl->fStreamFlag &= ~SLIM_NPSTREAMINC_FLAG_URLNOTIFY;
}

void
TPageDepot_URLNotifyUserBreak(TPageDepot *self, TPageInclusion_NPStream *in_incl)
{
	TPageDepot_URLNotify(self, in_incl, NPRES_USER_BREAK);
}

void
TPageDepot_URLNotifyNetworkErr(TPageDepot *self, TPageInclusion_NPStream *in_incl)
{
	TPageDepot_URLNotify(self, in_incl, NPRES_NETWORK_ERR);
}

void
TPageDepot_NPStreamDone(TPageDepot *self, TPageInclusion_NPStream *in_inclusion)
{
	if(in_inclusion->fStreamContent &&
	   !(in_inclusion->fBase.fInclFlag & SLIM_PAGEINCL_FLAG_CONTENT_DONE) &&
	   TStreamContent_CheckDone(in_inclusion->fStreamContent)){
		in_inclusion->fBase.fInclFlag |= SLIM_PAGEINCL_FLAG_CONTENT_DONE;
		/* Ugh!: causes reading count mismatch */
		TBrowserWindow_DecrInclDocProgressCount(self->fPane->fBrowserWindow, self->fPane, slim_nil);
	}
}

slim_int
TPageDepot_NPStreamProgress(TPageDepot *self, slim_pix in_pix, TPageInclusion_NPStream *in_inclusion)
{
	TNSPlugin *plugin;
	TNSPluginInfo info;
	uint16 stype;
	int32 read_len, can_read_len, avail_len;
	slim_int err;
	slim_byte *buffer;
	slim_char *mimetype, *npfilename;
	slim_int content_type, content_length, ret, flag;
	slim_split_ss src, type;
	slim_pix plugin_class_pix, type_pix;
	slim_bool is_both_avail, done, error, abort;
	TMIMEInfoClass *mimeclass;
	NPError nperr;
	NPReason reason;
	TNSPlugin_Instance *plugin_instance;

	if (in_inclusion->fBase.fContent == slim_nil &&
	    in_inclusion->fStreamContent == slim_nil)
		return SLIM_INT_MAX;
	plugin = TPageEditor_NSPlugin(TPageDepot_PageEditor(self));


retry:
	/* NOTE: calling progress proc between NPP_NewStream and NPP_Write may cause
	 * error on some plug-in.
	 */
	SLIM_LOG_MSG(("in_inclusion->fState=%d", in_inclusion->fState));
	switch(in_inclusion->fState){
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	case SLIM_NPSTREAMINC_DESTROYNEWSTREAM:
		plugin->fState = SLIM_NPSTREAMINC_DESTROYNEWSTREAM;
		TPageDepot_Abort(self, SLIM_DEPOT_STARTED | SLIM_PANE_ABORT_CONTENT);
		break;
#endif
	case SLIM_NPSTREAMINC_NEWSTREAM:
		if (!in_inclusion->fNPInstancePix)
			return SLIM_INT_MAX;
		plugin_instance = TNSPlugin_LocateItem(plugin, in_inclusion->fNPInstancePix);
		flag = plugin_instance->fFlag;
		TNSPlugin_UnlocateItem(plugin, in_inclusion->fNPInstancePix);
		if (flag & (SLIM_NSPLUGIN_FLAG_INHIBIT_START|SLIM_NSPLUGIN_FLAG_DORMANT)) {
			in_inclusion->fState = SLIM_NPSTREAMINC_FREE;
			break;
		}
		mimeclass = TContent_MIMEInfoClass(in_inclusion->fBase.fContent);
		content_type = TContent_ContentType(in_inclusion->fBase.fContent);
		is_both_avail = (TContent_IsContentAvail(in_inclusion->fBase.fContent) &&
						 TContent_IsTypeAvail(in_inclusion->fBase.fContent));
		done = TContent_CheckDone(in_inclusion->fBase.fContent);
		abort = TContent_IsAbort(in_inclusion->fBase.fContent);
		error = TContent_IsError(in_inclusion->fBase.fContent);
		if(!is_both_avail){
			if(!done)
				return SLIM_INT_MAX;
			if (abort && !error) {
				TPageDepot_URLNotify(self, in_inclusion, NPRES_USER_BREAK);
			} else {
				TPageDepot_URLNotify(self, in_inclusion, NPRES_NETWORK_ERR);
			}
			in_inclusion->fState = SLIM_NPSTREAMINC_END;
			break;
		}
			
		if (content_type == SLIM_MIME_UNKNOWN){
			mimetype = SLIM_T("application/x-unknown-content-type");
		}else{
			if(MIMEInfo_IDIsDRM(mimeclass, content_type)){
				TDRMUsageContext dummy;
				TDRMUsageContext_Initialize(&dummy);
				err = TContent_GetDRMMediaObject(in_inclusion->fBase.fContent, &dummy, slim_nil);
				if(err == SLIM_E_WOULDBLOCK)
					return SLIM_INT_MAX;
				/* contnt-type should be changed by SetDRMMediaObject */
				if (err != SLIM_E_OK)
					in_inclusion->fState = SLIM_NPSTREAMINC_FREE;			
				goto retry;
			}
			mimetype = MIMEInfo_IDToCS(mimeclass, content_type);
		}

		if (TNSPlugin_ParentItem(plugin, in_inclusion->fNPInstancePix) == TNSPlugin_UncertainClass(plugin)) {
			SLIM_SPLIT_SS_SET(type, mimetype, slim_strlen(mimetype));
			SLIM_SPLIT_SS_SET(src, slim_nil, 0);
			plugin_class_pix = TNSPlugin_FindClass(plugin, &type, slim_nil, &src, &type_pix);
			if (!plugin_class_pix) {
				in_inclusion->fState = SLIM_NPSTREAMINC_FREE;
				break;
			}
			ret = TNSPlugin_StartInstance(plugin, plugin_class_pix, type_pix, slim_nil, in_inclusion->fNPInstancePix);
			if (ret == SLIM_E_WOULDBLOCK) {
				return SLIM_INT_MAX;
			} else if (ret != SLIM_E_OK) {
				in_inclusion->fState = SLIM_NPSTREAMINC_FREE;
				break;
			}
			TNSPlugin_InvalRectInstance(plugin, in_inclusion->fNPInstancePix);
		}

		SLIM_FROM_PUSH(SLIM_NSPLUGIN_FROM_BROWSER);
		in_inclusion->fNPStream = slim_memory_zeroalloc(sizeof(TNSPlugin_Stream));
		SLIM_FROM_POP();
		if (!in_inclusion->fNPStream) {
			in_inclusion->fState = SLIM_NPSTREAMINC_FREE;
			break;
		}
		in_inclusion->fState = SLIM_NPSTREAMINC_OPENTMPFILE;

		/* NPP_URLNotify() */
		TPageDepot_URLNotify(self, in_inclusion, NPRES_DONE);

		TNSPlugin_LockInfo(plugin, in_inclusion->fNPInstancePix, in_inclusion, &info);
		info.fNPStream->pdata = slim_nil;
		info.fNPStream->ndata = info.fStream;
		content_length = TContent_ContentLength(in_inclusion->fBase.fContent);
		if (content_length < 0)
			content_length = 0;
		info.fNPStream->end = content_length;
		info.fNPStream->lastmodified = 0;
		info.fNPStream->notifyData = in_inclusion->fNotifyData;
		info.fStream->fPageDepot = self;
		info.fStream->fInclusion = in_pix;

		/* NPP_NewStream() */
		SLIM_NSP_DP(("NPP_NewStream(); %s %s", info.fClass->fNPMIMEType, mimetype));
		SLIM_NSP_DP(("NPStream: url %s, end %d, lastmodified %d", info.fNPStream->url,
			info.fNPStream->end, info.fNPStream->lastmodified));

		stype = NP_NORMAL;

#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
#ifdef STB_PATCHES_194		
		if (!plugin->fAttributeChanging) {
			nperr = (*info.fClass->fNPPFuncs.newstream)(info.fNPP,
				(NPMIMEType)mimetype, info.fNPStream, slim_false, &stype);
		}	
		else
			nperr = NPERR_NO_ERROR;
#else
		nperr = (*info.fClass->fNPPFuncs.newstream)(info.fNPP,
			(NPMIMEType)mimetype, info.fNPStream, slim_false, &stype);
#endif
#else
		nperr = (*info.fClass->fNPPFuncs.newstream)(info.fNPP,
			(NPMIMEType)mimetype, info.fNPStream, slim_false, &stype);
#endif /* SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING */

		in_inclusion->fStreamType = stype;
		SLIM_ASSERT(stype == NP_NORMAL || stype == NP_ASFILE || stype == NP_ASFILEONLY);

		if(nperr != NPERR_NO_ERROR){
			in_inclusion->fState = SLIM_NPSTREAMINC_FREE;
		}else if((info.fInstance->fFlag & SLIM_NSPLUGIN_FLAG_CONSUME_STREAM) &&
			 !((self->fFlag & SLIM_DEPOT_BY_ANYPARSER) &&
			   (in_inclusion->fStreamFlag & SLIM_NPSTREAMINC_FLAG_PRIMARY)) ){
			/* convert to StreamContent */
			err  = StreamContent_OpenByContent(TContent_Class(in_inclusion->fBase.fContent), in_inclusion->fBase.fContent, &in_inclusion->fStreamContent);
			if(err == SLIM_E_OK){
				TContent_Close(in_inclusion->fBase.fContent);
				in_inclusion->fBase.fContent = slim_nil;
			}
			if(err != SLIM_E_OK)
				in_inclusion->fState = SLIM_NPSTREAMINC_DESTROYSTREAM;
		}
		TNSPlugin_UnlockInfo(plugin, in_inclusion->fNPInstancePix, in_inclusion, &info);
		goto retry;
	case SLIM_NPSTREAMINC_OPENTMPFILE:
		in_inclusion->fState = SLIM_NPSTREAMINC_WRITE;
		if (in_inclusion->fStreamType == NP_ASFILEONLY ||
		    in_inclusion->fStreamType == NP_ASFILE) {
			err = TPageDepot_NPSOpenTmpFile(self, in_inclusion);
			if(err != SLIM_E_OK){
				in_inclusion->fState = SLIM_NPSTREAMINC_DESTROYSTREAM;
			}
		}
		goto retry;
	case SLIM_NPSTREAMINC_WRITE:
		read_len = 0;
		if(in_inclusion->fStreamContent){
			avail_len = TStreamContent_AvailLength(in_inclusion->fStreamContent);
			done = TStreamContent_CheckDone(in_inclusion->fStreamContent);
		}else{
			avail_len = TContent_CurrentLength(in_inclusion->fBase.fContent) - in_inclusion->fWriteLength;
			done = TContent_CheckDone(in_inclusion->fBase.fContent);
		}

		if (avail_len == 0) {
			if (done) {
				in_inclusion->fState = SLIM_NPSTREAMINC_STREAMASFILE;
			}
			break;
		}

		TNSPlugin_LockInfo(plugin, in_inclusion->fNPInstancePix, in_inclusion, &info);

		if (in_inclusion->fStreamType == NP_NORMAL ||
		    in_inclusion->fStreamType == NP_ASFILE) {
			/* NPP_WriteReady() */
			SLIM_NSP_DP(("NPP_WriteReady(); %s", info.fClass->fNPMIMEType));
			if (info.fClass->fNPPFuncs.writeready){
				can_read_len = (*info.fClass->fNPPFuncs.writeready)(info.fNPP, info.fNPStream);
				avail_len = SLIM_MIN(avail_len, can_read_len);
				if(avail_len == 0)
					goto write_end;
			}
		}

		if(in_inclusion->fStreamContent){
			buffer = TStreamContent_LockData(in_inclusion->fStreamContent);
		}else{
			buffer = slim_vhandle_lock(TContent_Content(in_inclusion->fBase.fContent));
			buffer += in_inclusion->fWriteLength;
		}

		if(in_inclusion->fStreamType == NP_NORMAL ||
		    in_inclusion->fStreamType == NP_ASFILE) {
			/* NPP_Write() */
			SLIM_NSP_DP(("NPP_Write(); %s %s %x", info.fClass->fNPMIMEType,
				     info.fNPStream->url, info.fNPStream->notifyData));
			read_len = (*info.fClass->fNPPFuncs.write)(info.fNPP, info.fNPStream,
				in_inclusion->fWriteLength, avail_len, buffer);
			avail_len = read_len;
		}

		if(in_inclusion->fStreamType == NP_ASFILE ||
		   in_inclusion->fStreamType == NP_ASFILEONLY) {
			if(avail_len >= 0){
				read_len = TPageDepot_NPSWriteTmpFile(self, in_inclusion, buffer, avail_len);
				SLIM_ASSERT(read_len < 0 || read_len == avail_len);
				if(read_len >= 0 && read_len < avail_len){
					read_len = -1;
				}
			}
		}

		if(in_inclusion->fStreamContent){
			TStreamContent_UnlockData(in_inclusion->fStreamContent);
		}else{
			slim_vhandle_unlock(TContent_Content(in_inclusion->fBase.fContent));
		}

	write_end:
		TNSPlugin_UnlockInfo(plugin, in_inclusion->fNPInstancePix, in_inclusion, &info);

		if (read_len >= 0) {
			in_inclusion->fWriteLength += read_len;
			if(in_inclusion->fStreamContent)
				TStreamContent_Consume(in_inclusion->fStreamContent, read_len);
		} else {
			/* NPP_Write may call NPN_DestroyStream. */
			if (in_inclusion->fState == SLIM_NPSTREAMINC_WRITE)
				in_inclusion->fState = SLIM_NPSTREAMINC_DESTROYSTREAM;
		}
		break;
	case SLIM_NPSTREAMINC_STREAMASFILE:
		in_inclusion->fState = SLIM_NPSTREAMINC_DESTROYSTREAM;
		if (in_inclusion->fStreamType != NP_ASFILEONLY &&
		     in_inclusion->fStreamType != NP_ASFILE) {
			break;
		}
		TPageDepot_NPSCloseTmpFile(self, in_inclusion, &npfilename);

		TNSPlugin_LockInfo(plugin, in_inclusion->fNPInstancePix, in_inclusion, &info);

		/* NPP_StreamAsFile() */
		SLIM_NSP_DP(("NPP_StreamAsFile(); %s %s", info.fClass->fNPMIMEType, info.fNPStream->url));
		(*info.fClass->fNPPFuncs.asfile)(info.fNPP, info.fNPStream, (const char*)npfilename);
		TNSPlugin_UnlockInfo(plugin, in_inclusion->fNPInstancePix, in_inclusion, &info);
		break;
	case SLIM_NPSTREAMINC_DESTROYSTREAM:
		in_inclusion->fState = SLIM_NPSTREAMINC_WAIT_FREE;

		reason = NPRES_DONE;
		if(in_inclusion->fStreamContent){
			if(TStreamContent_IsAbort(in_inclusion->fStreamContent)){
				reason = NPRES_USER_BREAK;
			}else if(TStreamContent_IsError(in_inclusion->fStreamContent)){
				reason = NPRES_NETWORK_ERR;
			}else if(!TStreamContent_CheckDone(in_inclusion->fStreamContent)){
				TStreamContent_Abort(in_inclusion->fStreamContent);
				reason = NPRES_NETWORK_ERR;
			}
		}else{
			if(TContent_IsAbort(in_inclusion->fBase.fContent)){
				reason = NPRES_USER_BREAK;
			}else if(TContent_IsError(in_inclusion->fBase.fContent)){
				reason = NPRES_NETWORK_ERR;
			}else if(!TContent_CheckDone(in_inclusion->fBase.fContent)){
				reason = NPRES_NETWORK_ERR;
			}
		}

		TPageDepot_NPStreamDone(self, in_inclusion);

		TNSPlugin_LockInfo(plugin, in_inclusion->fNPInstancePix, in_inclusion, &info);
		/* NPP_DestroyStream() */
		SLIM_NSP_DP(("NPP_DestroyStream(); %s", info.fClass->fNPMIMEType));

#ifdef STB_PATCHES_194		
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
		if (!plugin->fAttributeChanging)
#endif
#endif

		nperr = (*info.fClass->fNPPFuncs.destroystream)(info.fNPP, info.fNPStream, reason);
		TNSPlugin_UnlockInfo(plugin, in_inclusion->fNPInstancePix, in_inclusion, &info);

		break;
	case SLIM_NPSTREAMINC_WAIT_FREE:
		break;
	case SLIM_NPSTREAMINC_FREE:
		/* Call NPP_URLNotify if the function has not been called. */
		if(in_inclusion->fStreamContent){
			error = TStreamContent_IsError(in_inclusion->fStreamContent);
			abort = TStreamContent_IsAbort(in_inclusion->fStreamContent);
		}else{
			error = TContent_IsError(in_inclusion->fBase.fContent);
			abort = TContent_IsAbort(in_inclusion->fBase.fContent);
		}
		if (abort && !error) {
			TPageDepot_URLNotify(self, in_inclusion, NPRES_USER_BREAK);
		} else {
			TPageDepot_URLNotify(self, in_inclusion, NPRES_NETWORK_ERR);
		}

		in_inclusion->fState = SLIM_NPSTREAMINC_END;
		if (in_inclusion->fNPStream)
			slim_memory_free(in_inclusion->fNPStream);
		in_inclusion->fNPStream = slim_nil;

		if(in_inclusion->fStreamContent){
			TStreamContent_Abort(in_inclusion->fStreamContent);
		}
		TPageDepot_NPStreamDone(self, in_inclusion);
		break;
	}

	if (in_inclusion->fState == SLIM_NPSTREAMINC_WAIT_FREE ||
		in_inclusion->fState == SLIM_NPSTREAMINC_END) {
		return SLIM_INT_MAX;
	} else {
		return 0;
	}
}

static slim_int
PageInclForeach_StopNPStream(slim_pix in_pix, TPageInclusion *in_incl, slim_opaque in_arg)
{
	TPageDepot *depot = (TPageDepot *)in_arg;
	TPageInclusion_NPStream *npsincl;

	if(in_incl->fInclusionType == SLIM_PAGEINCL_TYPE_NSP_STREAM){
		npsincl = (TPageInclusion_NPStream *)in_incl;
		switch(npsincl->fState){
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
		case SLIM_NPSTREAMINC_DESTROYNEWSTREAM:
			break;
#endif
		case SLIM_NPSTREAMINC_NEWSTREAM:
			npsincl->fState = SLIM_NPSTREAMINC_FREE;
			break;
		case SLIM_NPSTREAMINC_OPENTMPFILE:
		case SLIM_NPSTREAMINC_WRITE:
		case SLIM_NPSTREAMINC_STREAMASFILE:
		case SLIM_NPSTREAMINC_DESTROYSTREAM:
			npsincl->fState = SLIM_NPSTREAMINC_DESTROYSTREAM;
			SLIM_LOG_FUNCENTER(TPageDepot, NPStreamProgress, npsincl, (""));
			TPageDepot_NPStreamProgress(depot, in_pix, npsincl);
			SLIM_LOG_FUNCEXIT((""));
			/* through */
		case SLIM_NPSTREAMINC_WAIT_FREE:
		case SLIM_NPSTREAMINC_FREE:
			npsincl->fState = SLIM_NPSTREAMINC_FREE; /* Ugh!: */
			break;
		}
		SLIM_LOG_FUNCENTER(TPageDepot, NPStreamProgress, npsincl, (""));
		TPageDepot_NPStreamProgress(depot, in_pix, npsincl);
		SLIM_LOG_FUNCEXIT((""));
		SLIM_ASSERT((npsincl->fState == SLIM_NPSTREAMINC_END) ||
			(npsincl->fBase.fContent == slim_nil && npsincl->fStreamContent == slim_nil));
	}
	return SLIM_FOREACH_E_CONTINUE;
}

struct TidyNPStreamArg {
	TPageDepot *fDepot;
	slim_int fTidyMethod;
};

static void
PageIncl_TidyNPStream(slim_pix in_pix, TPageInclusion *in_incl, slim_opaque in_arg, slim_bool in_remove)
{
	struct TidyNPStreamArg *arg = (struct TidyNPStreamArg *)in_arg;
	TPageInclusion_NPStream *npsincl;
	TPageDepot *depot = arg->fDepot;
	slim_bool needunlock = slim_false;
	
	if (in_incl == slim_nil) {
		in_incl = TPageDepot_LockItem(depot, in_pix);
		needunlock = slim_true;
	}
	if(in_incl->fInclusionType == SLIM_PAGEINCL_TYPE_NSP_STREAM){
		npsincl = (TPageInclusion_NPStream*)in_incl;
		if (npsincl->fTmpFile) {
			TPageDepot_NPSDeleteTmpFile(arg->fDepot, npsincl);
		}
		SLIM_ASSERT(npsincl->fNPStream == slim_nil);
		if(npsincl->fNPStream){
			slim_memory_free(npsincl->fNPStream);
		}

		if (arg->fTidyMethod != SLIM_DEPOT_RENOVATE) {
			if (npsincl->fBase.fContent){
				TContent_Abort(npsincl->fBase.fContent);
				if((depot->fFlag & SLIM_DEPOT_BY_ANYPARSER) &&
				   (npsincl->fStreamFlag & SLIM_NPSTREAMINC_FLAG_PRIMARY)){
					SLIM_ASSERT(TContent_ContentSpec(npsincl->fBase.fContent) ==
							TContent_ContentSpec(depot->fPane->fContent));
					TContent_Abort(depot->fPane->fContent);
				}
			}
		}

		TPageDepot_ChangeInclusionType(arg->fDepot, in_incl, SLIM_PAGEINCL_TYPE_BASE);
		if(npsincl->fStreamContent ||
		   arg->fTidyMethod != SLIM_DEPOT_RENOVATE ||
		   (in_incl->fRequestURL && !in_incl->fContent)){
			if(npsincl->fStreamContent){
				TStreamContent_Close(npsincl->fStreamContent);
				npsincl->fStreamContent = slim_nil;
			}
			TPageDepot_TidyInclusion(arg->fDepot, in_pix, in_incl);
			TPageDepot_UnchainItem(arg->fDepot, in_pix);
			if (in_remove) {
				if (needunlock) {
					TPageDepot_UnlockItem(depot, in_pix);
				}
				TPageDepot_RemoveItem(arg->fDepot, in_pix);
				return;
			}
		}
	}
	if (needunlock) {
		TPageDepot_UnlockItem(depot, in_pix);
	}
	return;
}

slim_bool
TPageDepot_NPInstanceIsReplied(TPageDepot *self, slim_pix in_pix)
{
	TNSPlugin *nsp;
	TNSPlugin_Instance *instance;
	slim_bool ok;

	nsp = TPageEditor_NSPlugin(TPageDepot_PageEditor(self));
	instance = TNSPlugin_LocateItem(nsp, in_pix);
	ok = (instance->fFlag & (SLIM_NSPLUGIN_FLAG_PERMIT_START|SLIM_NSPLUGIN_FLAG_INHIBIT_START|SLIM_NSPLUGIN_FLAG_DORMANT));
	TNSPlugin_UnlocateItem(nsp, in_pix);
	return ok;
}

static void
TPageDepot_DeleteNPInstanceOne(TPageDepot *self, slim_pix in_pix)
{
	TNSPlugin *nsp;
	TNSPlugin_Instance *instance;
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	TNSPluginInfo info;
#endif
	slim_bool ok;

	nsp = TPageEditor_NSPlugin(TPageDepot_PageEditor(self));
	instance = TNSPlugin_LocateItem(nsp, in_pix);
	ok = (instance->fBrowserPane == self->fPane);
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	TNSPlugin_LockInfo(nsp, in_pix, slim_nil, &info);
	if (info.fClass->fNPPFuncs.attributechange) 
		info.fClass->fNPPFuncs.attributechange (info.fNPP, NP_ACSTARTED);
	TNSPlugin_UnlockInfo(nsp, in_pix, slim_nil, &info);
#endif
	TNSPlugin_UnlocateItem(nsp, in_pix);
	if (ok){
		if (TNSPlugin_ParentItem(nsp, in_pix) != TNSPlugin_UncertainClass(nsp)) {
			TNSPlugin_DeleteInstance(nsp, in_pix);
		} else {
			TNSPlugin_DeleteInstanceX(nsp, in_pix);
		}
	}
}

#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING

slim_bool
TPageDepot_HTTPChannelConnectCallback(THTTPChannel self, TURLString in_url, slim_int in_method, TPostData in_post_data, slim_opaque in_aux)
{
	slim_bool result = SLIM_HTTP_E_CACHE_EXPIRE;
	iTHTTPChannel *ichannel;
	THTTPChannelClass *channel_class;
	TNSPlugin *nsp = slim_nil;
	ichannel = THTTPChannel_Lock(self);
	
	channel_class = (THTTPChannelClass*) ichannel->fBase.fClass;
	if ((channel_class->fConnectCallback == (THTTPChannel_ConnectCallback)TPageDepot_HTTPChannelConnectCallback)
	  && (channel_class->fConnectCallbackAux == in_aux))
		nsp = (TNSPlugin*) channel_class->fConnectCallbackAux; 

	if (nsp) 
	{
		if (nsp->fAttributeChanging != slim_true)
		{
			SLIM_ASSERT(nsp->fAttributeChanging != slim_true);
			result = (*nsp->fConnectCallback) (self, in_url, in_method, in_post_data, nsp->fConnectCallbackAux);
		}
	}
	else
	{
		SLIM_ASSERT(!nsp);
		result = (*fTNSPlugin_ConnectCallback) (self, in_url, in_method, in_post_data, fTNSPlugin_ConnectCallbackAux);
	}
	  
	THTTPChannel_Unlock(self);

	return result;
}

slim_bool
TPageDepot_SetCallbackContent(TNSPlugin *plugin, TContent content)
{
	iTContentSpec *iself;
	THTTPChannel channel;
	iTHTTPChannel *ichannel;
	slim_bool result = slim_false; 
		  
	THTTPChannelClass *channel_class;

	iself = TContentSpec_Lock(TContent_ContentSpec(content));
		  
	channel = (THTTPChannel) THTTPChannel_Lock((THTTPChannel)(iself->fContentChannel));
	ichannel = (iTHTTPChannel*) THTTPChannel_Lock(channel);
		  
	channel_class = (THTTPChannelClass*) ichannel->fBase.fClass;
		  
	if (channel_class->fConnectCallback != (THTTPChannel_ConnectCallback)TPageDepot_HTTPChannelConnectCallback)
	{
		result = slim_true;   
		*fTNSPlugin_ConnectCallback = channel_class->fConnectCallback;  
		fTNSPlugin_ConnectCallbackAux = channel_class->fConnectCallbackAux;
		plugin->fConnectCallback = *fTNSPlugin_ConnectCallback;  
		plugin->fConnectCallbackAux = (slim_opaque) channel_class->fConnectCallbackAux;  
		channel_class->fConnectCallbackAux = (slim_opaque) plugin;  
		channel_class->fConnectCallback = (THTTPChannel_ConnectCallback)TPageDepot_HTTPChannelConnectCallback;
		//plugin->fBrowser->fConnectCallback = *fTNSPlugin_ConnectCallback; 
		//plugin->fBrowser->fConnectCallbackAux = (slim_opaque) plugin;
	}  
		  
	THTTPChannel_Unlock(channel);
	THTTPChannel_Unlock((THTTPChannel)(iself->fContentChannel));

	TContentSpec_Unlock(TContent_ContentSpec(content));

	return result;
}



void
TPageDepot_SetCallback(TPageDepot *self)
{
  
	TDepotTree *tree;
	TDepotTreeVisit visit;
	TPageInclusion *inclusion;
	TContent content;
	TNSPlugin *plugin;
	
	if (!(self->fFlag & SLIM_DEPOT_STARTED))
		return;
	
	tree = &self->fTree;
	if (TDepotTree_BeginVisit(tree, self->fPageInclusionList, &visit)){
		for (inclusion = TDepotTree_VisitFirstChild(tree, &visit);
				inclusion != slim_nil; inclusion = TDepotTree_VisitNext(tree, &visit)){
			if (inclusion->fContent && !TContent_CheckDone(inclusion->fContent)
			  && (inclusion->fInclusionType & SLIM_DEPOT_ABORTINCL_ALL))
			{
				content = inclusion->fContent;
				if (content)
				{
					plugin = TPageEditor_NSPlugin(TPageDepot_PageEditor(self));
					if (TPageDepot_SetCallbackContent(plugin, content))
						break;
				}
				
			}
		}
	}
	TDepotTree_EndVisit(tree, &visit);
}

slim_bool
TPageDepot_RestoreCallbackContent(TNSPlugin *plugin, TContent content)
{
	iTContentSpec *iself;
	THTTPChannel channel;
	iTHTTPChannel *ichannel;
	slim_bool result = slim_false; 
		  
	THTTPChannelClass *channel_class;

	iself = TContentSpec_Lock(TContent_ContentSpec(content));
		  
	channel = (THTTPChannel) THTTPChannel_Lock((THTTPChannel)(iself->fContentChannel));
	ichannel = THTTPChannel_Lock(channel);
		  
	channel_class = (THTTPChannelClass*) ichannel->fBase.fClass;
		  
	if (channel_class->fConnectCallback == (THTTPChannel_ConnectCallback) TPageDepot_HTTPChannelConnectCallback)
	{
		result = slim_true;   
		//channel_class->fConnectCallback = *fTNSPlugin_ConnectCallback;  
		channel_class->fConnectCallback = plugin->fConnectCallback;  
		channel_class->fConnectCallbackAux = plugin->fConnectCallbackAux;  
	}  
		  
	THTTPChannel_Unlock(channel);
	THTTPChannel_Unlock((THTTPChannel)(iself->fContentChannel));

	TContentSpec_Unlock(TContent_ContentSpec(content));

	return result;
}

void
TPageDepot_RestoreCallback(TPageDepot *self)
{
  
	TDepotTree *tree;
	TDepotTreeVisit visit;
	TPageInclusion *inclusion;
	TContent content;
	TNSPlugin *plugin;

	if (!(self->fFlag & SLIM_DEPOT_STARTED))
		return;
	
	tree = &self->fTree;
	if (TDepotTree_BeginVisit(tree, self->fPageInclusionList, &visit)){
		for (inclusion = TDepotTree_VisitFirstChild(tree, &visit);
				inclusion != slim_nil; inclusion = TDepotTree_VisitNext(tree, &visit)){
			if (inclusion->fContent && !TContent_CheckDone(inclusion->fContent)
			  && (inclusion->fInclusionType & SLIM_DEPOT_ABORTINCL_ALL))
			{
				content = inclusion->fContent;
				if (content)
				{
					plugin = TPageEditor_NSPlugin(TPageDepot_PageEditor(self));
					if (TPageDepot_RestoreCallbackContent(plugin, content))
						break;
				}
				
			}
		}
	}
	TDepotTree_EndVisit(tree, &visit);
}

void
TPageDepot_DeleteNPInstanceWhenObjectDataChanged(TPageDepot *self, slim_pix in_pix)
{
	TNSPlugin *plugin;
	TNSPlugin_Instance *instance;
	TPageInclusion_NPStream *npsincl;
	
	plugin = TPageEditor_NSPlugin(TPageDepot_PageEditor(self));
	instance = TNSPlugin_LocateItem(plugin, in_pix);
	plugin->fSavedInstance = (slim_char*) instance->fNPInstance;
	plugin->fAttributeChanging = slim_true;

	if(TPageDepot_CheckFlag(self, SLIM_DEPOT_STARTED)) {
		TPageInclusion *incl;
		incl = TPageDepot_LockItem(self, in_pix);
		npsincl = (TPageInclusion_NPStream *)incl;
		
		if(npsincl->fState == SLIM_NPSTREAMINC_NEWSTREAM)
		{
			incl->fInclusionType = SLIM_PAGEINCL_TYPE_NSP_STREAM;
			npsincl->fState = SLIM_NPSTREAMINC_DESTROYNEWSTREAM;
		}
		
		TPageDepot_SetCallback(self);
		PageInclForeach_StopNPStream(in_pix, incl, (slim_opaque)self);
		TPageDepot_UnlockItem(self, in_pix);
	}

	TPageDepot_DeleteNPInstanceOne(self, in_pix);
}
#endif /* SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING */

void
TPageDepot_StopNPStreamOne(TPageDepot *self, slim_pix in_pix)
{
	TPageInclusion_NPStream *incl;
	incl = TPageDepot_LockItem(self, in_pix);
	if(incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_NSP_STREAM){
		PageInclForeach_StopNPStream(in_pix, &incl->fBase, (slim_opaque)self);
	}
	TPageDepot_UnlockItem(self, in_pix);
}

slim_int
TPageDepot_TidyNPStreamOne(TPageDepot *self, slim_pix in_pix, slim_int in_tidy_method)
{
	slim_int err;
	TPageInclusion_NPStream *incl;
	struct TidyNPStreamArg arg;

	err = SLIM_E_INVAL;
	incl = TPageDepot_LockItem(self, in_pix);
	if(incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_NSP_STREAM){
		PageInclForeach_StopNPStream(in_pix, &incl->fBase, (slim_opaque)self);
		if(!incl->fNPInstancePix){
			arg.fDepot = self;
			arg.fTidyMethod = in_tidy_method;
			PageIncl_TidyNPStream(in_pix, &incl->fBase, (slim_opaque)&arg, slim_false);
			err = SLIM_E_OK;
		}else
			err = SLIM_E_WOULDBLOCK;
	}
	TPageDepot_UnlockItem(self, in_pix);
	return err;
}

#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
void
TPageDepot_TidyNPStreamWhenObjectDataChanged(TPageDepot *self, slim_pix in_pix, slim_int in_tidy_method)
{
	/* No, Implement a new to tidy NPStream, if Unchain, then delete. */
	struct TidyNPStreamArg tidy_arg;

	tidy_arg.fDepot = self;
	tidy_arg.fTidyMethod = in_tidy_method;

	if(!TPageDepot_CheckFlag(self, SLIM_DEPOT_STARTED)) {
		return;
	}

	PageIncl_TidyNPStream(in_pix, slim_nil, (slim_opaque)&tidy_arg, slim_true);
}
#endif /* SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING */

void
TPageDepot_DeleteNPInstance(TPageDepot *self)
{
	TNSPlugin *plugin;
	slim_pix plugin_class_pix, pix, next;

	TPageDepot_InclusionList_Foreach(self, slim_pix_nil, PageInclForeach_StopNPStream, (slim_opaque)self);

	plugin = TPageEditor_NSPlugin(TPageDepot_PageEditor(self));

	/* all classes */
	plugin_class_pix = TNSPlugin_FirstClass(plugin);
	while(plugin_class_pix) {
		pix = TNSPlugin_FirstChild(plugin, plugin_class_pix);
		while(pix) {
			next = TNSPlugin_NextItem(plugin, pix);
			TPageDepot_DeleteNPInstanceOne(self, pix);
			pix = next;
		}
		plugin_class_pix = TNSPlugin_NextItem(plugin, plugin_class_pix);
	}
}

void
TPageDepot_TidyNPStream(TPageDepot *self, slim_int in_tidy_method)
{
	/* No, Implement a new to tidy NPStream, if Unchain, then delete. */
	slim_pix cur, next;
	struct TidyNPStreamArg tidy_arg;

	tidy_arg.fDepot = self;
	tidy_arg.fTidyMethod = in_tidy_method;

	if(!TPageDepot_CheckFlag(self, SLIM_DEPOT_STARTED)) {
		return;
	}

	cur = TPageDepot_FirstChild(self, self->fPageInclusionList);

	while (cur){
		next = TPageDepot_NextItem(self, cur);
		PageIncl_TidyNPStream(cur, slim_nil, (slim_opaque)&tidy_arg, slim_true);
		cur = next;
	}
}

struct TBrowserCommand_IsPluginRelatedArg_ {
	slim_pix fInstancePix;
};
typedef struct TBrowserCommand_IsPluginRelatedArg_ TBrowserCommand_IsPluginRelatedArg;

static slim_bool
TBrowserCommand_IsPluginRelated(TBrowserCommand *in_cmd, slim_opaque in_arg)
{
	TBrowserCommand_IsPluginRelatedArg *arg;

	arg = (TBrowserCommand_IsPluginRelatedArg *)in_arg;
	switch (in_cmd->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_START_PLUGIN:
		if (in_cmd->u.StartPlugin.fInstancePix == arg->fInstancePix) {
			return slim_true;
		}
		break;
	default:
		break;
	}
	return slim_false;
}

static void
TPageDepot_ZapPluginRelatedCommands(TPageDepot *self, slim_pix in_instance_pix)
{
	TBrowser *browser;
	TBRCmdMatchParam param;
	TBrowserCommand_IsPluginRelatedArg arg;

	browser = TPageDepot_Browser(self);
	arg.fInstancePix = in_instance_pix;

	param.fType = SLIM_BRCMD_MATCH_CALLBACK;
	param.u.Callback.fArg = (slim_opaque)&arg;
	param.u.Callback.fProc = TBrowserCommand_IsPluginRelated;

	TBrowser_ZapCommandsByParam(browser, &param);
}

void
TPageDepot_NotifyDeletePageEmbed(TPageDepot *self, slim_pix in_page_embed_pix)
{
	TPageInclusion_NPStream *inclusion_npstream;
	slim_pix incl_pix, instance_pix, remove_pix;
	TPageEmbed *page_embed;
	struct TidyNPStreamArg tidy_arg;

	/* StopNPStream */
	incl_pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (incl_pix != slim_pix_nil) {
		inclusion_npstream = TPageDepot_LockItem(self, incl_pix);
		switch (inclusion_npstream->fBase.fInclusionType) {
		case SLIM_PAGEINCL_TYPE_NSP_STREAM:
			if (inclusion_npstream->fPageEmbed == in_page_embed_pix) {
				PageInclForeach_StopNPStream(incl_pix, &inclusion_npstream->fBase, (slim_opaque)self);
			}
			break;
		}
		TPageDepot_UnlockItem(self, incl_pix);
		incl_pix = TPageDepot_NextItem(self, incl_pix);
	}
	/* delete npinstance */
	page_embed = TPageDepot_LocateItem(self, in_page_embed_pix);
	instance_pix = page_embed->fPluginPix;
	TPageDepot_UnlocateItem(self, in_page_embed_pix);
	if (instance_pix != slim_pix_nil) {
		TPageDepot_ZapPluginRelatedCommands(self, instance_pix);
		TPageDepot_DeleteNPInstanceOne(self, instance_pix);
	}
	/* TidyNPStream */
	incl_pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (incl_pix != slim_pix_nil) {
		remove_pix = slim_pix_nil;
		inclusion_npstream = TPageDepot_LocateItem(self, incl_pix);
		switch (inclusion_npstream->fBase.fInclusionType) {
		case SLIM_PAGEINCL_TYPE_NSP_STREAM:
			if (inclusion_npstream->fPageEmbed == in_page_embed_pix) {
				remove_pix = incl_pix;
			}
			break;
		}
		TPageDepot_UnlocateItem(self, incl_pix);
		incl_pix = TPageDepot_NextItem(self, incl_pix);
		if (remove_pix != slim_pix_nil) {
			tidy_arg.fDepot = self;
			tidy_arg.fTidyMethod = SLIM_DEPOT_NORMAL;
			inclusion_npstream = TPageDepot_LockItem(self, remove_pix);
			PageIncl_TidyNPStream(remove_pix, &inclusion_npstream->fBase, (slim_opaque)&tidy_arg, slim_false);
			TPageDepot_UnlockItem(self, remove_pix);
			TPageDepot_RemoveItem(self, remove_pix);
		}
	}
}

void
TNSPlugin_Refresh(TNSPlugin *self, slim_bool in_reload)
{
	TBrowser *browser;
	TBrowserWindowClass *classe;
	TBrowserWindow *window, *start;
	slim_pix plugin_class_pix, pix;
	TNSPlugin_Instance *plugin_instance;
	slim_bool match;

	if (!in_reload)
		return;

	/* browser window */
	browser = self->fBrowser;
	classe = &browser->fBrowserWindowClass;
	window = start = classe->fBrowserWindow;
	if (window){
		do {
			plugin_class_pix = TNSPlugin_FirstCertainClass(self);
			while(plugin_class_pix) {
				pix = TNSPlugin_FirstChild(self, plugin_class_pix);
				while(pix) {
					plugin_instance = TNSPlugin_LocateItem(self, pix);
					match = (plugin_instance->fBrowserPane->fBrowserWindow == window);
					TNSPlugin_UnlocateItem(self, pix);
					if (match) {
						TBrowser_WindowReload(browser, window, slim_false);
						goto next;
					}
					pix = TNSPlugin_NextItem(self, pix);
				}
				plugin_class_pix = TNSPlugin_NextItem(self, plugin_class_pix);
			}
next:
			window = window->fNext;
		} while (window != start);
	}
}

slim_int
TNSPlugin_PluginArrayLength(TNSPlugin *self)
{
	/* a number of plugin_class */
	slim_int length;
	slim_pix plugin_class_pix;

	length = 0;
	plugin_class_pix = TNSPlugin_FirstCertainClass(self);
	while(plugin_class_pix) {
		length++;
		plugin_class_pix = TNSPlugin_NextItem(self, plugin_class_pix);
	}
	return length;
}

slim_pix
TNSPlugin_SearchPluginByIndex(TNSPlugin *self, slim_int in_nth)
{
	slim_pix plugin_class_pix;

	plugin_class_pix = TNSPlugin_FirstCertainClass(self);
	while(plugin_class_pix && in_nth > 0) {
		in_nth--;
		plugin_class_pix = TNSPlugin_NextItem(self, plugin_class_pix);
	}
	return plugin_class_pix;
}

slim_pix
TNSPlugin_SearchPluginByName(TNSPlugin *self, slim_char *in_name, slim_int in_name_len)
{
	slim_pix plugin_class_pix;
	TNSPlugin_Class *plugin_class;

	plugin_class_pix = TNSPlugin_FirstCertainClass(self);
	while(plugin_class_pix) {
		plugin_class = TNSPlugin_LocateItem(self, plugin_class_pix);
		if (TString_EqualSS(plugin_class->fName, in_name, in_name_len)) {
			TNSPlugin_UnlocateItem(self, plugin_class_pix);
			break;
		}
		TNSPlugin_UnlocateItem(self, plugin_class_pix);
		plugin_class_pix = TNSPlugin_NextItem(self, plugin_class_pix);
	}
	return plugin_class_pix;
}

slim_int
TNSPlugin_PluginLength(TNSPlugin *self, slim_pix in_plugin_class_pix)
{
	slim_pix type_pix;
	slim_int length;
	/* a number of MIMEType */

	type_pix = TNSPlugin_FirstMIMEType(self, in_plugin_class_pix);
	length = 0;
	while(type_pix) {
		length++;
		type_pix = TNSPlugin_NextItem(self, type_pix);
	}
	return length;
}

slim_pix
TNSPlugin_SearchMIMETypeByIndexOne(TNSPlugin *self, slim_pix in_plugin_class_pix, slim_int in_nth)
{
	slim_pix type_pix;

	type_pix = TNSPlugin_FirstMIMEType(self, in_plugin_class_pix);
	while(type_pix && in_nth > 0) {
		in_nth--;
		type_pix = TNSPlugin_NextItem(self, type_pix);
	}
	return type_pix;
}


slim_pix
TNSPlugin_SearchMIMETypeByTypeOne(TNSPlugin *self, slim_pix in_plugin_class_pix, slim_char *in_name,
						   slim_int in_name_len)
{
	slim_pix type_pix;
	slim_char* smt = slim_nil;
	TNSPlugin_MIMEType *type;
	slim_char* in_name2 = slim_nil;
	slim_bool found = slim_false;

	type_pix = TNSPlugin_FirstMIMEType(self, in_plugin_class_pix);
	while(type_pix) {
		type = TNSPlugin_LocateItem(self, type_pix);
		/*
		 * RFC2045  5.1. Syntax of the Content-Type Header Field
		 *   The type, subtype, and parameter names are not case sensitive.
		 */
			smt = TFixedString_Locate(type->fMIMEType);
			TFixedString_Unlocate(type->fMIMEType);	
		{
			slim_char* ret = slim_nil;
			if (in_name_len > 100) break; /*ugh! in_name_len too large?*/
			in_name2 = (slim_char*)slim_memory_zeroalloc(in_name_len+1);
			slim_strncpy(in_name2, in_name, in_name_len);
			ret = slim_strstr(smt, in_name2);
			if(ret)
				found = slim_true;
			slim_memory_free(in_name2);

		}
		if (found)
		{
			TNSPlugin_UnlocateItem(self, type_pix);
			break;
		}
		TNSPlugin_UnlocateItem(self, type_pix);
		type_pix = TNSPlugin_NextItem(self, type_pix);
	}
	return type_pix;
}

slim_int
TNSPlugin_MIMETypeArrayLength(TNSPlugin *self)
{
	/* a sum of numbers of mimetype */
	slim_int length;
	slim_pix plugin_class_pix;

	length = 0;
	plugin_class_pix = TNSPlugin_FirstCertainClass(self);
	while(plugin_class_pix) {
		length += TNSPlugin_PluginLength(self, plugin_class_pix);
		plugin_class_pix = TNSPlugin_NextItem(self, plugin_class_pix);
	}
	return length;
}

slim_pix
TNSPlugin_SearchMIMETypeByIndex(TNSPlugin *self, slim_int in_nth)
{
	slim_pix plugin_class_pix, type_pix;

	plugin_class_pix = TNSPlugin_FirstCertainClass(self);
	while(plugin_class_pix && in_nth >= 0) {
		type_pix = TNSPlugin_SearchMIMETypeByIndexOne(self, plugin_class_pix, in_nth);
		if (type_pix)
			return type_pix;
		in_nth -= TNSPlugin_PluginLength(self, plugin_class_pix);
		plugin_class_pix = TNSPlugin_NextItem(self, plugin_class_pix);
	}
	return slim_pix_nil;
}

slim_pix
TNSPlugin_SearchMIMETypeByType(TNSPlugin *self, slim_char *in_name, slim_int in_name_len)
{
	slim_pix plugin_class_pix, type_pix;

	plugin_class_pix = TNSPlugin_FirstCertainClass(self);
	while(plugin_class_pix) {
		type_pix = TNSPlugin_SearchMIMETypeByTypeOne(self, plugin_class_pix, in_name, in_name_len);
		if (type_pix)
			return type_pix;
		plugin_class_pix = TNSPlugin_NextItem(self, plugin_class_pix);
	}
	return slim_pix_nil;
}

slim_pix
TNSPlugin_MIMETypeEnabledPlugin(TNSPlugin *self, slim_pix in_type_pix)
{
	TNSPlugin_MIMEType *type;
	slim_pix plugin_class_pix;

	type = TNSPlugin_LocateItem(self, in_type_pix);
	if (type->fFlag & SLIM_NSPLUGIN_MIMETYPE_DISABLED)
		plugin_class_pix = slim_pix_nil;
	else
		plugin_class_pix = type->fClassPix;
	TNSPlugin_UnlocateItem(self, in_type_pix);
	return plugin_class_pix;
}

void
TNSPlugin_EnableMIMEType(TNSPlugin *self, slim_pix in_type_pix, slim_bool in_enable, slim_bool in_use_anyparser)
{
	slim_char *mimetype;
	slim_int in_mimetype;
	slim_pix type_pix, anyparser_pix, handler_pix;
	TNSPlugin_MIMEType *type;
	
	anyparser_pix = ContentHandler_FindInternalHandler(&self->fBrowser->fContentHandlerClass,
		(TContentParserClass *)&self->fBrowser->fObjectAnyParserClass, &self->fBrowser->fNetDocProcessorClass);
	SLIM_ASSERT(anyparser_pix != slim_pix_nil);
	type_pix = in_type_pix;

#ifdef BROWSERLIB_CONFIG_USE_JAD
	if (in_type_pix == SLIM_MIME_TEXT_VND_SUN_J2ME_APP_DESCRIPTOR)
	{
		SLIM_MIME_TEXT_VND_SUN_J2ME_APP_DESCRIPTOR,	/* text/vnd.sun.j2me.app-descriptor .jad */
		mimetype = MIMEInfo_IDToCS(&self->fBrowser->fMIMEInfoClass, in_type_pix);
		type_pix = TNSPlugin_SearchMIMETypeByType(self, mimetype, slim_strlen(mimetype));
	}
#endif	

	if (type_pix) {
		type = TNSPlugin_LockItem(self, type_pix);
		mimetype = TFixedString_Locate(type->fMIMEType);
		in_mimetype = MIMEInfo_IDFindSS(&self->fBrowser->fMIMEInfoClass, mimetype, TFixedString_Length(type->fMIMEType));
		handler_pix = ContentHandler_GetHandler(&self->fBrowser->fContentHandlerClass, in_mimetype);
		if (handler_pix != anyparser_pix)
			type->fExtHandlerPix = handler_pix;
		else
			handler_pix = type->fExtHandlerPix;
		if (in_use_anyparser) {
			type->fFlag |= SLIM_NSPLUGIN_MIMETYPE_USE_ANYPARSER;
			handler_pix = anyparser_pix;
		} else {
			type->fFlag &= ~SLIM_NSPLUGIN_MIMETYPE_USE_ANYPARSER;
		}
		if (in_enable) {
			type->fFlag &= ~SLIM_NSPLUGIN_MIMETYPE_DISABLED;
			ContentHandler_SetHandler(&self->fBrowser->fContentHandlerClass,
				in_mimetype, handler_pix, slim_nil);
		} else {
			type->fFlag |= SLIM_NSPLUGIN_MIMETYPE_DISABLED;
			ContentHandler_SetHandler(&self->fBrowser->fContentHandlerClass,
				in_mimetype, type->fExtHandlerPix, slim_nil);
		}
		TNSPlugin_UnlockItem(self, type_pix);
		TFixedString_Unlocate(type->fMIMEType);
	}
}

slim_bool
TNSPlugin_IsMIMETypeEnabled(TNSPlugin *self, slim_int in_mimetype)
{
	slim_char *mimetype;
	slim_pix type_pix;
	TNSPlugin_MIMEType *type;
	slim_bool enabled;

	enabled = slim_false;
	mimetype = MIMEInfo_IDToCS(&self->fBrowser->fMIMEInfoClass, in_mimetype);

	type_pix = TNSPlugin_SearchMIMETypeByType(self, mimetype, slim_strlen(mimetype));
	if (type_pix) {
		type = TNSPlugin_LocateItem(self, type_pix);
		enabled = (type->fFlag & SLIM_NSPLUGIN_MIMETYPE_DISABLED) ? slim_false : slim_true;
		TNSPlugin_UnlocateItem(self, type_pix);
	}
	return enabled;
}

slim_pix
TNSPlugin_ElementPluginPix(TNSPlugin *self, TPageEditor *in_editor, slim_pix in_element_pix)
{
	TEditorItem_Inline *inline_item;
	TEditorItem *item;
	TPageEmbed *page_embed;
	slim_pix box_pix, plugin_pix;
	slim_int bind_type;

	bind_type = TPageEditor_ElementBindType(in_editor, in_element_pix);
	switch (bind_type) {
	case SLIM_EDITOR_BIND_EMBED:
	case SLIM_EDITOR_BIND_FLOATEMBED:
	case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
	case SLIM_EDITOR_BIND_BLOCKEMBED:
		break;
	default:
		return slim_pix_nil;
	}
	box_pix = TPageEditor_ElementBoxPix(in_editor, in_element_pix);
	if (!box_pix)
		return slim_pix_nil;	/* Ugh!: node is removed or changed to display:none ; search from PageEmbedList? */
	inline_item = TPageEditor_LocateItem(in_editor, box_pix);
	item = TPageEditor_LocateItem(in_editor, inline_item->fParagraphItem);
	page_embed = TPageDepot_LocateItem(TPageEditor_PageDepot(in_editor), item->uEmbed.fPageEmbed);
	plugin_pix = page_embed->fPluginPix;
	TPageDepot_UnlocateItem(TPageEditor_PageDepot(in_editor), item->uEmbed.fPageEmbed);
	TPageEditor_UnlocateItem(in_editor, inline_item->fParagraphItem);
	TPageEditor_UnlocateItem(in_editor, box_pix);
	return plugin_pix;
}

slim_pix
TNSPlugin_ElementPix(TNSPlugin *self, slim_pix in_pix, TPageEditor **out_editor)
{
	TNSPlugin_Instance *instance;
	slim_pix page_embed_pix, outline_pix, element_pix = slim_pix_nil;
	TPageOutline *outline;
	TPageDepot *depot;
	TPageEmbed *page_embed;
	TOutlineItem_Element *item;

	instance = TNSPlugin_LocateItem(self, in_pix);
	depot = TBrowserPane_PageDepot(instance->fBrowserPane);
	outline = TPageDepot_PageOutline(depot);
	page_embed_pix = instance->fPageEmbedPix;
	TNSPlugin_UnlocateItem(self, in_pix);
	page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, page_embed_pix);
	if (outline_pix != slim_pix_nil) {
		item = TPageOutline_LocateItem(outline, outline_pix);
		element_pix = item->fEditorElement;
		TPageOutline_UnlocateItem(outline, outline_pix);
	}
	if (out_editor)
		*out_editor = TPageDepot_PageEditor(depot);
	return element_pix;
}

slim_pix
TNSPlugin_EmbedPix(TNSPlugin *self, slim_pix in_pix, TPageEditor **out_editor)
{
	TPageEditor *editor;
	TEditorItem_Inline *inline_item;
	slim_pix element_pix, inline_pix, embed_pix;

	element_pix = TNSPlugin_ElementPix(self, in_pix, &editor);
	if (out_editor)
		*out_editor = editor;
	if (element_pix == slim_pix_nil)
		return slim_pix_nil;
	inline_pix = TPageEditor_ElementBoxPix(editor, element_pix);
	if (inline_pix == slim_pix_nil)
		return slim_pix_nil;
	inline_item = TPageEditor_LocateItem(editor, inline_pix);
	embed_pix = inline_item->fParagraphItem;
	TPageEditor_UnlocateItem(editor, inline_pix);
	return embed_pix;
}

void
TNSPlugin_RequestNativeFocus(TNSPlugin *self, slim_pix in_plugin_pix)
{
	TNSPlugin_Instance *plugin_instance;
	TAWSEmbedInterface *embedif;

	if (!in_plugin_pix)
		return;
	plugin_instance = TNSPlugin_LockItem(self, in_plugin_pix);
	embedif = plugin_instance->fBrowserPane->fBrowserWindow->fAWSEmbedInterface;
	if (plugin_instance->fAWSEmbedWindow) {
		SLIM_LOG_FUNCENTER(AWSE, RequestNativeFocus, plugin_instance->fAWSEmbedWindow, (""));
		(*embedif->fRequestNativeFocusProc)(plugin_instance->fBrowserPane->fAWSPane, plugin_instance->fAWSEmbedWindow);
		SLIM_LOG_FUNCEXIT((""));
	}
	TNSPlugin_UnlockItem(self, in_plugin_pix);
}

/* getvalue, setvalue */
slim_int
TNSPlugin_GetValue(TNSPlugin *self, slim_pix in_pix, slim_int in_type, void *out_value)
{
	TNSPluginInfo info;
	NPError nperr;
	slim_int err = SLIM_E_OK;

	TNSPlugin_LockInfo(self, in_pix, slim_nil, &info);
	if (!info.fClass->fNPPFuncs.getvalue) {
		err = SLIM_E_NOTFOUND;
	} else {	
		nperr = (*info.fClass->fNPPFuncs.getvalue)(info.fNPP, in_type, out_value);
		if (nperr != NPERR_NO_ERROR)
			err = SLIM_E_GENERIC;
	}
	TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
	return err;
}

void
TPageDepot_ScrollEmbedBy(TPageDepot *self, slim_int in_dx, slim_int in_dy)
{
	TPageEmbed *embed;
	TNSPluginInfo info;
	NPWindow *window;
	slim_pix pix, next_pix;
	TNSPlugin *plugin;

	plugin = TPageEditor_NSPlugin(TPageDepot_PageEditor(self));
	pix = TPageDepot_FirstChild(self, self->fPageEmbedList);
	while (pix != slim_pix_nil) {
		next_pix = TPageDepot_NextItem(self, pix);
		embed = TPageDepot_LockItem(self, pix);
		if (embed->fEmbedFlag & SLIM_PAGEEMBED_FLAG_VISIBLE_VIEWABLE) {
			TNSPlugin_LockInfo(plugin, embed->fPluginPix, slim_nil, &info);
			if (info.fInstance->fFlag & SLIM_NSPLUGIN_FLAG_WINDOWLESS) {
				window = info.fInstance->fNPWindow;
				window->x -= in_dx;
				window->y -= in_dy;
#ifdef SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS
				(void)(*info.fClass->fNPPFuncs.setwindow)(info.fNPP, window);
#endif /* SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS */
			}
			TNSPlugin_UnlockInfo(plugin, embed->fPluginPix, slim_nil, &info);
		}
		TPageDepot_UnlockItem(self, pix);
		pix = next_pix;
	}
}

/* As plugin API for drawing is different in Windows / MacOS / Unix,
   it is difficult to provide common API that work on every platform,
   (even in Window mode. To support Windows style window-less mode,
   return HDC by TBrowserPane_GetNSCompatWindow */
#define TBrowserPane_GetNSCompatWindow(pane, in_dc) ((void *)pane)
/* extern void *TBrowserPane_GetNSCompatWindow(TBrowserPane *in_pane, TAWSDrawContext in_dc); */

void
TPageDepot_DrawEmbed(TPageDepot *self, TAWSDrawContext in_dc, slim_pix in_page_embed_pix, TRect *in_r)
{
	TNSPluginInfo info;
	TAWSEmbedWindow embed_window;
	TAWSEmbedInterface *embedif;
	TAWSEvent event;
	NPWindow *window;
	TBrowserPane *pane;
	TRect clipsave_r, clip_r;
	TNSPlugin *plugin;
	TPageEmbed *page_embed;
	TNSPlugin_Instance *plugin_instance;

	page_embed = TPageDepot_LockItem(self, in_page_embed_pix);
	if (!page_embed->fPluginPix) {
		TPageDepot_UnlockItem(self, in_page_embed_pix);
		return;
	}
	plugin = TPageEditor_NSPlugin(TPageDepot_PageEditor(self));
	plugin_instance = TNSPlugin_LockItem(plugin, page_embed->fPluginPix);
	pane = plugin_instance->fBrowserPane;
	if (plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_WINDOWLESS) {
		/* We can assume that NPP_New was already called when
		   SLIM_NSPLUGIN_FLAG_WINDOWLESS is set */
		TBrowserPane_AWSGetClipRect(pane, in_dc, &clipsave_r);
		if (TRect_IntersectRect(&clipsave_r, in_r, &clip_r)) {
			TBrowserPane_AWSSetClipRect(pane, in_dc, &clip_r);
			window = plugin_instance->fNPWindow;
			window->x = in_r->fX;
			window->y = in_r->fY;
#ifdef SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS
			window->width = in_r->fWidth;
			window->height = in_r->fHeight;
			window->type = NPWindowTypeDrawable;
			if (TNSPlugin_CompatFlag(plugin, page_embed->fPluginPix)) {
				window->window = (void *)TBrowserPane_GetNSCompatWindow(pane, in_dc);
			} else {
				window->window = pane->fAWSPane;
			}
#endif /* SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS */
			TNSPlugin_LockInfo(plugin, page_embed->fPluginPix, slim_nil, &info);
#ifdef SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS
			(void)(*info.fClass->fNPPFuncs.setwindow)(info.fNPP, window);
#endif /* SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS */
			event.fType = SLIM_EVENT_PAINT;
			TRect_SetRect(&event.fRect, in_r);
			event.fAWSDC = in_dc;
			TRect_Offset0(&event.fRect);
#ifdef STB_PATCHES_194		
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
			if (!plugin->fAttributeChanging)
#endif
#endif
			(*info.fClass->fNPPFuncs.event)(info.fNPP, &event);
			TNSPlugin_UnlockInfo(plugin, page_embed->fPluginPix, slim_nil, &info);
			TBrowserPane_AWSSetClipRect(pane, in_dc, &clipsave_r);
			page_embed->fEmbedFlag |= SLIM_PAGEEMBED_FLAG_VISIBLE_VIEWABLE;
		}
	} else {
		embed_window = plugin_instance->fAWSEmbedWindow;
		if (embed_window){
			embedif = pane->fBrowserWindow->fAWSEmbedInterface;
			SLIM_LOG_FUNCENTER(AWSE, MoveWindow, 0, ("(%d,%d) (TPageEditor_DrawEmbed)", in_r->fX, in_r->fY));
			(*embedif->fMoveWindowProc)
				(pane->fAWSPane, embed_window, in_r->fX, in_r->fY);
			SLIM_LOG_FUNCEXIT((""));
			SLIM_LOG_FUNCENTER(AWSE, ShowWindow, 0, ("true (TPageEditor_DrawEmbed)"));
			(*embedif->fShowWindowProc)
				(pane->fAWSPane, in_dc, embed_window, slim_true);
			SLIM_LOG_FUNCEXIT((""));
			page_embed->fEmbedFlag |= SLIM_PAGEEMBED_FLAG_VISIBLE_VIEWABLE;

#ifdef STB_PATCHES_REMOVE_DELAY_BETWEEN_RESIZE_PLUGIN
			
			SLIM_LOG_MSG(("plugin_instance %d", plugin_instance));
			SLIM_NSP_DP(("slim_embed_timer_proc()"));
			plugin_instance->fNPInstance->ndata = plugin_instance;
			SLIM_LOG_FUNCENTER(TNSPlugin_Instance, TimerProc, plugin_instance->fNPInstance, (""));
			if(plugin_instance->fTimerProc)
				(*plugin_instance->fTimerProc)(plugin_instance->fNPInstance);
			SLIM_LOG_FUNCEXIT((""));

			
#endif /* STB_PATCHES_REMOVE_DELAY_BETWEEN_RESIZE_PLUGIN*/
		}
	}
	TNSPlugin_UnlockItem(plugin, page_embed->fPluginPix);
	TPageDepot_UnlockItem(self, in_page_embed_pix);
}

slim_int
TNSPlugin_SetValue(TNSPlugin *self, slim_pix in_pix, slim_int in_type, void *in_value)
{
	TNSPluginInfo info;
	NPError nperr;
	slim_int err = SLIM_E_OK;

	TNSPlugin_LockInfo(self, in_pix, slim_nil, &info);
	if (!info.fClass->fNPPFuncs.setvalue) {
		err = SLIM_E_NOTFOUND;
	} else {	
		nperr = (*info.fClass->fNPPFuncs.setvalue)(info.fNPP, in_type, in_value);
		if (nperr != NPERR_NO_ERROR)
			err = SLIM_E_GENERIC;
	}
	TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
	return err;
}

#ifdef SLIM_CONFIG_USE_MEDIA
slim_bool
TPageDepot_NotifyMediaCandidate(TPageDepot *self, slim_pix in_pix)
{
	TNSPlugin *plugin;
	TPageEmbed *embed;
	slim_int err;
	MIFuncs *mi;
	slim_opaque userdata;
	MP_E mp_err;

	embed = TPageDepot_LockItem(self, in_pix);
	if (embed->fPluginPix != slim_pix_nil) {
		plugin = TPageEditor_NSPlugin(TPageDepot_PageEditor(self));
		err = TNSPlugin_GetMIFuncs(plugin, embed->fPluginPix, &mi, &userdata);
		if (err != SLIM_E_OK) {
			/* do nothing */
			TPageDepot_UnlockItem(self, in_pix);
			return slim_true;
		}
		mp_err = mi->fNotifyCandidateProc(userdata);
		if (mp_err != MI_E_OK) {
			SLIM_ASSERT(mp_err == MP_E_NOMEM);
			TPageDepot_UnlockItem(self, in_pix);
			return slim_false;
		}
	}
	TPageDepot_UnlockItem(self, in_pix);
	return slim_true;
}

slim_int
TNSPlugin_GetMIFuncs(TNSPlugin *self, slim_pix in_pix, MIFuncs **out_mi, slim_opaque *out_userdata)
{
	TNSPluginInfo info;
	NPError nperr;

	if (!TNSPlugin_IsPluginInstanceReady(self, in_pix)) {
		return SLIM_E_WOULDBLOCK;
	}
	TNSPlugin_LockInfo(self, in_pix, slim_nil, &info);
	if (!(info.fClass->fFlag & SLIM_NSPLUGIN_CLSFLG_MEDIA_PLUGIN)) {
		/* not media plugin */
		TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
		return SLIM_E_GENERIC;
	}
	SLIM_ASSERT(info.fClass->fNPPFuncs.getvalue != slim_nil);
	nperr = (*info.fClass->fNPPFuncs.getvalue)(info.fNPP, NPPVNFBMIFuncs, out_mi);
	if (nperr != NPERR_NO_ERROR) {
		/* media plugin is not ready */
		TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
		return SLIM_E_GENERIC;
	}
	nperr = (*info.fClass->fNPPFuncs.getvalue)(info.fNPP, NPPVNFBMIFuncsUserData, out_userdata);
	if (nperr != NPERR_NO_ERROR) {
		/* media plugin is not ready */
		TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
		return SLIM_E_GENERIC;
	}
	TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_USE_MEDIA */
