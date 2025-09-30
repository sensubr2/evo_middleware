/*
	slim_transformer_atom.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/www/ml/feed/atomel.h>
#include <slim/private/www/ml/feed/atomat.h>
#include <slim/private/token/xmlat.h>

#ifdef SLIM_CONFIG_USE_ATOM

/* THTMLStripParser */

#define SLIM_HTML_STRIP_TOKEN_HANDLER_REF_BUF_LEN 24

static slim_int THTMLStripTokenHandler_HandleToken(TTokenHandler *base, TxxToken *in_token, slim_opaque in_user_data);

void
HTMLStripTokenHandler_Initialize(THTMLStripTokenHandlerClass *in_class, TCDATAFormatterClass *in_cdatafmt_class)
{
	TokenHandler_Initialize(&in_class->fBase, THTMLStripTokenHandler_HandleToken);
	in_class->fCDATAFormatterClass = in_cdatafmt_class;
}

void
HTMLStripTokenHandler_Finalize(THTMLStripTokenHandlerClass *in_class)
{
	TokenHandler_Finalize(&in_class->fBase);
}

static slim_bool
HTMLStripTokenHandler_ParseReference(TCDATAFormatter *in_self, slim_char *in_s, slim_int in_len,
									 slim_bool in_has_semicolon, slim_int *out_code, slim_int in_mode)
{
	THTMLEntityInfo *info;

	if(in_s[0] == SLIM_C('#')) /* CharRef has been parsed by xxMLTokenizer_ParseReference */
		return slim_false;

	info = HTMLEntityInfo_CaseFindSS(in_s, in_len);
	if (info == slim_nil)
		return slim_false;
	if(!in_has_semicolon && !(info->fFlag & SLIM_HTMLENTITY_FLAG_NOSEMICOLON))
		return slim_false;
	*out_code = info->fCode;
	return slim_true;
}

void
THTMLStripTokenHandler_Initialize(THTMLStripTokenHandler *self, THTMLStripTokenHandlerClass *in_class, TString in_output)
{
	self->fText = in_output;
	TString_StartFormat(self->fText, &self->fFormatCookie);
	TCDATAFormatter_Init(&self->fCDATAFormatter, in_class->fCDATAFormatterClass, slim_nil);
	TCDATAFormatter_SetParseReferenceProc(&self->fCDATAFormatter, HTMLStripTokenHandler_ParseReference);
	TTokenHandler_Initialize(&self->fBase, &in_class->fBase);
}

void
THTMLStripTokenHandler_Finalize(THTMLStripTokenHandler *self)
{
	TCDATAFormatter_Tidy(&self->fCDATAFormatter);
	TTokenHandler_Tidy(&self->fBase);
	TString_EndFormat(self->fText, &self->fFormatCookie);
}

static slim_int
THTMLStripTokenHandler_AppendText(THTMLStripTokenHandler *self, slim_char *in_s, slim_int in_len)
{
	slim_bool ok;

	ok = TString_FormatSS(self->fText, &self->fFormatCookie, in_s, in_len);
	if (!ok)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static slim_int
THTMLStripTokenHandler_HandleReference(THTMLStripTokenHandler *self, TxxMLToken *in_token)
{
	slim_int len;
	slim_bool has_semicolon;
	slim_char buf[SLIM_HTML_STRIP_TOKEN_HANDLER_REF_BUF_LEN], *s;

	has_semicolon = (in_token->fBase.fWhole.s[in_token->fBase.fWhole.len - 1] == SLIM_C(';'));
	len = TCDATAFormatter_ResolveReferenceByCase(&self->fCDATAFormatter, slim_nil, in_token->u.Ref.s, in_token->u.Ref.len,
												 has_semicolon, in_token->fBase.fCharSet, SLIM_CDATAFMT_CASE_GENERIC);
	if (len < 0 || len > SLIM_HTML_STRIP_TOKEN_HANDLER_REF_BUF_LEN) {
		s = in_token->u.Ref.s;
		len = in_token->u.Ref.len;
	} else {
		len = TCDATAFormatter_ResolveReferenceByCase(&self->fCDATAFormatter, buf, in_token->u.Ref.s, in_token->u.Ref.len,
													 has_semicolon, in_token->fBase.fCharSet, SLIM_CDATAFMT_CASE_GENERIC);
		s = buf;
	}
	return THTMLStripTokenHandler_AppendText(self, s, len);
}

static slim_int 
THTMLStripTokenHandler_HandleToken(TTokenHandler *base, TxxToken *in_token, slim_opaque in_user_data)
{
	THTMLStripTokenHandler *self = (THTMLStripTokenHandler *)base;
	TxxMLToken *token = (TxxMLToken *)in_token;
	slim_int err = SLIM_E_GENERIC, t_err = SLIM_TKHNDL_E_GENERIC;

	switch (in_token->fType) {
	case SLIM_xxMLTOKEN_TYPE_StartTag:
	case SLIM_xxMLTOKEN_TYPE_EmptyTag:
	case SLIM_xxMLTOKEN_TYPE_EndTag:
	case SLIM_xxMLTOKEN_TYPE_Comment:
	case SLIM_xxMLTOKEN_TYPE_DTD:
	case SLIM_xxMLTOKEN_TYPE_PI:
		err = SLIM_E_OK;
		break;
	case SLIM_xxMLTOKEN_TYPE_Reference:
		err = THTMLStripTokenHandler_HandleReference(self, token);
		break;
	case SLIM_xxMLTOKEN_TYPE_CDSect:
		err = THTMLStripTokenHandler_AppendText(self, token->u.CDSect.s, token->u.CDSect.len);
		break;
	case SLIM_xxMLTOKEN_TYPE_Text:
		err = THTMLStripTokenHandler_AppendText(self, token->u.Text.s, token->u.Text.len);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	switch (err) {
	case SLIM_E_OK:
		t_err = SLIM_TKHNDL_E_OK;
		break;
	case SLIM_E_NOMEM:
		t_err = SLIM_TKHNDL_E_NOMEM;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return t_err;
}

void
HTMLStripParser_Initialize(THTMLStripParserClass *in_class, TCDATAFormatterClass *in_cdatafmt_class)
{
	HTMLStripTokenHandler_Initialize(&in_class->fTokenHandlerClass, in_cdatafmt_class);
	HTMLTokenizer_Initialize(&in_class->fTokenizerClass);
}

void
HTMLStripParser_Finalize(THTMLStripParserClass *in_class)
{
	HTMLTokenizer_Finalize(&in_class->fTokenizerClass);
	HTMLStripTokenHandler_Finalize(&in_class->fTokenHandlerClass);
}

slim_int
THTMLStripParser_Initialize(THTMLStripParser *self, THTMLStripParserClass *in_class, TString in_output)
{
	slim_bool ok;

	self->fClass = in_class;
	ok = TTokenizer_Init(&self->fTokenizer.fBase.fBase, &in_class->fTokenizerClass.fBase.fBase);
	if (!ok)
		return SLIM_E_NOMEM;
	THTMLStripTokenHandler_Initialize(&self->fTokenHandler, &in_class->fTokenHandlerClass, in_output);
	TReader_Initialize(&self->fReader, &self->fTokenizer.fBase.fBase, &self->fTokenHandler.fBase, (slim_opaque)0);
	return SLIM_E_OK;
}

void
THTMLStripParser_Finalize(THTMLStripParser *self)
{
	TReader_Tidy(&self->fReader);
	THTMLStripTokenHandler_Finalize(&self->fTokenHandler);
	TTokenizer_Tidy(&self->fTokenizer.fBase.fBase);
}

slim_int
THTMLStripParser_Parse(THTMLStripParser *self, TReaderInput *in_input, slim_int in_maxstay)
{
	slim_int r_err, err = SLIM_E_GENERIC;

	r_err = TReader_Parse(&self->fReader, in_input, in_maxstay);
	switch (r_err) {
	case SLIM_READER_E_EOF:
		err = SLIM_E_OK;
		break;
	case SLIM_READER_E_WOULDBLOCK:
		err = SLIM_E_WOULDBLOCK;
		break;
	case SLIM_READER_E_IOSLEEP:
		err = SLIM_E_IOSLEEP;
		break;
	case SLIM_READER_E_NOMEM:
		err = SLIM_E_NOMEM;
		break;
	case SLIM_READER_E_GENERIC:
		err = SLIM_E_GENERIC;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return err;
}

slim_int
HTMLStripParser_MakeStrippedHTMLString(THTMLStripParserClass *in_class, TString in_str, slim_int in_charset, TString *out_str)
{
	slim_int err;
	THTMLStripParser parser;
	TReaderInput input;
	slim_char *s;

	*out_str = String_NewSS(slim_nil, 0);
	if (*out_str == slim_nil)
		return SLIM_E_NOMEM;
	err = THTMLStripParser_Initialize(&parser, in_class, *out_str);
	if (err == SLIM_E_OK) {
		s = TString_Lock(in_str);
		TReaderInput_Initialize(&input, s, TString_Length(in_str), in_charset, slim_true);
		err = THTMLStripParser_Parse(&parser, &input, -1);
		TReaderInput_Finalize(&input);
		TString_Unlock(in_str);
		THTMLStripParser_Finalize(&parser);
	}
	if (err != SLIM_E_OK)
		goto err_exit;
	return SLIM_E_OK;

 err_exit:
	TString_Delete(*out_str);
	*out_str = slim_nil;
	SLIM_ASSERT(err == SLIM_E_NOMEM || err == SLIM_E_GENERIC);
	return err;
}

/* TAtomTransformer */

struct TAtomBox_Element_ {
	TOutlineItem_Element fBase;
};
typedef struct TAtomBox_Element_ TAtomBox_Element;

struct TAtomBox_Text_ {
	TOutlineItem_Text fBase;
};
typedef struct TAtomBox_Text_ TAtomBox_Text;

static slim_bool
atom_ss_isuffix_ss(slim_char *in_s, slim_int in_slen, slim_char *in_t, slim_int in_tlen)
{
	if (in_slen < in_tlen) {
		return slim_false;
	}
	SLIM_SS_FORWARD(in_s, in_slen, in_slen - in_tlen);
	return slim_ss_istreq_ss(in_s, in_slen, in_t, in_tlen);
}

static void
TAtomTransformer_ReadTextConstructsAttrs(TAtomTransformer *self, TPageOutline *in_outline, slim_pix in_attr_pix, slim_int *out_mimetype, slim_bool *out_base64)
{
	TOutlineAttributesReader reader;
	TOutlineNameID *id;
	TAtomAttrInfo *atom_attr_info;
	slim_char *s;
	slim_int slen;
	slim_bool text;

	text = slim_true;
	*out_mimetype = SLIM_MIME_UNCERTAIN;

	TOutlineAttributesReader_Start(&reader, in_outline, in_attr_pix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)) {
		atom_attr_info = TOutlineNameID_ToAtomAttrInfo(id);
		if (atom_attr_info) {
			switch (atom_attr_info->fBase.fID) {
			case SLIM_TKID_ATOMAT_mode:
				/* Ugh!: Base64 encoded text is not supported */
				break;
			case SLIM_TKID_ATOMAT_type:
				slim_ss_zapwhite(&s, &slen);
				if (slim_ss_streq_ss(s, slen, SLIM_T("text"), 4)) {
					*out_mimetype = SLIM_MIME_TEXT_PLAIN;
				} else if (slim_ss_streq_ss(s, slen, SLIM_T("html"), 4)) {
					/* Ugh!: "html" is a HTML snippet, not "text/html" */
					*out_mimetype = SLIM_MIME_TEXT_HTML;
				} else if (slim_ss_streq_ss(s, slen, SLIM_T("xhtml"), 5)) {
					/* Ugh!: "xhtml" is a xhtml:div, not "application/xhtml+xml" */
					*out_mimetype = SLIM_MIME_APPLICATION_XHTML;
				} else {
					/* RFC 4287: 4.1.3.3. Processing Model */
					text = (slim_ss_iprefix_ss(s, slen, SLIM_T("text/"), 5)
							|| atom_ss_isuffix_ss(s, slen, SLIM_T("+xml"), 4)
							|| atom_ss_isuffix_ss(s, slen, SLIM_T("/xml"), 4));
					*out_mimetype = MIMEInfo_IDFindSS(self->fBase.fClass->fMIMEInfoClass, s, slen);
				}
				break;
			default:
				break;
			}
		}
	}
	TOutlineAttributesReader_End(&reader);
	if (*out_mimetype == SLIM_MIME_UNCERTAIN)
		*out_mimetype = SLIM_MIME_TEXT_PLAIN;
	if (out_base64) {
		*out_base64 = !text;
	}
}

static slim_int
TAtomTransformer_MakeTextConstructsString(TAtomTransformer *self, TPageOutline *in_outline, slim_pix in_pix, TOutlineItem *in_item,
										  TString *out_str, slim_int *out_mimetype)
{
	slim_int err;

	TAtomTransformer_ReadTextConstructsAttrs(self, in_outline, in_item->uElement.fAttrPix, out_mimetype, slim_nil);
	err = TPageOutline_CatTextChildren(in_outline, in_pix, out_str, slim_nil, SLIM_FLAG_NONE);
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOMEM || err == SLIM_E_NOTFOUND);
	return err;
}

static slim_int
decode_base64(slim_char *in_s, slim_int in_len, slim_byte **out_buf, slim_int *out_len)
{
	slim_int len;
	slim_char *eol_code = SLIM_T(" ");
	slim_byte *buf;

	slim_ss_zapwhite(&in_s, &in_len);
	len = slim_base64_decode(in_s, in_len, slim_nil, 0, eol_code, slim_nil);
	buf = slim_memory_alloc(len);
	if (!buf) {
		return SLIM_E_NOMEM;
	}
	len = slim_base64_decode(in_s, in_len, buf, len, eol_code, slim_nil);
	*out_len = len;
	*out_buf = buf;
	return SLIM_E_OK;
}

static slim_int
TAtomTransformer_MakeContentData(TAtomTransformer *self, TPageOutline *in_outline, slim_pix in_pix, TOutlineItem *in_item,
								 slim_byte **out_buf, slim_int *out_len, slim_int *out_mimetype)
{
	slim_bool base64;
	slim_int err, len;
	TString str;
	slim_byte *buf, *buf2;

	TAtomTransformer_ReadTextConstructsAttrs(self, in_outline, in_item->uElement.fAttrPix, out_mimetype, &base64);
	err = TPageOutline_CatTextChildren(in_outline, in_pix, &str, &len, SLIM_FLAG_NONE);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOMEM || err == SLIM_E_NOTFOUND);
		return err;
	}
	buf = slim_memory_alloc(len);
	if (buf) {
		slim_memcpy(buf, TString_Locate(str), len);
		TString_Unlocate(str);
	}
	TString_Delete(str);
	if (!buf) {
		return SLIM_E_NOMEM;
	}
	if (base64) {
		err = decode_base64(buf, len, &buf2, &len);
		slim_memory_free(buf);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err == SLIM_E_NOMEM);
			return err;
		}
		buf = buf2;
	}
	*out_buf = buf;
	*out_len = len;
	return err;
}

static slim_bool
AtomTransformer_Start(TContentParser *base, TContentParserClass *in_class, TContent in_content,
					  TNetDoc *in_netdoc, TPageOutline *in_outline, slim_bool in_restart)
{
	TAtomTransformerClass *classe;
	TAtomTransformer *self;
	TBrowserPane *pane;
	slim_pix pix;

	classe = (TAtomTransformerClass *)in_class;
	self = (TAtomTransformer *)base;

	SLIM_ASSERT(in_netdoc->fPrev != slim_nil);

	pane = TContentParser_BrowserPane(&self->fBase);
	if (pane == slim_nil) {
		self->fAltLinkMedia = classe->fAltLinkMedia;
	} else {
		self->fAltLinkMedia = TBrowserPane_AltLinkMedia(pane);
		TContentParser_SetDocTypeMode(base,
			SLIM_PREF_DOCTYPEMODE_QUIRKS, TBrowserPane_DocTypeMode(pane));
	}

	pix = TPageOutline_OpenDocument(base->fPageOutline, in_netdoc->fPrev->fPageOutline.fMIMEType);
	if (pix == slim_pix_nil)
		return slim_false;

	self->fDataPoolRootPix = TPageOutline_NewItem(base->fPageOutline, 1);
	if (self->fDataPoolRootPix == slim_pix_nil)
		return slim_false;

	TPageOutline_SetReadable(base->fPageOutline, pix, SLIM_DOWN);
	TPageOutlineTraverse_Initialize(&self->fTrav, TPageOutline_Root(&in_netdoc->fPrev->fPageOutline), SLIM_DOWN);
	self->fSrcHeadPix = self->fSrcCurItemPix = slim_pix_nil;
	self->fDstHeadPix = self->fDstCurItemPix = slim_pix_nil;
	self->fCurItemType = SLIM_ATOMTRANS_CURITEM_NONE;
	self->fFlag = SLIM_FLAG_NONE;
	self->fSkipDescendants = slim_pix_nil;

	return slim_true;
}

static slim_bool
TAtomTransformer_CloseHead(TAtomTransformer *self, TPageOutline *in_dest_outline)
{
	TBrowserPane *pane;
	TString title;
	slim_bool ok;

	SLIM_ASSERT(self->fDstHeadPix != slim_pix_nil);
	if (self->fFlag & SLIM_ATOMTRANS_FLAG_HEAD_DONE)
		return slim_true;	/* head info is already closed */

	ok = TPageOutline_FormatMetaItem(in_dest_outline, self->fDstHeadPix,
		self->fAltLinkMedia, &title);
	if (!ok)
		return slim_false;

	if (title) {
		pane = TContentParser_BrowserPane(&self->fBase);
		if (pane && pane->fTitle == slim_nil)
			TBrowserPane_SetTitle(pane, title, TPageOutline_ContentStringCharSet(in_dest_outline));
		TString_Delete(title);
	}

	TPageOutline_CloseMetaItem(in_dest_outline, self->fDstHeadPix);
	in_dest_outline->fFlag |= SLIM_OUTLINE_DOCTREEREADY;
	self->fSrcCurItemPix = self->fDstCurItemPix = slim_pix_nil;
	self->fCurItemType = SLIM_ATOMTRANS_CURITEM_NONE;
	self->fFlag |= SLIM_ATOMTRANS_FLAG_HEAD_DONE;
	return slim_true;
}

static slim_bool
TAtomTransformer_CloseEntry(TAtomTransformer *self, TPageOutline *in_dest_outline)
{
	slim_bool ok;

	ok = TPageOutline_FormatMetaItem(in_dest_outline, self->fDstCurItemPix,
		self->fAltLinkMedia, slim_nil);
	if (!ok)
		return slim_false;

	TPageOutline_CloseMetaItem(in_dest_outline, self->fDstCurItemPix);
	self->fSrcCurItemPix = self->fDstCurItemPix = slim_pix_nil;
	self->fCurItemType = SLIM_ATOMTRANS_CURITEM_NONE;
	return slim_true;
}

static slim_bool
TAtomTransformer_TranslateOpenElement(TAtomTransformer *self, TPageOutline *in_dest_outline,
									  TPageOutline *in_src_outline, slim_pix in_pix, TOutlineItem *in_item)
{
	TAtomElementInfo *atom_info;
	slim_bool ok = slim_true, found;
	slim_int off, len;
	slim_char *s;

	if (self->fSkipDescendants != slim_pix_nil) {
		return slim_true;
	}

	if (TOutlineItem_IsAtomElement(in_item)) {
		atom_info = TOutlineItem_GetAtomElementInfo(in_item);
		switch (atom_info->fBase.fID) {
		case SLIM_TKID_ATOMEL_feed:
			if (self->fSrcHeadPix != slim_pix_nil) {
				/* ignore */
			} else {
				if (TPageOutline_AddMetaItem(in_dest_outline, slim_pix_nil, SLIM_METABOX_ITEM_FLAG_DOCUMENT,
											 in_pix, &self->fDstHeadPix)) {
					self->fSrcHeadPix = self->fSrcCurItemPix = in_pix;
					self->fDstCurItemPix = self->fDstHeadPix;
					self->fCurItemType = SLIM_ATOMTRANS_CURITEM_HEAD;
					found = TPageOutline_FindElementAttributeByTKID(in_src_outline, in_pix, SLIM_TKID_XMLAT_lang,
																	SLIM_xxML_XML_SPECIAL_ATTRS, &off, &len);
					if (found) {
						s = TPageOutline_LockContentString(in_src_outline, off);
						ok = TPageOutline_AddMetaText(in_dest_outline, self->fDstCurItemPix,
													  s, len, SLIM_FLAG_NONE, SLIM_METABOX_TEXT_TYPE_LANGUAGE,
													  self->fDataPoolRootPix, slim_nil);
						TPageOutline_UnlockContentString(in_src_outline);
					}
				} else {
					ok = slim_false;
				}
			}
			break;
		case SLIM_TKID_ATOMEL_entry:
			if (self->fSrcHeadPix == slim_pix_nil) {
				/* ignore */
			} else if (self->fSrcCurItemPix != slim_pix_nil && self->fSrcCurItemPix != self->fSrcHeadPix) {
				/* item appears in another item, ignore */
			} else {
				ok = TAtomTransformer_CloseHead(self, in_dest_outline);
				if (ok) {
					if (TPageOutline_AddMetaItem(in_dest_outline, self->fDstHeadPix, SLIM_FLAG_NONE,
												 in_pix, &self->fDstCurItemPix)) {
						self->fSrcCurItemPix = in_pix;
						self->fCurItemType = SLIM_ATOMTRANS_CURITEM_ENTRY;
					} else {
						ok = slim_false;
					}
				}
			}
			break;
		case SLIM_TKID_ATOMEL_source:
			self->fSkipDescendants = in_pix;
			break;
		default:
			break;
		}
	}
	
	return ok;
}

static slim_bool
TAtomTransformer_TranslateCloseElement(TAtomTransformer *self, TPageOutline *in_dest_outline,
									   TPageOutline *in_src_outline, slim_pix in_pix, TOutlineItem *in_item)
{
	TAtomElementInfo *atom_info;
	TAtomAttrInfo *atom_attr_info;
	TOutlineAttributesReader reader;
	TOutlineNameID *id;
	slim_char *s;
	TString str;
	TURLString url;
	TFixedString prefix;
	slim_int media, len, slen, err, mimetype;
	slim_bool ok = slim_true;
	slim_byte *buf;
	slim_int str_len;

	if (self->fSkipDescendants != slim_pix_nil) {
		if (self->fSkipDescendants == in_pix)
			self->fSkipDescendants = slim_pix_nil;
		return slim_true;
	}

	if (TOutlineItem_IsAtomElement(in_item)) {
		atom_info = TOutlineItem_GetAtomElementInfo(in_item);
		switch (atom_info->fBase.fID) {
		case SLIM_TKID_ATOMEL_feed:
			if (self->fSrcHeadPix == in_pix) {
				ok = TAtomTransformer_CloseHead(self, in_dest_outline);
			}
			break;
		case SLIM_TKID_ATOMEL_entry:
			if (self->fSrcHeadPix == slim_pix_nil) {
				/* ignore */
			} else if (self->fSrcCurItemPix == in_pix) {
				ok = TAtomTransformer_CloseEntry(self, in_dest_outline);
			}
			break;
		case SLIM_TKID_ATOMEL_copyright:
		case SLIM_TKID_ATOMEL_rights:
		case SLIM_TKID_ATOMEL_title:
			if (self->fCurItemType == SLIM_ATOMTRANS_CURITEM_NONE) {
				/* title appears without feed/entry, ignore */
			} else if (self->fCurItemType == SLIM_ATOMTRANS_CURITEM_ENTRY && atom_info->fBase.fID == SLIM_TKID_ATOMEL_copyright) {
				/* copyright appears in entry, ignore */
			} else {
				err = TAtomTransformer_MakeTextConstructsString(self, in_src_outline, in_pix, in_item, &str, &mimetype);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					slim_bool need_strip;

					switch (mimetype) {
					case SLIM_MIME_TEXT_HTML:
						need_strip = TAtomTransformer_Class(self)->fFlag & SLIM_ATOMTRANS_CLASS_FLAG_STRIP_HTML;
						break;
					case SLIM_MIME_APPLICATION_XHTML:
						need_strip = TAtomTransformer_Class(self)->fFlag & SLIM_ATOMTRANS_CLASS_FLAG_STRIP_XHTML;
						break;
					case SLIM_MIME_TEXT_PLAIN:
					default:
						need_strip = slim_false;
						break;
					}
					if (need_strip) {
						TString strip_str;
						slim_int charset = TPageOutline_ContentStringCharSet(in_src_outline);

						err = HTMLStripParser_MakeStrippedHTMLString(&TAtomTransformer_Class(self)->fHTMLStripParserClass, str, charset, &strip_str);
						switch (err) {
						case SLIM_E_OK:
							TString_Delete(str);
							str = strip_str;
							break;
						case SLIM_E_GENERIC:
							err = SLIM_E_OK;
							break;
						case SLIM_E_NOMEM:
							break;
						default:
							SLIM_ASSERT(slim_false);
							break;
						}
					}
					if (err == SLIM_E_OK) {
						slim_int text_type = SLIM_METABOX_TEXT_TYPE_ANON;
						switch (atom_info->fBase.fID) {
						case SLIM_TKID_ATOMEL_copyright:
						case SLIM_TKID_ATOMEL_rights:
							text_type = SLIM_METABOX_TEXT_TYPE_COPYRIGHT;
							break;
						case SLIM_TKID_ATOMEL_title:
							text_type = SLIM_METABOX_TEXT_TYPE_TITLE;
							break;
						default:
							SLIM_ASSERT(slim_false);
							break;
						}
						s = TString_Lock(str);
						ok = TPageOutline_AddMetaText(in_dest_outline, self->fDstCurItemPix,
													  s, TString_Length(str), SLIM_FLAG_NONE, text_type,
													  self->fDataPoolRootPix, slim_nil);
						TString_Unlock(str);
					} else {
						ok = slim_false;
					}
					TString_Delete(str);
				}
			}
			break;
		case SLIM_TKID_ATOMEL_link:
			if (self->fCurItemType == SLIM_ATOMTRANS_CURITEM_NONE) {
				/* link appears without feed/entry, ignore */
			} else {
				slim_int link_type = SLIM_METABOX_LINK_TYPE_HYPERLINK;

				err = SLIM_E_NOTFOUND;
				url = slim_nil;
				media = SLIM_CSS_MT_ALL;
				TOutlineAttributesReader_Start(&reader, in_src_outline, in_item->uElement.fAttrPix);
				while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)) {
					atom_attr_info = TOutlineNameID_ToAtomAttrInfo(id);
					if (atom_attr_info) {
						switch (atom_attr_info->fBase.fID) {
						case SLIM_TKID_ATOMAT_href:
							SLIM_ASSERT(url == slim_nil);
							slim_ss_zapwhite(&s, &slen);
							if (slen > 0) {
								err = TNetDoc_MakeResolvedURLByXMLBase(self->fBase.fNetDoc->fPrev, self->fBase.fClass->fURLSchemeInfoClass,
																	   in_pix, s, slen, TPageOutline_ContentStringCharSet(in_src_outline),
																	   TPageOutline_OriginalCharSet(in_src_outline), &url, slim_nil);
							}
							break;
						case SLIM_TKID_ATOMAT_rel:
							slim_ss_zapwhite(&s, &slen);
							if (slen > 0) {
								if (slim_ss_istreq_ss(s, slen, SLIM_T("alternate"), 9))
									link_type = SLIM_METABOX_LINK_TYPE_HYPERLINK;
								else if (slim_ss_istreq_ss(s, slen, SLIM_T("start"), 5))
									link_type = SLIM_METABOX_LINK_TYPE_START;
								else if (slim_ss_istreq_ss(s, slen, SLIM_T("next"), 4))
									link_type = SLIM_METABOX_LINK_TYPE_NEXT;
								else if (slim_ss_istreq_ss(s, slen, SLIM_T("prev"), 4)) 
									link_type = SLIM_METABOX_LINK_TYPE_PREV;
								else
									link_type = SLIM_METABOX_LINK_TYPE_ANON;
							}
							break;
						case SLIM_TKID_ATOMAT_UNKNOWN:
							if (TOutlineNameID_MatchBySS(id, SLIM_T("media"), 5, SLIM_xxML_ANON, slim_false)) {
								TOutlineAttributesReader_CurrentURIAndPrefix(&reader, slim_nil, &prefix);
								if (prefix != slim_nil && TFixedString_EqualSS(prefix, SLIM_T("x"), 1)) {
									media = slim_www_read_html_media(TNetDoc_PageDepot(self->fBase.fNetDoc),s, slen);
								}
							}
							break;
						default:
							break;
						}
					}
				}
				TOutlineAttributesReader_End(&reader);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					s = TURLString_Lock(url);
					ok = TPageOutline_AddMetaLink(in_dest_outline, self->fDstCurItemPix,
						s, TURLString_Length(url), SLIM_FLAG_NONE,
						link_type, media, self->fDataPoolRootPix, slim_nil);
					TURLString_Unlock(url);
					TURLString_Delete(url);
					break;
				}
			}
			break;
		case SLIM_TKID_ATOMEL_tagline:
		case SLIM_TKID_ATOMEL_subtitle:
		case SLIM_TKID_ATOMEL_summary:
			if (self->fCurItemType == SLIM_ATOMTRANS_CURITEM_NONE) {
				/* tagline/summary appears without feed/entry, ignore */
			} else if (self->fCurItemType == SLIM_ATOMTRANS_CURITEM_ENTRY && atom_info->fBase.fID == SLIM_TKID_ATOMEL_tagline) {
				/* tagline appears in entry, ignore */
			} else if (self->fCurItemType == SLIM_ATOMTRANS_CURITEM_ENTRY && atom_info->fBase.fID == SLIM_TKID_ATOMEL_subtitle) {
				/* subtitle appears in entry, ignore */
			} else if (self->fCurItemType == SLIM_ATOMTRANS_CURITEM_HEAD && atom_info->fBase.fID == SLIM_TKID_ATOMEL_summary) {
				/* summary appears without entry, ignore */
			} else {
				err = TAtomTransformer_MakeTextConstructsString(self, in_src_outline, in_pix, in_item, &str, &mimetype);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					s = TString_Lock(str);
					switch (mimetype) {
					case SLIM_MIME_TEXT_PLAIN:
						ok = TPageOutline_AddMetaText(in_dest_outline, self->fDstCurItemPix, s, TString_Length(str),
													  SLIM_FLAG_NONE, SLIM_METABOX_TEXT_TYPE_DESCRIPTION,
													  self->fDataPoolRootPix, slim_nil);
						break;
					case SLIM_MIME_TEXT_HTML:
					case SLIM_MIME_APPLICATION_XHTML:
						err = TNetDoc_MakeXMLBaseURL(self->fBase.fNetDoc->fPrev, self->fBase.fClass->fURLSchemeInfoClass,
													 in_pix, TPageOutline_OriginalCharSet(in_src_outline), &url, slim_nil);
						if (err == SLIM_E_INVAL) {
							url = slim_nil;
						} else if (err != SLIM_E_OK) {
							ok = slim_false;
							break;
						}
						ok = TPageOutline_AddMetaContent(in_dest_outline, self->fDstCurItemPix, s, TString_Length(str), mimetype, url,
														 SLIM_FLAG_NONE, SLIM_METABOX_CONTENT_TYPE_DESCRIPTION,
														 self->fDataPoolRootPix, slim_nil);
						if (url) {
							TURLString_Delete(url);
						}
						break;
					default:
						break;
					}
					TString_Unlock(str);
					TString_Delete(str);
				}
			}
			break;
		case SLIM_TKID_ATOMEL_content:
			if (self->fCurItemType != SLIM_ATOMTRANS_CURITEM_ENTRY) {
				/* content appears without entry, ignore */
			} else {
				err = TNetDoc_MakeXMLBaseURL(self->fBase.fNetDoc->fPrev, self->fBase.fClass->fURLSchemeInfoClass,
											 in_pix, TPageOutline_OriginalCharSet(in_src_outline), &url, slim_nil);
				if (err == SLIM_E_INVAL) {
					url = slim_nil;
				} else if (err != SLIM_E_OK) {
					ok = slim_false;
					break;
				}
				err = TAtomTransformer_MakeContentData(self, in_src_outline, in_pix, in_item, &buf, &len, &mimetype);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					ok = TPageOutline_AddMetaContent(in_dest_outline, self->fDstCurItemPix,
						buf, len, mimetype, url, SLIM_FLAG_NONE, SLIM_METABOX_CONTENT_TYPE_CONTENT,
						self->fDataPoolRootPix, slim_nil);
					slim_memory_free(buf);
				}
				if (url) {
					TURLString_Delete(url);
				}
			}
			break;
		case SLIM_TKID_ATOMEL_issued:
		case SLIM_TKID_ATOMEL_published:
		case SLIM_TKID_ATOMEL_modified:
		case SLIM_TKID_ATOMEL_updated:
		case SLIM_TKID_ATOMEL_created:
			if (self->fCurItemType == SLIM_ATOMTRANS_CURITEM_NONE) {
				/* date-related element appears without feed/entry, ignore */
			} else if (self->fCurItemType == SLIM_ATOMTRANS_CURITEM_HEAD
					   && atom_info->fBase.fID != SLIM_TKID_ATOMEL_modified
					   && atom_info->fBase.fID != SLIM_TKID_ATOMEL_updated) {
				/* issued/created/published appears without entry, ignore */
			} else {
				err = TPageOutline_CatTextChildren(in_src_outline, in_pix, &str, &str_len, SLIM_FLAG_NONE);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					switch (atom_info->fBase.fID) {
					case SLIM_TKID_ATOMEL_issued:
					case SLIM_TKID_ATOMEL_published:
						s = TString_Lock(str);
						ok = TPageOutline_AddMetaDate(in_dest_outline, self->fDstCurItemPix,
							s, str_len, SLIM_FLAG_NONE, SLIM_METABOX_DATE_TYPE_PUBLISHED,
							self->fDataPoolRootPix, slim_nil);
						TString_Unlock(str);
						break;
					case SLIM_TKID_ATOMEL_modified:
					case SLIM_TKID_ATOMEL_updated:
						s = TString_Lock(str);
						ok = TPageOutline_AddMetaDate(in_dest_outline, self->fDstCurItemPix,
							s, str_len, SLIM_FLAG_NONE, SLIM_METABOX_DATE_TYPE_MODIFIED,
							self->fDataPoolRootPix, slim_nil);
						TString_Unlock(str);
						break;
					case SLIM_TKID_ATOMEL_created:
						s = TString_Lock(str);
						ok = TPageOutline_AddMetaDate(in_dest_outline, self->fDstCurItemPix,
							s, str_len, SLIM_FLAG_NONE, SLIM_METABOX_DATE_TYPE_CREATED,
							self->fDataPoolRootPix, slim_nil);
						TString_Unlock(str);
						break;
					default:
						break;
					}
					TString_Delete(str);
				}
			}
			break;
		case SLIM_TKID_ATOMEL_id:
			if (self->fCurItemType == SLIM_ATOMTRANS_CURITEM_NONE) {
				/* id appears without feed/entry, ignore */
			} else {
				err = TPageOutline_CatTextChildren(in_src_outline, in_pix, &str, &str_len, SLIM_FLAG_NONE);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					s = TString_Lock(str);
					ok = TPageOutline_AddMetaText(in_dest_outline, self->fDstCurItemPix,
												  s, str_len, SLIM_FLAG_NONE, SLIM_METABOX_TEXT_TYPE_ID,
												  self->fDataPoolRootPix, slim_nil);
					TString_Unlock(str);
					TString_Delete(str);
				}
			}
			break;
		default:
			break;
		}
	}
	return ok;
}

static slim_int
AtomTransformer_Progress(TContentParser *in_self)
{
	TAtomTransformer *self;
	slim_int start, max_stay_time, to_dir, dir;
	slim_pix to_pix, root_pix, pix;
	slim_int charset;
	slim_bool ok;
	TPageOutline *outline;
	TOutlineItem *item;

	self = (TAtomTransformer *)in_self;
	if (in_self->fNetDoc == slim_nil || in_self->fNetDoc->fPrev == slim_nil) {
		SLIM_ASSERT(slim_false);
		return SLIM_POLL_DONE;
	}
	if (self->fFlag & SLIM_ATOMTRANS_FLAG_DONE)
		return SLIM_POLL_DONE;

	outline = &in_self->fNetDoc->fPrev->fPageOutline;
	if (TPageOutline_OriginalCharSet(in_self->fPageOutline) < 0) {
		charset = TPageOutline_OriginalCharSet(outline);
		if (charset >= 0)
			TPageOutline_SetOriginalCharSet(in_self->fPageOutline, charset);
	}
	if (TPageOutline_ContentStringCharSet(in_self->fPageOutline) < 0) {
		charset = TPageOutline_ContentStringCharSet(outline);
		if (charset >= 0)
			TPageOutline_SetContentStringCharSet(in_self->fPageOutline, charset);
	}

	root_pix = TPageOutline_Root(outline);
	TPageOutline_Readable(outline, &to_pix, &to_dir);

	max_stay_time = *in_self->fClass->fMaxStayTime;
	start = slimGetTickCount();

	ok = slim_true;
	do {
		if (TPageOutlineTraverse_Visited(&self->fTrav, to_pix, to_dir)) {
			if (to_pix == root_pix && to_dir == SLIM_UP) {
				self->fFlag |= SLIM_ATOMTRANS_FLAG_DONE;
			}
			break;
		}
		TPageOutlineTraverse_Next(&self->fTrav, outline, &pix, &dir);

		item = TPageOutline_LockItem(outline, pix);
		if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) {
			if (dir == SLIM_DOWN)
				ok = TAtomTransformer_TranslateOpenElement(self, in_self->fPageOutline, outline, pix, item);
			else
				ok = TAtomTransformer_TranslateCloseElement(self, in_self->fPageOutline, outline, pix, item);
		} else {
			ok = slim_true;
		}
		TPageOutline_UnlockItem(outline, pix);
		if (!ok) {
			self->fFlag |= SLIM_ATOMTRANS_FLAG_DONE | SLIM_ATOMTRANS_FLAG_ERROR;
			break;
		}
	} while (max_stay_time < 0 ? slim_true : (slimGetTickCount() - start) < max_stay_time);

	if (self->fFlag & SLIM_ATOMTRANS_FLAG_DONE) {
		if (!(self->fFlag & SLIM_ATOMTRANS_FLAG_HEAD_DONE)) {
			TPageOutline_CloseMetaItem(in_self->fPageOutline, self->fDstHeadPix);
			self->fFlag |= SLIM_ATOMTRANS_FLAG_HEAD_DONE;
		}
		if (self->fDstCurItemPix) {
			TPageOutline_CloseMetaItem(in_self->fPageOutline, self->fDstCurItemPix);
			self->fSrcCurItemPix = self->fDstCurItemPix = slim_pix_nil;
		}
		TPageOutline_SetReadable(in_self->fPageOutline, TPageOutline_Root(in_self->fPageOutline), SLIM_UP);
		if (ok)
			return SLIM_POLL_DONE;
		else
			return SLIM_POLL_ERROR;
	} else {
		return SLIM_POLL_CONTINUE;
	}
}

static void
AtomTransformer_Abort(TContentParser *base)
{
	TAtomTransformer *self;

	self = (TAtomTransformer *)base;
	self->fFlag |= SLIM_ATOMTRANS_FLAG_DONE;
}

void
AtomTransformer_Tidy(TContentParser *base)
{
	TAtomTransformer *self;

	if (base->fFlag & SLIM_CONTPARSER_STARTED) {
		self = (TAtomTransformer *)base;
		self->fCurItemType = SLIM_ATOMTRANS_CURITEM_NONE;
		self->fSrcHeadPix = self->fSrcCurItemPix = slim_pix_nil;
		self->fDstHeadPix = self->fDstCurItemPix = slim_pix_nil;
		TPageOutline_TidyDataPool(base->fPageOutline, self->fDataPoolRootPix);
		self->fDataPoolRootPix = slim_pix_nil;
	}
}

void
AtomTransformer_Initialize(TAtomTransformerClass *in_class, TURLSchemeInfoClass *in_scheme_class,
						   TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class,
						   TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time)
{
	ContentParser_Initialize(&in_class->fBase, in_scheme_class,
		in_cdatafmt_class, in_dtmn_class, in_schema_store, in_max_stay_time);
	HTMLStripParser_Initialize(&in_class->fHTMLStripParserClass, in_cdatafmt_class);

	in_class->fBase.fStartProc = AtomTransformer_Start;
	in_class->fBase.fParseProc = slim_nil;
	in_class->fBase.fProgressProc = AtomTransformer_Progress;
	in_class->fBase.fAbortProc = AtomTransformer_Abort;
	in_class->fBase.fTidyProc = AtomTransformer_Tidy;
	in_class->fBase.fTidyForRestartProc = AtomTransformer_Tidy;
	in_class->fBase.fSelectDefaultSchema = slim_nil;

	in_class->fFlag = SLIM_ATOMTRANS_CLASS_FLAG_STRIP_HTML | SLIM_ATOMTRANS_CLASS_FLAG_STRIP_XHTML;
	in_class->fAltLinkMedia = SLIM_CSS_MT_ALL;
}

void
AtomTransformer_Finalize(TAtomTransformerClass *in_class)
{
	HTMLStripParser_Finalize(&in_class->fHTMLStripParserClass);
	ContentParser_Finalize(&in_class->fBase);
}

static slim_bool
AtomTransformer_NotifyStart(TNetDoc *in_netdoc)
{
	slim_bool ok;

	if (in_netdoc->fNext == slim_nil) {
		ok = TNetDocChain_Start(in_netdoc->fNetDocChain, in_netdoc->fContent,
			&in_netdoc->fClass->fBrowser->fAtomTransformationEvaluator);
		if (!ok)
			return slim_false;
	}

	return slim_true;
}

static slim_int
AtomTransformer_ItemSize(slim_int in_outline_item_type, TOutlineNameID *in_nameid, slim_int in_default_size)
{
	switch (in_outline_item_type) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		return sizeof(TAtomBox_Element);
	case SLIM_OUTLINE_TYPEID_TEXT:
		return sizeof(TAtomBox_Text);
	}
	return in_default_size;
}

void
AtomTransformer_InitNetDocProcessor(TNetDocProcessorClass *procclass)
{
	procclass->fStartProc = AtomTransformer_NotifyStart;
	procclass->fItemSizeProc = AtomTransformer_ItemSize;
}

#endif /* SLIM_CONFIG_USE_ATOM */

