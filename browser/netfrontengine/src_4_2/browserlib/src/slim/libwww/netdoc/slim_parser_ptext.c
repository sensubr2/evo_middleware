/*
	slim_parser_ptext.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>


/*
 * text/plain parser
 */

static slim_bool
TPTextParser_WriteOpenElement(TAnonymousParser *self)
{
	slim_pix pix;
	TOutlineNameID nameid;

	if (!TOutlineNameID_FS_Init(&nameid, &self->fBase.fClass->fSchemaStore->fAnonInfo, SLIM_T(""), 0))
		return slim_false;
	pix = TPageOutline_NewElement(self->fBase.fPageOutline, &nameid, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (pix == slim_pix_nil)
		return slim_false;
	TPageOutline_ChainChildLast(self->fBase.fPageOutline, TPageOutline_Root(self->fBase.fPageOutline), pix);
	self->fUserData = (slim_opaque)pix;

	TPageOutline_SetReadable(self->fBase.fPageOutline, pix, SLIM_DOWN);
	return slim_true;
}

static void
TPTextParser_WriteCloseElement(TAnonymousParser *self)
{
	slim_pix elem_pix;

	elem_pix = (slim_pix)self->fUserData;
	TPageOutline_SetReadable(self->fBase.fPageOutline, elem_pix, SLIM_UP);
}

static slim_int
TPTextParser_ContentRead(TContent in_content,
		       void *in_data,
		       slim_int *inout_len,
			   slim_int in_offset,
		       slim_int in_charset,
		       slim_bool in_eod,
		       slim_opaque in_arg )
{
	TAnonymousParser *self = (TAnonymousParser *)in_arg;
	slim_pix elem_pix, pix;

	if(!(self->fBase.fPageOutline->fFlag & SLIM_OUTLINE_DOCTREEREADY))
		TContentParser_SetDocTreeReady(&self->fBase);

	elem_pix = (slim_pix)self->fUserData;
	pix = TPageOutline_AppendText(self->fBase.fPageOutline, elem_pix, in_data, *inout_len, SLIM_OUTLINE_TEXTFLAG_PRE | SLIM_OUTLINE_TEXTFLAG_TAB, -1);

	if(!pix){
		return SLIM_POLL_ERROR; 
	}
	TPageOutline_SetReadable(self->fBase.fPageOutline, pix, SLIM_DOWN);
	self->fBase.fPageOutline->fContentLen += *inout_len;

	if (in_eod){
		TPTextParser_WriteCloseElement(self);
		self->fBase.fPageOutline->fFlag |= SLIM_OUTLINE_DOCTREEPREPARED;
		TPageOutline_SetReadable(self->fBase.fPageOutline, TPageOutline_Root(self->fBase.fPageOutline), SLIM_UP);
		return SLIM_POLL_DONE;
	}

	return SLIM_POLL_CONTINUE;
}

static slim_bool
TPTextParser_Start( TContentParser *base, TContentParserClass *in_class,
		  TContent in_content, TNetDoc *in_netdoc,
		  TPageOutline *in_outline, slim_bool in_restart)
{
	TAnonymousParser *self = (TAnonymousParser *)base;

	self->fUserData = slim_nil;

	TContentReader_SetReadProc(&base->fContentReader.Base, TPTextParser_ContentRead, (slim_opaque)self);

	if(!TPTextParser_WriteOpenElement(self))
		return slim_false;
	return slim_true;
}

static slim_int
TPTextParser_Progress( TContentParser *in_self )
{
	slim_int result;
	SLIM_LOG_FUNCENTER(TContentReader, Progress, &in_self->fContentReader.Base, (""));
	result = TContentReader_Progress(&in_self->fContentReader.Base);
	SLIM_LOG_FUNCEXIT(("ret=%d", result));
	return result;
}

static void
TPTextParser_Abort( TContentParser *base)
{
	TAnonymousParser *self = (TAnonymousParser *)base;
	TPTextParser_WriteCloseElement(self);
	self->fBase.fPageOutline->fFlag |= SLIM_OUTLINE_DOCTREEPREPARED;
}

static void
TPTextParser_Tidy( TContentParser *base)
{
}

static void
PTextParser_Initialize(TPTextParserClass *in_class, TURLSchemeInfoClass *in_scheme_class,
					   TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class,
					   TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time)
{
	ContentParser_Initialize(&in_class->fBase, in_scheme_class,
		in_cdatafmt_class, in_dtmn_class, in_schema_store, in_max_stay_time);
	in_class->fBase.fStartProc = TPTextParser_Start;
	in_class->fBase.fParseProc = slim_nil;
	in_class->fBase.fProgressProc = TPTextParser_Progress;
	in_class->fBase.fAbortProc = TPTextParser_Abort;
	in_class->fBase.fTidyProc = TPTextParser_Tidy;
	in_class->fBase.fCreateElementProc = slim_nil;
	in_class->fBase.fTidyForRestartProc = TPTextParser_Tidy;
}

static void
PTextParser_Finalize(TPTextParserClass *in_class)
{
}


/*
 * PageMaker
 */


typedef struct TPTextPageMakerCtx_ TPTextPageMakerCtx;
struct TPTextPageMakerCtx_ {
	slim_int fFlag;
	slim_pix fRootPix;
	slim_pix fElemPix;
	TPageOutlineTraverse fTrav;
};

#define TPTextPageMaker_LockCtx(self) ((TPTextPageMakerCtx *)slim_handle_lock((slim_handle)(self)->fUserData))
#define TPTextPageMaker_UnlockCtx(self) slim_handle_unlock((slim_handle)(self)->fUserData)


enum {
	SLIM_PTXTPMKCTX_SETGET_Flag,
	SLIM_PTXTPMKCTX_SETGET_RootPix,
	SLIM_PTXTPMKCTX_SETGET_ElemPix,
	SLIM_PTXTPMKCTX_SETGET_Trav,
	SLIM_PTXTPMKCTX_SETGETs
};

#define TPTextPageMaker_SetFlag(self,flag) ((slim_int)TPTextPageMaker_SetGetCtx((self), SLIM_PTXTPMKCTX_SETGET_Flag, slim_false, (slim_opaque)(flag)))
#define TPTextPageMaker_Flag(self) ((slim_int)TPTextPageMaker_SetGetCtx((self), SLIM_PTXTPMKCTX_SETGET_Flag, slim_true, slim_nil))
#define TPTextPageMaker_SetRootPix(self,pix) ((slim_pix)TPTextPageMaker_SetGetCtx((self), SLIM_PTXTPMKCTX_SETGET_RootPix, slim_false, (slim_opaque)(pix)))
#define TPTextPageMaker_RootPix(self) ((slim_pix)TPTextPageMaker_SetGetCtx((self), SLIM_PTXTPMKCTX_SETGET_RootPix, slim_true, slim_nil))
#define TPTextPageMaker_SetElemPix(self,pix) ((slim_pix)TPTextPageMaker_SetGetCtx((self), SLIM_PTXTPMKCTX_SETGET_ElemPix, slim_false, (slim_opaque)(pix)))
#define TPTextPageMaker_ElemPix(self) ((slim_pix)TPTextPageMaker_SetGetCtx((self), SLIM_PTXTPMKCTX_SETGET_ElemPix, slim_true, slim_nil))
#define TPTextPageMaker_SetTrav(self,trav) (TPTextPageMaker_SetGetCtx((self), SLIM_PTXTPMKCTX_SETGET_Trav, slim_false, (slim_opaque)(trav)))
#define TPTextPageMaker_Trav(self,trav) (TPTextPageMaker_SetGetCtx((self), SLIM_PTXTPMKCTX_SETGET_Trav, slim_true, (slim_opaque)(trav)))


static slim_opaque
TPTextPageMaker_SetGetCtx(TAnonymousPageMaker *self, slim_int in_which, slim_bool in_get, slim_opaque inout_arg)
{
	TPTextPageMakerCtx *ctx;
	slim_opaque result;

	result = (slim_opaque)0;
	ctx = TPTextPageMaker_LockCtx(self);
	switch(in_which){
	case SLIM_PTXTPMKCTX_SETGET_Flag:
		if(in_get)
			result = (slim_opaque)ctx->fFlag;
		else
			ctx->fFlag |= (slim_int)inout_arg;
		break;
	case SLIM_PTXTPMKCTX_SETGET_RootPix:
		if(in_get)
			result = (slim_opaque)ctx->fRootPix;
		else
			ctx->fRootPix = (slim_pix)inout_arg;
		break;
	case SLIM_PTXTPMKCTX_SETGET_ElemPix:
		if(in_get)
			result = (slim_opaque)ctx->fElemPix;
		else
			ctx->fElemPix = (slim_pix)inout_arg;
		break;
	case SLIM_PTXTPMKCTX_SETGET_Trav:
		if(in_get)
			*(TPageOutlineTraverse *)inout_arg = ctx->fTrav;
		else
			ctx->fTrav = *(TPageOutlineTraverse *)inout_arg;
		break;
	}
	TPTextPageMaker_UnlockCtx(self);
	return result;
}

static slim_bool
TPTextPageMaker_InitStyle(TAnonymousPageMaker *self, slim_bool in_root, TElementStyle *out_style)
{
	TElementStyleInitializer style_init;
	TElementStyle empty_style;
	slim_int margin_width, margin_height;

	TElementStyle_Initialize(&empty_style, &TPageMaker_PageDepot(self)->fElementStyleClass);
	TElementStyle_Initialize(out_style, &TPageMaker_PageDepot(self)->fElementStyleClass);

	if (!ElementStyle_StartInit(&style_init, &TPageMaker_PageDepot(self)->fElementStyleClass, out_style, &empty_style, SLIM_STYLE_TYPE_BROWSER)){
		return slim_false;
	}

	ElementStyle_Init_AddEnum(&style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BLOCK);
	if(in_root){
		ElementStyle_Init_AddColor(&style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_RGB(255,255,255));

		if (TPageMaker_PageLayout(self)->fReqMarginWidth != -1)
			margin_width = TPageMaker_PageLayout(self)->fReqMarginWidth;
		else
			margin_width = TBrowserPane_CanvasMarginWidth(TPageMaker_Pane(self));
		if (TPageMaker_PageLayout(self)->fReqMarginHeight != -1)
			margin_height = TPageMaker_PageLayout(self)->fReqMarginHeight;
		else
			margin_height = TBrowserPane_CanvasMarginHeight(TPageMaker_Pane(self));
		
		ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX, margin_height);
		ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_MARGIN_RIGHT, SLIM_STYLE_UNIT_PX, margin_width);
		ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX, margin_height);
		ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_MARGIN_LEFT, SLIM_STYLE_UNIT_PX, margin_width);
	}else{
		ElementStyle_Init_AddEnum(&style_init, SLIM_STYLE_NAME_WHITE_SPACE, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_PRE);
	}

	ElementStyle_EndInit(&style_init);
	TElementStyle_Tidy(&empty_style, &TPageMaker_PageDepot(self)->fElementStyleClass);
	return slim_true;	
}

static slim_bool
TPTextPageMaker_FormatRoot(TAnonymousPageMaker *self)
{
	slim_pix pix;
	TElementStyle style;
	if(!TPTextPageMaker_InitStyle(self, slim_true, &style))
		return slim_false;

	TPageLayout_StartBody(self->fBase.fPageLayout);
	pix = TPageEditor_PrepareRoot(self->fBase.fPageEditor, &style);

	TElementStyle_Tidy(&style, &TPageMaker_PageDepot(self)->fElementStyleClass);
	if(!pix)
		return slim_false;

	TPTextPageMaker_SetRootPix(self, pix);
	return slim_true;
}

static slim_bool
TPTextPageMaker_FormatElement(TAnonymousPageMaker *self, slim_pix in_pix)
{
	TElementStyle style;
	slim_pix elem_pix, root_pix;
	slim_bool ok;

	if(!TPTextPageMaker_InitStyle(self, slim_false, &style))
		return slim_false;

	root_pix = TPTextPageMaker_RootPix(self);
	elem_pix = TPTextPageMaker_ElemPix(self);
	ok = TPageEditor_AppendElement(self->fBase.fPageEditor, root_pix, &self->fBase.fBeforeThis, in_pix, &style, &elem_pix);
	TElementStyle_Tidy(&style, &TPageMaker_PageDepot(self)->fElementStyleClass);
	if (!ok)
		return slim_false;

	TPTextPageMaker_SetElemPix(self, elem_pix);
	return slim_true;
}

static slim_bool
TPTextPageMaker_FormatText(TAnonymousPageMaker *self, slim_pix in_pix, TOutlineItem *in_item)
{
	TPTextBox_Text *item = (TPTextBox_Text *)in_item;

	return TPageEditor_AppendText(self->fBase.fPageEditor, TPTextPageMaker_ElemPix(self), &self->fBase.fBeforeThis,
		in_item->uText.fOffset, in_item->uText.fLength, &item->fEditorTextNode);
}

static slim_int
TPTextPageMaker_Progress(TPageMaker *base)
{
	TAnonymousPageMaker *self = (TAnonymousPageMaker *)base;
	slim_int start, max_stay_time, to_dir, dir;
	slim_pix to_pix, pix;
	slim_bool ok;
	TPageOutline *outline;
	TOutlineItem *item;
	TPageOutlineTraverse trav;
	TPageEditor *editor;
	
	if(TPTextPageMaker_Flag(self) & SLIM_POLL_DONEBIT)
		return SLIM_POLL_DONE;

	max_stay_time = TPageMaker_Browser(self)->fPref.fPageMakerMaxStayTime;
	start = slimGetTickCount();

	outline = TPageMaker_PageOutline(self);
	editor = TPageMaker_PageEditor(self);
	TPageOutline_Readable(outline, &to_pix, &to_dir);
	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;

	ok = slim_true;
	TPTextPageMaker_Trav(self, &trav);
	do {
		if (TPageOutlineTraverse_Visited(&trav, to_pix, to_dir))
			break;
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		
		item = TPageOutline_LockItem(outline, pix);
		switch(item->uObject.fType->fID){
		case SLIM_OUTLINE_TYPEID_ROOT:
			if(dir == SLIM_DOWN)
				ok = TPTextPageMaker_FormatRoot(self);
			break;
		case SLIM_OUTLINE_TYPEID_ELEMENT:
			if(dir == SLIM_DOWN){
				ok = TPTextPageMaker_FormatElement(self, pix);
			}else{
				ok = TPageEditor_AppendCloseElement(editor, &self->fBase.fBeforeThis, TPTextPageMaker_ElemPix(self));
			}
			break;
		case SLIM_OUTLINE_TYPEID_TEXT:
			if(dir == SLIM_DOWN)
				ok = TPTextPageMaker_FormatText(self, pix, item);
			break;
		}
		TPageOutline_UnlockItem(outline, pix);
		if(!ok){
			TPTextPageMaker_SetFlag(self, SLIM_POLL_ERROR);
			break;
		}
		if (TPageOutlineTraverse_Visited(&trav, TPageOutline_Root(outline), SLIM_UP)){
			TPTextPageMaker_SetFlag(self, SLIM_POLL_DONE);
			break;
		}

	} while (max_stay_time < 0 ? slim_true : (slimGetTickCount() - start) < max_stay_time);

	TPTextPageMaker_SetTrav(self, &trav);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;

	if(TPTextPageMaker_Flag(self) & SLIM_POLL_DONEBIT){
		TEditorFormatState format_state;
		format_state.fMode = SLIM_EDITOR_FORMAT_APPENDED;
		TPageEditor_FormatAll(editor, &format_state);
		TPageEditor_NotifyAppendFinished(editor);
		return ok ? SLIM_POLL_DONE : SLIM_POLL_ERROR;
	}
	return ok ? SLIM_POLL_CONTINUE : SLIM_POLL_ERROR;
}

static slim_bool
TPTextPageMaker_Start(TPageMaker *in_self, TPageMakerClass *in_class, TNetDoc *in_netdoc, TBrowserPane *in_pane)
{
	TAnonymousPageMaker *self = (TAnonymousPageMaker *)in_self;
	slim_handle hndl;
	TPageOutlineTraverse trav;

	hndl = slim_handle_zeroalloc(sizeof(TPTextPageMakerCtx));
	if(!hndl)
		return slim_false;
	self->fUserData = (slim_opaque)hndl;

	TPageOutlineTraverse_Initialize(&trav, TPageMaker_Root(self), SLIM_DOWN);
	TPTextPageMaker_SetTrav(self, &trav);
	return slim_true;
}

static void
TPTextPageMaker_Abort(TPageMaker *in_self)
{
	TAnonymousPageMaker *self = (TAnonymousPageMaker *)in_self;
	TPTextPageMaker_SetFlag(self, SLIM_POLL_DONEBIT);
}

static void
TPTextPageMaker_Tidy(TPageMaker *in_self, slim_int in_reason)
{
	TAnonymousPageMaker *self = (TAnonymousPageMaker *)in_self;

	slim_handle_free((slim_handle)self->fUserData);
}

static void
PTextPageMaker_Initialize(TPTextPageMakerClass *in_class)
{
	PageMaker_Initialize(&in_class->fBase);
	in_class->fBase.fPageMakerType = SLIM_PAGEMAKER_HTML_CSS; /* Ugh! */
	in_class->fBase.fStartProc = TPTextPageMaker_Start;
	in_class->fBase.fTidyProc = TPTextPageMaker_Tidy;
	in_class->fBase.fProgressProc = TPTextPageMaker_Progress;
	in_class->fBase.fAbortProc = TPTextPageMaker_Abort;
}

static void
PTextPageMaker_Finalize(TPTextPageMakerClass *in_class)
{
}

static slim_bool
PTextPageMaker_NotifyStart(TNetDoc *in_netdoc)
{
	TBrowserPane *pane = in_netdoc->fNetDocChain->fPane;

	return TPageMaker_Start((TPageMaker *)&pane->fPageMakerStore, &TBrowserPane_Browser(pane)->fPTextPageMakerClass.fBase, in_netdoc, pane);
}

static slim_int
PTextPageMaker_ItemSize(slim_int in_outline_item_type, TOutlineNameID *in_nameid, slim_int in_default_size)
{
	if (in_outline_item_type == SLIM_OUTLINE_TYPEID_TEXT)
		return sizeof(TPTextBox_Text);
	return in_default_size;
}

static void
PTextPageMaker_InitNetDocProcessor( TNetDocProcessorClass *procclass )
{
	procclass->fStartProc = PTextPageMaker_NotifyStart;
	procclass->fItemSizeProc = PTextPageMaker_ItemSize;
}

/*
 * Utility
 */

slim_bool
TBrowser_PTextInitialize(TBrowser *self)
{
	slim_pix pix;

	PTextParser_Initialize(&self->fPTextParserClass, &self->fURLSchemeInfoClass, &self->fCDATAFormatterClass,
		&self->fContentDeterminerClass, &self->fSchemaStore, &self->fPref.fContentParserMaxStayTime);
	PTextPageMaker_Initialize(&self->fPTextPageMakerClass);

	PTextPageMaker_InitNetDocProcessor(&self->fPTextProcessorClass);
	

	pix = ContentHandler_NewInternalHandler(&self->fContentHandlerClass, &self->fPTextParserClass.fBase, &self->fPTextProcessorClass);
	if(!pix)
		return slim_false;

	if(!ContentHandler_SetHandler(&self->fContentHandlerClass, SLIM_MIME_TEXT_PLAIN, pix, slim_nil))
		return slim_false;
	return slim_true;
}

void
TBrowser_PTextFinalize(TBrowser *self)
{
	PTextPageMaker_Finalize(&self->fPTextPageMakerClass);
	PTextParser_Finalize(&self->fPTextParserClass);
}
