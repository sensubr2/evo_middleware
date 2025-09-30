/*
	slim_parser_viewercontent.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/www/dom1ifid.h>

/*
 * Dummy element
 */
SLIM_ROM THTMLElementInfo cSlim_Token_HTEL_dummy_viewer_root = {
	{ 0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_HTEL_dummy_viewer_root, 0 },
	SLIM_HTELEM_PARSER_BLOCK, 0, SLIM_DOM1_IF_Element
};
SLIM_ROM THTMLElementInfo cSlim_Token_HTEL_dummy_viewer_system = {
	{ 0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_HTEL_dummy_viewer_system, 0 },
	SLIM_HTELEM_PARSER_BLOCK, 0, SLIM_DOM1_IF_Element
};
SLIM_ROM THTMLElementInfo cSlim_Token_HTEL_dummy_viewer_user = {
	{ 0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_HTEL_dummy_viewer_user, 0 },
	SLIM_HTELEM_PARSER_BLOCK, 0, SLIM_DOM1_IF_Element
};

SLIM_ROM THTMLAttrInfo cSlim_Token_HTAT_dummy_vwrcontent_idx = {
	{ 0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_HTAT_dummy_vwrcontent_idx, 0 }
};


static slim_bool
TViewerContentParser_OpenDummyElement(TViewerContentParser *self, THTMLElementInfo *in_info)
{
	TPageOutline *outline;
	TxxMLInfo *info;
	slim_pix pix, attr_pix;
	TOutlineAttributes *dummy_attr;
	TOutlineNameID nameid;

 	outline = self->fBase.fPageOutline;
	attr_pix = TPageOutline_NewOutlineAttributes(outline);
	if(!attr_pix)
		return slim_false;
	info = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_HTML);
	dummy_attr = TPageOutline_LockItem(outline, attr_pix);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)SLIM_TOKEN_HTAT_dummy_vwrcontent_idx);
	/* Ugh! off holds a viewer content index */
	if (!TOutlineAttributes_AppendItemX(dummy_attr, outline, &nameid, (slim_opaque)self->fCurrentDataIndex, 0, slim_true, 0)) {
		TPageOutline_UnlockItem(outline, attr_pix);
		TPageOutline_DeleteAttributes(outline, attr_pix);
		return slim_false;
	}
	TPageOutline_UnlockItem(outline, attr_pix);

	TOutlineNameID_TK_Init(&nameid, info, (TToken *)in_info);
	pix = TPageOutline_NewElement(outline, &nameid, attr_pix, -1);
	if (pix == slim_pix_nil) {
		TPageOutline_DeleteAttributes(outline, attr_pix);
		return slim_false;
	}
	self->fCurrentDummyPix = pix;
	pix = TPageOutline_FirstChild(outline, self->fDummyRoot);
	pix = TPageOutline_NextItem(outline, pix);
	TPageOutline_ChainChildLast(outline, pix, self->fCurrentDummyPix);
	return slim_true;
}

static THTMLElementInfo *
TViewerContentParser_GetElementInfo(TViewerContentParser *self, slim_pix in_pix)
{
	TOutlineItem *item;
	THTMLElementInfo *info;
	if(TPageOutline_ItemTypeID(self->fBase.fPageOutline, in_pix) != SLIM_OUTLINE_TYPEID_ELEMENT)
		return slim_nil;
	item = TPageOutline_LocateItem(self->fBase.fPageOutline, in_pix);
	info = TOutlineItem_GetHTMLElementInfo(item);
	TPageOutline_UnlocateItem(self->fBase.fPageOutline, in_pix);
	return info;
}

static slim_bool
TViewerContentParser_OpenDocument(TViewerContentParser *self )
{
	TPageOutline *outline;
	TxxMLInfo *info;
	slim_pix root_pix, pix, body_attr_pix;
	TOutlineAttributes *body_attr;
	TOutlineNameID name;
	slim_bool ok;

	outline = self->fBase.fPageOutline;
	root_pix = TPageOutline_OpenDocument(outline, SLIM_MIME_TEXT_HTML);
	if (root_pix == slim_pix_nil)
		return slim_false;
	pix = TPageOutline_NewHTMLElement(outline, SLIM_TOKEN_HTEL_dummy_viewer_root, slim_pix_nil, -1);
	if (pix == slim_pix_nil)
		return slim_false;
	self->fDummyRoot = pix;

	pix = TPageOutline_NewHTMLElement(outline, SLIM_TOKEN_HTEL_head, slim_pix_nil, -1);
	if (pix == slim_pix_nil)
		return slim_false;
	TPageOutline_ChainChildFirst(outline, self->fDummyRoot, pix);

	body_attr_pix = TPageOutline_NewOutlineAttributes(outline);
	if (body_attr_pix == slim_pix_nil)
		return slim_false;
	info = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_HTML);
	body_attr = TPageOutline_LockItem(self->fBase.fPageOutline, body_attr_pix);
	TOutlineNameID_TK_Init(&name, info, (TToken *)SLIM_TOKEN_HTAT_marginheight);
	ok = TOutlineAttributes_AppendItem(body_attr, outline, &name, SLIM_T("0"), 1, SLIM_FLAG_NONE);
	TOutlineNameID_TK_Init(&name, info, (TToken *)SLIM_TOKEN_HTAT_marginwidth);
	ok = ok &&TOutlineAttributes_AppendItem(body_attr, outline, &name, SLIM_T("0"), 1, SLIM_FLAG_NONE);
	TPageOutline_UnlockItem(outline, body_attr_pix);
	if (!ok)
		return slim_false;

	pix = TPageOutline_NewHTMLElement(outline, SLIM_TOKEN_HTEL_body, body_attr_pix, -1);
	if (pix == slim_pix_nil)
		return slim_false;
	TPageOutline_ChainChildLast(outline, self->fDummyRoot, pix);
	
	return slim_true;
}

/* TContentParser member */

#define ViewerContentParser_ParserStoreSize(cls) ((cls)->fParserStoreSize)

static slim_bool
TViewerContentParser_Start(
	TContentParser *base, TContentParserClass *in_class,  TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline, slim_bool in_restart)
{
	TViewerContentParser *self = (TViewerContentParser *)base;
	TViewerContentParserClass *myclass;
	TViewerContent vwrcont = TViewerContentParser_GetViewerContent(self);

	myclass = TViewerContentParser_Class(self);

	self->fFlag = SLIM_FLAG_NONE;
	self->fParserStore = slim_nil;
	self->fCurrentClass = slim_nil;
	self->fCurrentTextDataIndex = 0;
	self->fCurrentDummyPix = slim_pix_nil;
	self->fUserData = slim_nil;
	
	self->fCurrentDataIndex = TViewerContent_GetTextItem(vwrcont, self->fCurrentTextDataIndex);
	if(self->fCurrentDataIndex < 0)
		return slim_false;

	/* Ugh! this has the longer life time */
	self->fParserStore = slim_memory_zeroalloc(ViewerContentParser_ParserStoreSize(myclass));
	if(!self->fParserStore){
		return slim_false;
	}

	if (!TViewerContentParser_OpenDocument(self)){
		slim_memory_free(self->fParserStore);
		return slim_false;
	}

	return slim_true;
}

static slim_bool
TViewerContentParser_StartParser(TViewerContentParser *self)
{
	THTMLElementInfo *dummy;
	slim_int mimetype, flag, charset, err;
	TI18NConvParam *param;
	TViewerContentParserClass *myclass;
	TViewerContent vwrcont = TViewerContentParser_GetViewerContent(self);
	myclass = TViewerContentParser_Class(self);

	flag = TViewerContent_GetFlag(vwrcont, self->fCurrentDataIndex);
	if(flag & SLIM_VIEWERDATA_FLAG_FROM_SYSTEM)
		dummy = SLIM_TOKEN_HTEL_dummy_viewer_system;
	else
		dummy = SLIM_TOKEN_HTEL_dummy_viewer_user;

	mimetype = TViewerContent_MIMEType(vwrcont, self->fCurrentDataIndex);
	self->fCurrentClass = ViewerContentParser_FindParserClass(myclass, mimetype, slim_nil);
	if(self->fCurrentClass == slim_nil)
		return slim_false;

	err = TViewerContent_OpenContentByIndex(vwrcont, self->fCurrentDataIndex, &self->fCurrentContent);
	if(err != SLIM_E_OK){
		self->fCurrentClass = slim_nil;
		return slim_false;
	}
	TContent_SetContentType(self->fCurrentContent, mimetype);

	if (!TViewerContentParser_OpenDummyElement(self, dummy)){
		TContent_Close(self->fCurrentContent);
		self->fCurrentClass = slim_nil;
		return slim_false;
	}

	if(!TContentParser_Start(self->fParserStore, self->fCurrentClass, self->fCurrentContent,
		self->fBase.fNetDoc, self->fBase.fPageOutline)){
		TContent_Close(self->fCurrentContent);
		self->fCurrentClass = slim_nil;
		return slim_false;
	}

	param = TContentDeterminer_I18NConvParam(&self->fBase.fContentDeterminer);
	if(param->fRequestedCharSet == SLIM_CHARSET_UNKNOWN &&
	   param->fAutoDetectLangSet == SLIM_I18N_LANGSET_ANON){
		param = TContentDeterminer_I18NConvParam(&self->fParserStore->fContentDeterminer);
		param->fRequestedCharSet = TViewerContent_CharSet(vwrcont, self->fCurrentDataIndex);
	}
	TContentDeterminer_SetI18NConvParam(&self->fParserStore->fContentDeterminer, param);
	TContentDeterminer_SkipMIMETypeProcess(&self->fParserStore->fContentDeterminer);
	TContentDeterminer_Progress(&self->fParserStore->fContentDeterminer);
	charset = TContentDeterminer_AdoptedCharSet(&self->fParserStore->fContentDeterminer);
	if(charset >= 0){
		TI18NConverter_SetDeterminedCharSet(&self->fParserStore->fI18NConverter, charset);
		if(TI18NConverter_DeterminedCharSet(&self->fBase.fI18NConverter) == SLIM_CHARSET_UNKNOWN){
			/* Ugh! */
			TI18NConverter_SetDeterminedCharSet(&self->fBase.fI18NConverter, charset);
		}
	}

	return slim_true;
}

static void
TViewerContentParser_RewindReadable(TViewerContentParser *self)
{
	TPageOutline_SetReadable(self->fBase.fPageOutline, TPageOutline_Root(self->fBase.fPageOutline), SLIM_DOWN);
	self->fBase.fPageOutline->fFlag &= ~SLIM_OUTLINE_DOCTREEREADY;
}

static slim_int
TViewerContentParser_DoneAll(TViewerContentParser *self)
{
	slim_pix html_pix, head_pix, body_pix;

	if(self->fFlag & SLIM_VIEWERPARSER_FLAG_DONE)
		return SLIM_POLL_DONE;
	
	html_pix = TPageOutline_NewHTMLElement(self->fBase.fPageOutline, SLIM_TOKEN_HTEL_html, slim_pix_nil, -1);
	if(!html_pix){
		self->fFlag |= SLIM_VIEWERPARSER_FLAG_ERROR;
		return SLIM_POLL_ERROR;
	}
	TPageOutline_ChainChildFirst(self->fBase.fPageOutline, TPageOutline_Root(self->fBase.fPageOutline), html_pix);

	head_pix = TPageOutline_FirstChild(self->fBase.fPageOutline, self->fDummyRoot);
	SLIM_ASSERT(TViewerContentParser_GetElementInfo(self, head_pix) == SLIM_TOKEN_HTEL_head);

	body_pix = TPageOutline_NextItem(self->fBase.fPageOutline, head_pix);
	SLIM_ASSERT(TViewerContentParser_GetElementInfo(self, body_pix) == SLIM_TOKEN_HTEL_body);

	TPageOutline_ChainChildFirst(self->fBase.fPageOutline, html_pix, head_pix);
	TPageOutline_ChainChildLast(self->fBase.fPageOutline, html_pix, body_pix);

	self->fFlag |= SLIM_VIEWERPARSER_FLAG_DONE;
	TContentParser_SetDocTreeReady(&self->fBase);
	TPageOutline_SetReadable(self->fBase.fPageOutline, TPageOutline_Root(self->fBase.fPageOutline), SLIM_UP);
	return SLIM_POLL_DONE;
}

static void
TViewerContentParser_DoneOne(TViewerContentParser *self)
{
	slim_pix html_pix, head_pix, body_pix, pix, next_pix, head2_pix;
	slim_int flag;
	slim_bool keep;
	TViewerContent vwrcont = TViewerContentParser_GetViewerContent(self);

	if(!self->fCurrentClass)
		return;

	TContentParser_Tidy(self->fParserStore);
	TContent_Close(self->fCurrentContent);
	self->fCurrentContent = slim_nil;
	self->fCurrentClass = slim_nil;
	self->fCurrentTextDataIndex++;

	html_pix = TPageOutline_FindHTMLElement(self->fBase.fPageOutline);
	if(!html_pix)
		return;
	head_pix = TPageOutline_FindHTMLHeadElement(self->fBase.fPageOutline);
	body_pix = TPageOutline_FindHTMLBodyElement(self->fBase.fPageOutline);

	/* move children of BODY to current dummy */ 
	if(body_pix){
		pix = TPageOutline_FirstChild(self->fBase.fPageOutline, body_pix);
		while(pix){
			next_pix = TPageOutline_NextItem(self->fBase.fPageOutline, pix);
			TPageOutline_ChainChildLast(self->fBase.fPageOutline, self->fCurrentDummyPix, pix);
			pix = next_pix;
		}
	}

	/* merge HEAD contents */
	/* Ugh! almost HEAD contents are processed by TTextHTMLParser_CloseXXX
	 * another restriction is required */
	flag = TViewerContent_GetFlag(vwrcont, self->fCurrentDataIndex);
	if(head_pix && (flag & SLIM_VIEWERDATA_MASK_ENABLE_HEADER)){
		pix = TPageOutline_FirstChild(self->fBase.fPageOutline, head_pix);
		while(pix){
			next_pix = TPageOutline_NextItem(self->fBase.fPageOutline, pix);
			switch(TViewerContentParser_GetElementInfo(self, pix)->fBase.fID){
			case SLIM_TKID_HTEL_title:
				keep = (flag & SLIM_VIEWERDATA_FLAG_ENABLE_TITLE);
				break;
			default:
				keep = slim_false;
				break;
			}

			if(!keep)
				TPageOutline_RemoveItem(self->fBase.fPageOutline, pix);
			pix = next_pix;
		}

		pix = TPageOutline_FirstChild(self->fBase.fPageOutline, self->fDummyRoot);
		if(TViewerContentParser_GetElementInfo(self, pix) == SLIM_TOKEN_HTEL_head){
			head2_pix = pix;
			pix = TPageOutline_FirstChild(self->fBase.fPageOutline, head_pix);
			while(pix){
				next_pix = TPageOutline_NextItem(self->fBase.fPageOutline, pix);
				TPageOutline_ChainChildLast(self->fBase.fPageOutline, head2_pix, pix);
				pix = next_pix;
			}

		}else{
			TPageOutline_ChainChildFirst(self->fBase.fPageOutline, self->fDummyRoot, head_pix);
			head_pix = slim_pix_nil;
		}
	}
	if(head_pix)
		TPageOutline_RemoveItem(self->fBase.fPageOutline, head_pix);
		
	/* move BODY's attribute to dummy */
	if(body_pix){
		slim_pix body_attr_pix;
		TOutlineItem *item;
		item = TPageOutline_LocateItem(self->fBase.fPageOutline, body_pix);
		body_attr_pix = item->uElement.fAttrPix;
		item->uElement.fAttrPix = slim_pix_nil;
		TPageOutline_UnlocateItem(self->fBase.fPageOutline, body_pix);
		TPageOutline_MergeElementAttribute(self->fBase.fPageOutline, self->fCurrentDummyPix, body_attr_pix);
	}
	if(body_pix)
		TPageOutline_RemoveItem(self->fBase.fPageOutline, body_pix);

	TPageOutline_RemoveItem(self->fBase.fPageOutline, html_pix);
}

static slim_int
TViewerContentParser_Progress( TContentParser *base )
{
	slim_int start, max_stay, poll;
	TViewerContentParser *self = (TViewerContentParser *)base;
	TViewerContent vwrcont = TViewerContentParser_GetViewerContent(self);
	
	if(self->fFlag & SLIM_VIEWERPARSER_FLAG_DONE)
		return SLIM_POLL_DONE;
	if(self->fFlag & SLIM_VIEWERPARSER_FLAG_ERROR)
		return SLIM_POLL_ERROR;

	max_stay = *base->fClass->fMaxStayTime;
	start = slimGetTickCount();
	do {
		if(!self->fCurrentClass){
			if(!TViewerContentParser_StartParser(self)){
				self->fFlag |= SLIM_VIEWERPARSER_FLAG_ERROR;
				return SLIM_POLL_ERROR;
			}
		}

		SLIM_LOG_FUNCENTER(TContentParser, Progress, self->fParserStore, (""));
		poll = TContentParser_Progress(self->fParserStore);
		SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(poll)));
		TViewerContentParser_RewindReadable(self);
		if(poll != SLIM_POLL_DONE){
			if(poll == SLIM_POLL_ERROR){
				self->fFlag |= SLIM_VIEWERPARSER_FLAG_ERROR;
				TViewerContentParser_DoneOne(self);
				TViewerContentParser_DoneAll(self);
			}
			return poll;
		}

		TViewerContentParser_DoneOne(self);

		self->fCurrentDataIndex = TViewerContent_GetTextItem(vwrcont, self->fCurrentTextDataIndex);
		if(self->fCurrentDataIndex < 0)
			return TViewerContentParser_DoneAll(self);
	}while(max_stay < 0 || (slimGetTickCount() - start) < max_stay);
	return SLIM_POLL_CONTINUE;
}


static void
TViewerContentParser_Tidy( TContentParser *base)
{
	TViewerContentParser *self = (TViewerContentParser *)base;

	if (base->fFlag & SLIM_CONTPARSER_STARTED) {
		if (self->fCurrentClass)
			TContentParser_Tidy(self->fParserStore);
		if (self->fParserStore) {
			slim_memory_free(self->fParserStore);
			self->fParserStore = slim_nil;
		}
	}
}

static void
TViewerContentParser_Abort( TContentParser *base)
{
	TViewerContentParser *self = (TViewerContentParser *)base;
	TViewerContentParser_DoneOne(self);
	TViewerContentParser_DoneAll(self);
}

/****************
 * Class method *
 ****************/

TContentParserClass *
ViewerContentParser_FindParserClass(TViewerContentParserClass *in_class, slim_int in_mimetype, slim_int *out_index)
{
	slim_int i;
	if(out_index)
		*out_index = -1;
	if(in_mimetype == SLIM_MIME_UNKNOWN)
		return slim_nil;
	for(i=0; i < SLIM_VIEWERPARSER_MAX_PARSERCLASSES; i++){
		if(in_class->fParserClassStore[i].fMIMEType == in_mimetype){
			if(out_index)
				*out_index = i;
			return in_class->fParserClassStore[i].fClass;
		}else if(in_class->fParserClassStore[i].fMIMEType == SLIM_MIME_UNKNOWN){
			if(out_index)
				*out_index = i;
			break;
		}
	}
	return slim_nil;
}

slim_bool
ViewerContentParser_RegisterParserClass(TViewerContentParserClass *in_class, slim_int in_mimetype, TContentParserClass *in_parserclass, slim_int in_instancesize, TContentParserClass **out_prevclass)
{
	slim_int index;
	TContentParserClass *prevcls;

	prevcls = ViewerContentParser_FindParserClass(in_class, in_mimetype, &index);
	if(index < 0)
		return slim_false;

	in_class->fParserClassStore[index].fMIMEType = in_mimetype;
	in_class->fParserClassStore[index].fClass = in_parserclass;
	in_class->fParserStoreSize = SLIM_MAX(in_class->fParserStoreSize, in_instancesize);
	if(out_prevclass)
		*out_prevclass = prevcls;
	return slim_true;
}

void
ViewerContentParser_Initialize(TViewerContentParserClass *in_class, TURLSchemeInfoClass *in_scheme_class,
							   TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class,
							   TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time)
{
	slim_int i;
	ContentParser_Initialize(&in_class->fBase, in_scheme_class,
		in_cdatafmt_class, in_dtmn_class, in_schema_store, in_max_stay_time);

	in_class->fBase.fStartProc = TViewerContentParser_Start;
	in_class->fBase.fParseProc = slim_nil;
	in_class->fBase.fProgressProc = TViewerContentParser_Progress;
	in_class->fBase.fAbortProc = TViewerContentParser_Abort;
	in_class->fBase.fTidyProc = TViewerContentParser_Tidy;
	in_class->fBase.fTidyForRestartProc = TViewerContentParser_Tidy;
	in_class->fBase.fInitCDATAFormatter = TTextHTMLParser_InitCDATAFormatter;

	for(i=0; i < SLIM_VIEWERPARSER_MAX_PARSERCLASSES; i++){
		in_class->fParserClassStore[i].fMIMEType = SLIM_MIME_UNKNOWN;
		in_class->fParserClassStore[i].fClass = slim_nil;
	}
	in_class->fParserStoreSize = 0;
}

void
ViewerContentParser_Finalize(TViewerContentParserClass *in_class)
{
}

