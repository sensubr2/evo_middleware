/*
	slim_transformer_rss.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/www/ml/feed/rdfel.h>
#include <slim/private/www/ml/feed/rssel.h>
#include <slim/private/www/ml/feed/rssat.h>
#include <slim/private/www/ml/feed/dcel.h>
#include <slim/private/www/ml/feed/synel.h>
#include <slim/private/www/ml/feed/contel.h>

#ifdef SLIM_CONFIG_USE_RSS

struct TRSSBox_Element_ {
	TOutlineItem_Element fBase;
};
typedef struct TRSSBox_Element_ TRSSBox_Element;

struct TRSSBox_Text_ {
	TOutlineItem_Text fBase;
};
typedef struct TRSSBox_Text_ TRSSBox_Text;

static slim_int
TRSSTransformer_DetermineTextMIMEType(TRSSTransformer *self, TPageOutline *in_outline, TString in_str)
{
	slim_split_ss ss[2];
	slim_char *s;
	slim_int chset, len, lt, gt;
	slim_bool found;

	/* Ugh!: text/plain or text/html */
	SLIM_ASSERT(in_str != slim_nil);
	lt = gt = 0;
	chset = TPageOutline_ContentStringCharSet(in_outline);
	len = TString_Length(in_str);
	if (len > 0) {
		s = TString_Lock(in_str);
		SLIM_SPLIT_SS_SET(ss[0], s, len);
		while (ss[0].len > 0) {
			found = slim_i18n_splafter_delim(&ss[0], chset, SLIM_T("<>"), 2, chset);
			if (found) {
				switch (ss[1].s[ss[1].len - 1]) {
				case '<':
					lt++; break;
				case '>':
					gt++; break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
			}
		}
		TString_Unlock(in_str);
	}
	if (lt == gt && lt > 0)
		return SLIM_MIME_TEXT_HTML;	/* Ugh!: */
	else
		return SLIM_MIME_TEXT_PLAIN;
}

static slim_bool
RSSTransformer_Start(TContentParser *base, TContentParserClass *in_class, TContent in_content,
					 TNetDoc *in_netdoc, TPageOutline *in_outline, slim_bool in_restart)
{
	TRSSTransformerClass *classe;
	TRSSTransformer *self;
	TBrowserPane *pane;
	slim_pix pix;

	classe = (TRSSTransformerClass *)in_class;
	self = (TRSSTransformer *)base;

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
	self->fSrcChannelPix = self->fSrcCurItemPix = slim_pix_nil;
	self->fDstChannelPix = self->fDstCurItemPix = slim_pix_nil;
	self->fCurItemType = SLIM_RSSTRANS_CURITEM_NONE;
	self->fFlag = SLIM_FLAG_NONE;

	return slim_true;
}

static slim_bool
TRSSTransformer_OpenChannelOrItem(TRSSTransformer *self, TPageOutline *in_dest_outline,
								  TPageOutline *in_src_outline, TOutlineItem *in_item)
{
	TRDFElementInfo *rdf_info;
	TOutlineAttributesReader reader;
	TOutlineNameID *id;
	slim_char *s;
	slim_int slen;
	slim_bool ok = slim_true;

	TOutlineAttributesReader_Start(&reader, in_src_outline, in_item->uElement.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)) {
		rdf_info = TOutlineNameID_ToRDFElementInfo(id);
		if (rdf_info) {
			switch (rdf_info->fBase.fID) {
			case SLIM_TKID_RDFEL_about:
				slim_ss_zapwhite(&s, &slen);
				if (slen > 0) {
					ok = TPageOutline_AddMetaText(in_dest_outline, self->fDstCurItemPix,
						s, slen, SLIM_FLAG_NONE, SLIM_METABOX_TEXT_TYPE_ID,
						self->fDataPoolRootPix, slim_nil);
				}
				break;
			default:
				break;
			}
		}
	}
	TOutlineAttributesReader_End(&reader);
	return ok;
}

static slim_bool
TRSSTransformer_CloseChannel(TRSSTransformer *self, TPageOutline *in_dest_outline)
{
	TBrowserPane *pane;
	TString title;
	slim_bool ok;

	SLIM_ASSERT(self->fDstChannelPix != slim_pix_nil);
	if (self->fFlag & SLIM_RSSTRANS_FLAG_CHANNEL_DONE)
		return slim_true;	/* channel info is already closed */

	ok = TPageOutline_FormatMetaItem(in_dest_outline, self->fDstChannelPix,
		self->fAltLinkMedia, &title);
	if (!ok)
		return slim_false;

	if (title) {
		pane = TContentParser_BrowserPane(&self->fBase);
		if (pane && pane->fTitle == slim_nil)
			TBrowserPane_SetTitle(pane, title, TPageOutline_ContentStringCharSet(in_dest_outline));
		TString_Delete(title);
	}

	TPageOutline_CloseMetaItem(in_dest_outline, self->fDstChannelPix);
	in_dest_outline->fFlag |= SLIM_OUTLINE_DOCTREEREADY;
	self->fSrcCurItemPix = self->fDstCurItemPix = slim_pix_nil;
	self->fCurItemType = SLIM_RSSTRANS_CURITEM_NONE;
	self->fFlag |= SLIM_RSSTRANS_FLAG_CHANNEL_DONE;
	return slim_true;
}

static slim_bool
TRSSTransformer_CloseItem(TRSSTransformer *self, TPageOutline *in_dest_outline)
{
	slim_bool ok;

	ok = TPageOutline_FormatMetaItem(in_dest_outline, self->fDstCurItemPix,
		self->fAltLinkMedia, slim_nil);
	if (!ok)
		return slim_false;

	TPageOutline_CloseMetaItem(in_dest_outline, self->fDstCurItemPix);
	self->fSrcCurItemPix = self->fDstCurItemPix = slim_pix_nil;
	self->fCurItemType = SLIM_RSSTRANS_CURITEM_NONE;
	return slim_true;
}

static slim_bool
TRSSTransformer_TranslateOpenElement(TRSSTransformer *self, TPageOutline *in_dest_outline,
									 TPageOutline *in_src_outline, slim_pix in_pix, TOutlineItem *in_item)
{
	TRSSElementInfo *rss_elem_info;
	TRSSAttrInfo *rss_attr_info;
	THTMLElementInfo *html_elem_info;
	THTMLAttrInfo *html_attr_info;
	TOutlineAttributesReader reader;
	TOutlineNameID *id;
	TURLString url;
	slim_split_ss ss[2];
	slim_char *s, *t;
	slim_int err, slen, tlen, size, type, media;
	slim_pix enclosure_pix;
	slim_bool stylesheet = slim_false, alternate = slim_false;
	slim_bool ok = slim_true;

	if (TOutlineItem_IsRSSElement(in_item)) {
		rss_elem_info = TOutlineItem_GetRSSElementInfo(in_item);
		switch (rss_elem_info->fBase.fID) {
		case SLIM_TKID_RSSEL_channel:
		case SLIM_TKID_RSSEL_Channel:
			if (self->fSrcChannelPix != slim_pix_nil) {
				/* multiple channel, ignore */
			} else {
				if (TPageOutline_AddMetaItem(in_dest_outline, slim_pix_nil, SLIM_METABOX_ITEM_FLAG_DOCUMENT,
											 in_pix, &self->fDstChannelPix)) {
					self->fSrcChannelPix = self->fSrcCurItemPix = in_pix;
					self->fDstCurItemPix = self->fDstChannelPix;
					self->fCurItemType = SLIM_RSSTRANS_CURITEM_CHANNEL;
					ok = TRSSTransformer_OpenChannelOrItem(self, in_dest_outline, in_src_outline, in_item);
				} else {
					ok = slim_false;
				}
			}
			break;
		case SLIM_TKID_RSSEL_item:
			if (self->fSrcChannelPix == slim_pix_nil) {
				/* item appears without channel, ignore */
			} else if (self->fSrcCurItemPix != slim_pix_nil && self->fSrcCurItemPix != self->fSrcChannelPix) {
				/* item appears in another item, ignore */
			} else {
				ok = TRSSTransformer_CloseChannel(self, in_dest_outline);
				if (ok) {
					if (TPageOutline_AddMetaItem(in_dest_outline, self->fDstChannelPix, SLIM_FLAG_NONE,
												 in_pix, &self->fDstCurItemPix)) {
						self->fSrcCurItemPix = in_pix;
						self->fCurItemType = SLIM_RSSTRANS_CURITEM_ITEM;
						ok = TRSSTransformer_OpenChannelOrItem(self, in_dest_outline, in_src_outline, in_item);
					} else {
						ok = slim_false;
					}
				}
			}
			break;
		case SLIM_TKID_RSSEL_image:
			if (self->fSrcChannelPix == slim_pix_nil) {
				/* item appears without channel, ignore */
			} else if (self->fSrcCurItemPix != slim_pix_nil && self->fSrcCurItemPix != self->fSrcChannelPix) {
				/* item appears in another item, ignore */
			} else {
				ok = TRSSTransformer_CloseChannel(self, in_dest_outline);
				if (ok) {
					if (TPageOutline_AddMetaItem(in_dest_outline, self->fDstChannelPix, SLIM_METABOX_ITEM_FLAG_INVISIBLE,
												 in_pix, &self->fDstCurItemPix)) {
						self->fSrcCurItemPix = in_pix;
						self->fCurItemType = SLIM_RSSTRANS_CURITEM_IMAGE;
						ok = TRSSTransformer_OpenChannelOrItem(self, in_dest_outline, in_src_outline, in_item);
					} else {
						ok = slim_false;
					}
				}
			}
			break;
		case SLIM_TKID_RSSEL_textinput:
			if (self->fSrcChannelPix == slim_pix_nil) {
				/* item appears without channel, ignore */
			} else if (self->fSrcCurItemPix != slim_pix_nil && self->fSrcCurItemPix != self->fSrcChannelPix) {
				/* item appears in another item, ignore */
			} else {
				ok = TRSSTransformer_CloseChannel(self, in_dest_outline);
				if (ok) {
					if (TPageOutline_AddMetaItem(in_dest_outline, self->fDstChannelPix, SLIM_METABOX_ITEM_FLAG_INVISIBLE,
												 in_pix, &self->fDstCurItemPix)) {
						self->fSrcCurItemPix = in_pix;
						self->fCurItemType = SLIM_RSSTRANS_CURITEM_TEXTINPUT;
						ok = TRSSTransformer_OpenChannelOrItem(self, in_dest_outline, in_src_outline, in_item);
					} else {
						ok = slim_false;
					}
				}
			}
			break;
		case SLIM_TKID_RSSEL_enclosure:
			if (self->fCurItemType != SLIM_RSSTRANS_CURITEM_ITEM) {
				/* enclosure appears without item, ignore */
			} else {
				enclosure_pix = slim_pix_nil;
				type = SLIM_MIME_UNCERTAIN;
				size = -1;
				TOutlineAttributesReader_Start(&reader, in_src_outline, in_item->uElement.fAttrPix);
				while (ok && TOutlineAttributesReader_Next(&reader, &id, &s, &slen)) {
					rss_attr_info = TOutlineNameID_ToRSSAttrInfo(id);
					if (rss_attr_info) {
						switch (rss_attr_info->fBase.fID) {
						case SLIM_TKID_RSSAT_url:
							slim_ss_zapwhite(&s, &slen);
							if (slen > 0) {
								err = TNetDoc_MakeResolvedURLByXMLBase(self->fBase.fNetDoc->fPrev, self->fBase.fClass->fURLSchemeInfoClass,
																	   in_pix, s, slen, TPageOutline_ContentStringCharSet(in_src_outline),
																	   TPageOutline_OriginalCharSet(in_src_outline), &url, slim_nil);
								switch (err) {
								case SLIM_E_OK:
									t = TURLString_Lock(url);
									ok = TPageOutline_AddMetaLink(in_dest_outline, self->fDstCurItemPix,
										t, TURLString_Length(url),
										SLIM_METABOX_LINK_FLAG_ATTACHEMENT, SLIM_METABOX_LINK_TYPE_OBJECT,
										SLIM_CSS_MT_ALL, self->fDataPoolRootPix, &enclosure_pix);
									TURLString_Unlock(url);
									TURLString_Delete(url);
									break;
								case SLIM_E_NOMEM:
									ok = slim_false;
									break;
								default:
									ok = slim_true;
									break;
								}
								break;
							}
							break;
						case SLIM_TKID_RSSAT_length:
							slim_ss_zapwhite(&s, &slen);
							if (slen > 0) {
								size = slim_ss_atoi(s, slen, &t, &tlen);
								if (s == t)
									size = -1;
							}
							break;
						case SLIM_TKID_RSSAT_type:
							slim_ss_zapwhite(&s, &slen);
							if (slen > 0) {
								type = MIMEInfo_IDFindSS(self->fBase.fClass->fMIMEInfoClass, s, slen);
							}
							break;
						default:
							break;
						}
					}
				}
				TOutlineAttributesReader_End(&reader);
				if (enclosure_pix != slim_pix_nil) {
					if (ok && type != SLIM_MIME_UNCERTAIN) {
						ok = TPageOutline_AddMetaInteger(in_dest_outline, enclosure_pix, type,
							SLIM_FLAG_NONE, SLIM_METABOX_INT_TYPE_MIMETYPE, slim_nil);
					}
					if (ok && size >= 0) {
						ok = TPageOutline_AddMetaInteger(in_dest_outline, enclosure_pix, size,
							SLIM_FLAG_NONE, SLIM_METABOX_INT_TYPE_SIZE, slim_nil);
					}
				}
			}
			break;
		default:
			break;
		}
	} else if (TOutlineItem_IsXHTMLElement(in_item)) {
		html_elem_info = TOutlineNameID_ToHTMLElementInfo(&in_item->uElement.fNameID);
		switch (html_elem_info->fBase.fID) {
		case SLIM_TKID_HTEL_link:
			if (self->fCurItemType != SLIM_RSSTRANS_CURITEM_CHANNEL
				&& self->fCurItemType != SLIM_RSSTRANS_CURITEM_ITEM) {
				/* link appears without channel/item, ignore */
			} else {
				url = slim_nil;
				media = SLIM_CSS_MT_ALL;
				type = SLIM_MIME_UNKNOWN;
				TOutlineAttributesReader_Start(&reader, in_src_outline, in_item->uElement.fAttrPix);
				while (ok && TOutlineAttributesReader_Next(&reader, &id, &s, &slen)) {
					html_attr_info = TOutlineNameID_ToHTMLAttrInfo(id);
					if (html_attr_info) {
						switch (html_attr_info->fBase.fID) {
						case SLIM_TKID_HTAT_href:
							SLIM_ASSERT(url == slim_nil);
							err = TNetDoc_MakeResolvedURLByXMLBase(self->fBase.fNetDoc->fPrev, self->fBase.fClass->fURLSchemeInfoClass,
																   in_pix, s, slen, TPageOutline_ContentStringCharSet(in_src_outline),
																   TPageOutline_OriginalCharSet(in_src_outline), &url, slim_nil);
							ok = (err == SLIM_E_OK);
							break;
						case SLIM_TKID_HTAT_rel:
							SLIM_SPLIT_SS_SET(ss[0], s, slen);
							while (slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE)) {
								if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("stylesheet"), 10))
									stylesheet = slim_true;
								else if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("alternate"), 9))
									alternate = slim_true;
							}
							break;
						case SLIM_TKID_HTAT_media:
							if (reader.fValue.len > 0)
								media = slim_www_read_html_media(TNetDoc_PageDepot(self->fBase.fNetDoc),s, slen);
							break;
						case SLIM_TKID_HTAT_type:
							MIMEInfo_ReadContentTypeHeader(self->fBase.fClass->fMIMEInfoClass,
								s, slen, &type, slim_nil);
							break;
						default:
							break;
						}
					}
				}
				TOutlineAttributesReader_End(&reader);
				if (url != slim_nil) {
					if (ok && alternate && !stylesheet && url != slim_nil &&
						MIMEInfo_IDIsHTML(self->fBase.fClass->fMIMEInfoClass, type)) {
						s = TURLString_Lock(url);
						ok = TPageOutline_AddMetaLink(in_dest_outline, self->fDstCurItemPix,
							s, TURLString_Length(url), SLIM_FLAG_NONE,
							SLIM_METABOX_LINK_TYPE_HYPERLINK, media,
							self->fDataPoolRootPix, slim_nil);
						TURLString_Unlock(url);
					}
					TURLString_Delete(url);
				}
			}
		}
	}
	
	return ok;
}

static slim_bool
TRSSTransformer_TranslateCloseElement(TRSSTransformer *self, TPageOutline *in_dest_outline,
									  TPageOutline *in_src_outline, slim_pix in_pix, TOutlineItem *in_item)
{
	TRSSElementInfo *rss_info;
	TDCElementInfo *dc_info;
	TContElementInfo *cont_info;
	TString str;
	TURLString url;
	slim_int err, mimetype;
	slim_bool ok = slim_true;
	slim_char *s;
	slim_int str_len;

	if (TOutlineItem_IsRSSElement(in_item)) {
		rss_info = TOutlineItem_GetRSSElementInfo(in_item);
		switch (rss_info->fBase.fID) {
		case SLIM_TKID_RSSEL_channel:
		case SLIM_TKID_RSSEL_Channel:
			if (self->fSrcChannelPix == in_pix) {
				ok = TRSSTransformer_CloseChannel(self, in_dest_outline);
			}
			break;
		case SLIM_TKID_RSSEL_image:
		case SLIM_TKID_RSSEL_textinput:
			if (!(self->fFlag & SLIM_RSSTRANS_FLAG_CHANNEL_DONE)) {
				break;	/* ignore declaration */
			}
			/* fall through */
		case SLIM_TKID_RSSEL_item:
			if (self->fSrcChannelPix == slim_pix_nil) {
				/* item appears without channel, ignore */
			} else if (self->fSrcCurItemPix == in_pix) {
				ok = TRSSTransformer_CloseItem(self, in_dest_outline);
			}
			break;
		case SLIM_TKID_RSSEL_title:
			if (self->fCurItemType == SLIM_RSSTRANS_CURITEM_NONE) {
				/* title appears without channel/item, ignore */
			} else {
				err = TPageOutline_CatTextChildren(in_src_outline, in_pix, &str, &str_len, SLIM_FLAG_NONE);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					s = TString_Lock(str);
					ok = TPageOutline_AddMetaText(in_dest_outline, self->fDstCurItemPix,
						s, str_len, SLIM_FLAG_NONE, SLIM_METABOX_TEXT_TYPE_TITLE,
						self->fDataPoolRootPix, slim_nil);
					TString_Unlock(str);
					TString_Delete(str);
				}
			}
			break;
		case SLIM_TKID_RSSEL_link:
			if (self->fCurItemType == SLIM_RSSTRANS_CURITEM_NONE) {
				/* link appears without channel/item, ignore */
			} else {
				err = TPageOutline_CatTextChildren(in_src_outline, in_pix, &str, &str_len, SLIM_FLAG_NONE);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					switch (self->fCurItemType) {
					case SLIM_RSSTRANS_CURITEM_CHANNEL:
					case SLIM_RSSTRANS_CURITEM_ITEM:
					case SLIM_RSSTRANS_CURITEM_IMAGE:
						s = TString_Lock(str);
						err = TNetDoc_MakeResolvedURLByXMLBase(self->fBase.fNetDoc->fPrev, self->fBase.fClass->fURLSchemeInfoClass,
															   in_pix, s, str_len,
															   TPageOutline_ContentStringCharSet(in_src_outline),
															   TPageOutline_OriginalCharSet(in_src_outline), &url, slim_nil);
						TString_Unlock(str);
						switch (err) {
						case SLIM_E_OK:
							s = TURLString_Lock(url);
							ok = TPageOutline_AddMetaLink(in_dest_outline, self->fDstCurItemPix,
								s, TURLString_Length(url), SLIM_FLAG_NONE,
								SLIM_METABOX_LINK_TYPE_HYPERLINK, SLIM_CSS_MT_ALL,
								self->fDataPoolRootPix, slim_nil);
							TURLString_Unlock(url);
							TURLString_Delete(url);
							break;
						case SLIM_E_NOMEM:
							ok = slim_false;
							break;
						default:
							ok = slim_true;
							break;
						}
						break;
					case SLIM_RSSTRANS_CURITEM_TEXTINPUT:
					default:
						break;
					}
					TString_Delete(str);
				}
			}
			break;
		case SLIM_TKID_RSSEL_description:
			if (self->fCurItemType == SLIM_RSSTRANS_CURITEM_NONE) {
				/* description appears without channel/item, ignore */
			} else {
				err = TPageOutline_CatTextChildren(in_src_outline, in_pix, &str, &str_len, SLIM_FLAG_NONE);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					mimetype = TRSSTransformer_DetermineTextMIMEType(self, in_src_outline, str);
					if (mimetype == SLIM_MIME_TEXT_PLAIN) {
						s = TString_Lock(str);
						ok = TPageOutline_AddMetaText(in_dest_outline, self->fDstCurItemPix,
							s, str_len,
							SLIM_FLAG_NONE, SLIM_METABOX_TEXT_TYPE_DESCRIPTION,
							self->fDataPoolRootPix, slim_nil);
					} else {
						err = TNetDoc_MakeXMLBaseURL(self->fBase.fNetDoc->fPrev, self->fBase.fClass->fURLSchemeInfoClass,
													 in_pix, TPageOutline_OriginalCharSet(in_src_outline), &url, slim_nil);
						if (err == SLIM_E_INVAL) {
							url = slim_nil;
							err = SLIM_E_OK;
						}
						if (err == SLIM_E_OK) {
							s = TString_Lock(str);
							ok = TPageOutline_AddMetaContent(in_dest_outline, self->fDstCurItemPix,
															 s, str_len, mimetype, url,
															 SLIM_FLAG_NONE, SLIM_METABOX_CONTENT_TYPE_DESCRIPTION,
															 self->fDataPoolRootPix, slim_nil);
							if (url) {
								TURLString_Delete(url);
							}
						} else {
							ok = slim_false;
						}
					}
					TString_Unlock(str);
					TString_Delete(str);
				}
			}
			break;
		case SLIM_TKID_RSSEL_lastBuildDate:
		case SLIM_TKID_RSSEL_pubDate:
			if (self->fCurItemType == SLIM_RSSTRANS_CURITEM_NONE) {
				/* lastBuildDate/pubDate appears without channel/item, ignore */
			} else if (self->fCurItemType == SLIM_RSSTRANS_CURITEM_ITEM && rss_info->fBase.fID == SLIM_TKID_RSSEL_lastBuildDate) {
				/* lastBuildDate appears in item, ignore */
			} else {
				err = TPageOutline_CatTextChildren(in_src_outline, in_pix, &str, &str_len, SLIM_FLAG_NONE);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					switch (rss_info->fBase.fID) {
					case SLIM_TKID_RSSEL_lastBuildDate:
						s = TString_Lock(str);
						ok = TPageOutline_AddMetaDate(in_dest_outline, self->fDstCurItemPix,
							s, str_len, SLIM_FLAG_NONE, SLIM_METABOX_DATE_TYPE_MODIFIED,
							self->fDataPoolRootPix, slim_nil);
						TString_Unlock(str);
						break;
					case SLIM_TKID_RSSEL_pubDate:
						s = TString_Lock(str);
						ok = TPageOutline_AddMetaDate(in_dest_outline, self->fDstCurItemPix,
							s, str_len, SLIM_FLAG_NONE, SLIM_METABOX_DATE_TYPE_PUBLISHED,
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
		case SLIM_TKID_RSSEL_copyright:
		case SLIM_TKID_RSSEL_language:
			if (self->fCurItemType != SLIM_RSSTRANS_CURITEM_CHANNEL) {
				/* copyright/language appears without channel, ignore */
			} else {
				err = TPageOutline_CatTextChildren(in_src_outline, in_pix, &str, &str_len, SLIM_FLAG_NONE);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					switch (rss_info->fBase.fID) {
					case SLIM_TKID_RSSEL_copyright:
						s = TString_Lock(str);
						ok = TPageOutline_AddMetaText(in_dest_outline, self->fDstCurItemPix,
							s, str_len, SLIM_FLAG_NONE, SLIM_METABOX_TEXT_TYPE_COPYRIGHT,
							self->fDataPoolRootPix, slim_nil);
						TString_Unlock(str);
						break;
					case SLIM_TKID_RSSEL_language:
						s = TString_Lock(str);
						ok = TPageOutline_AddMetaText(in_dest_outline, self->fDstCurItemPix,
							s, str_len, SLIM_FLAG_NONE, SLIM_METABOX_TEXT_TYPE_LANGUAGE,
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
		case SLIM_TKID_RSSEL_guid:
			if (self->fCurItemType != SLIM_RSSTRANS_CURITEM_ITEM) {
				/* guid appears without item, ignore */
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
		case SLIM_TKID_RSSEL_url:
			if (self->fCurItemType != SLIM_RSSTRANS_CURITEM_IMAGE) {
				/* url appears without image, ignore */
			} else {
				err = TPageOutline_CatTextChildren(in_src_outline, in_pix, &str, &str_len, SLIM_FLAG_NONE);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					s = TString_Lock(str);
					err = TNetDoc_MakeResolvedURLByXMLBase(self->fBase.fNetDoc->fPrev, self->fBase.fClass->fURLSchemeInfoClass,
														   in_pix, s, str_len,
														   TPageOutline_ContentStringCharSet(in_src_outline),
														   TPageOutline_OriginalCharSet(in_src_outline), &url, slim_nil);
					TString_Unlock(str);
					switch (err) {
					case SLIM_E_OK:
						s = TURLString_Lock(url);
						ok = TPageOutline_AddMetaLink(in_dest_outline, self->fDstCurItemPix,
							s, TURLString_Length(url),
							SLIM_METABOX_LINK_FLAG_REPLACED, SLIM_METABOX_LINK_TYPE_IMAGE,
							SLIM_CSS_MT_ALL, self->fDataPoolRootPix, slim_nil);
						TURLString_Unlock(url);
						TURLString_Delete(url);
						break;
					case SLIM_E_NOMEM:
						ok = slim_false;
						break;
					default:
						ok = slim_true;
						break;
					}
					TString_Delete(str);
				}
			}
			break;
		default:
			break;
		}
	} else if (TOutlineItem_IsContElement(in_item)) {
		cont_info = TOutlineItem_GetContElementInfo(in_item);
		switch (cont_info->fBase.fID) {
		case SLIM_TKID_CONTEL_encoded:
			if (self->fCurItemType == SLIM_RSSTRANS_CURITEM_NONE) {
				/* content:encoded appears without channel/item, ignore */
			} else {
				err = TNetDoc_MakeXMLBaseURL(self->fBase.fNetDoc->fPrev, self->fBase.fClass->fURLSchemeInfoClass,
											 in_pix, TPageOutline_OriginalCharSet(in_src_outline), &url, slim_nil);
				if (err == SLIM_E_INVAL) {
					url = slim_nil;
				} else if (err != SLIM_E_OK) {
					ok = slim_false;
					break;
				}
				err = TPageOutline_CatTextChildren(in_src_outline, in_pix, &str, &str_len, SLIM_FLAG_NONE);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					s = TString_Lock(str);
					ok = TPageOutline_AddMetaContent(in_dest_outline, self->fDstCurItemPix,
						s, str_len, SLIM_MIME_TEXT_HTML /* Ugh!: */, url,
						SLIM_FLAG_NONE, SLIM_METABOX_CONTENT_TYPE_CONTENT,
						self->fDataPoolRootPix, slim_nil);
					TString_Unlock(str);
					TString_Delete(str);
				}
				if (url) {
					TURLString_Delete(url);
				}
			}
			break;
		default:
			break;
		}
	} else if (TOutlineItem_IsDCElement(in_item)) {
		dc_info = TOutlineItem_GetDCElementInfo(in_item);
		switch (dc_info->fBase.fID) {
		case SLIM_TKID_DCEL_date:
			if (self->fCurItemType == SLIM_RSSTRANS_CURITEM_NONE) {
				/* dc:date appears without channel/item, ignore */
			} else {
				err = TPageOutline_CatTextChildren(in_src_outline, in_pix, &str, &str_len, SLIM_FLAG_NONE);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					s = TString_Lock(str);
					ok = TPageOutline_AddMetaDate(in_dest_outline, self->fDstCurItemPix,
						s, str_len, SLIM_FLAG_NONE, SLIM_METABOX_DATE_TYPE_PUBLISHED,
						self->fDataPoolRootPix, slim_nil);
					TString_Unlock(str);
					TString_Delete(str);
				}
			}
			break;
		case SLIM_TKID_DCEL_rights:
		case SLIM_TKID_DCEL_language:
			if (self->fCurItemType == SLIM_RSSTRANS_CURITEM_NONE) {
				/* dc:rights/dc:language appears without channel/item, ignore */
			} else {
				err = TPageOutline_CatTextChildren(in_src_outline, in_pix, &str, &str_len, SLIM_FLAG_NONE);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					switch (dc_info->fBase.fID) {
					case SLIM_TKID_DCEL_rights:
						s = TString_Lock(str);
						ok = TPageOutline_AddMetaText(in_dest_outline, self->fDstCurItemPix,
							s, str_len, SLIM_FLAG_NONE, SLIM_METABOX_TEXT_TYPE_COPYRIGHT,
							self->fDataPoolRootPix, slim_nil);
						TString_Unlock(str);
						break;
					case SLIM_TKID_DCEL_language:
						s = TString_Lock(str);
						ok = TPageOutline_AddMetaText(in_dest_outline, self->fDstCurItemPix,
							s, str_len, SLIM_FLAG_NONE, SLIM_METABOX_TEXT_TYPE_LANGUAGE,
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
		default:
			break;
		}
	}
	return ok;
}

static slim_int
RSSTransformer_Progress(TContentParser *in_self)
{
	TRSSTransformer *self;
	slim_int start, max_stay_time, to_dir, dir;
	slim_pix to_pix, root_pix, pix;
	slim_int charset;
	slim_bool ok;
	TPageOutline *outline;
	TOutlineItem *item;

	self = (TRSSTransformer *)in_self;
	if (in_self->fNetDoc == slim_nil || in_self->fNetDoc->fPrev == slim_nil) {
		SLIM_ASSERT(slim_false);
		return SLIM_POLL_DONE;
	}
	if (self->fFlag & SLIM_RSSTRANS_FLAG_DONE)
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
				self->fFlag |= SLIM_RSSTRANS_FLAG_DONE;
			}
			break;
		}
		TPageOutlineTraverse_Next(&self->fTrav, outline, &pix, &dir);

		item = TPageOutline_LockItem(outline, pix);
		if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) {
			if (dir == SLIM_DOWN)
				ok = TRSSTransformer_TranslateOpenElement(self, in_self->fPageOutline, outline, pix, item);
			else
				ok = TRSSTransformer_TranslateCloseElement(self, in_self->fPageOutline, outline, pix, item);
		} else {
			ok = slim_true;
		}
		TPageOutline_UnlockItem(outline, pix);
		if (!ok) {
			self->fFlag |= SLIM_RSSTRANS_FLAG_DONE | SLIM_RSSTRANS_FLAG_ERROR;
			break;
		}
	} while (max_stay_time < 0 ? slim_true : (slimGetTickCount() - start) < max_stay_time);

	if (self->fFlag & SLIM_RSSTRANS_FLAG_DONE) {
		if (!(self->fFlag & SLIM_RSSTRANS_FLAG_CHANNEL_DONE)) {
			TPageOutline_CloseMetaItem(in_self->fPageOutline, self->fDstChannelPix);
			self->fFlag |= SLIM_RSSTRANS_FLAG_CHANNEL_DONE;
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
RSSTransformer_Abort(TContentParser *base)
{
	TRSSTransformer *self;

	self = (TRSSTransformer *)base;
	self->fFlag |= SLIM_RSSTRANS_FLAG_DONE;
}

void
RSSTransformer_Tidy(TContentParser *base)
{
	TRSSTransformer *self;

	if (base->fFlag & SLIM_CONTPARSER_STARTED) {
		self = (TRSSTransformer *)base;
		self->fCurItemType = SLIM_RSSTRANS_CURITEM_NONE;
		self->fSrcChannelPix = self->fSrcCurItemPix = slim_pix_nil;
		self->fDstChannelPix = self->fDstCurItemPix = slim_pix_nil;
		TPageOutline_TidyDataPool(base->fPageOutline, self->fDataPoolRootPix);
		self->fDataPoolRootPix = slim_pix_nil;
	}
}

void
RSSTransformer_Initialize(TRSSTransformerClass *in_class, TURLSchemeInfoClass *in_scheme_class,
						  TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class,
						  TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time)
{
	ContentParser_Initialize(&in_class->fBase, in_scheme_class,
		in_cdatafmt_class, in_dtmn_class, in_schema_store, in_max_stay_time);

	in_class->fBase.fStartProc = RSSTransformer_Start;
	in_class->fBase.fParseProc = slim_nil;
	in_class->fBase.fProgressProc = RSSTransformer_Progress;
	in_class->fBase.fAbortProc = RSSTransformer_Abort;
	in_class->fBase.fTidyProc = RSSTransformer_Tidy;
	in_class->fBase.fTidyForRestartProc = RSSTransformer_Tidy;
	in_class->fBase.fSelectDefaultSchema = slim_nil;

	in_class->fAltLinkMedia = SLIM_CSS_MT_ALL;
}

static slim_bool
RSSTransformer_NotifyStart(TNetDoc *in_netdoc)
{
	slim_bool ok;

	if (in_netdoc->fNext == slim_nil) {
		ok = TNetDocChain_Start(in_netdoc->fNetDocChain, in_netdoc->fContent,
			&in_netdoc->fClass->fBrowser->fRSSTransformationEvaluator);
		if (!ok)
			return slim_false;
	}

	return slim_true;
}

static slim_int
RSSTransformer_ItemSize(slim_int in_outline_item_type, TOutlineNameID *in_nameid, slim_int in_default_size)
{
	switch (in_outline_item_type) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		return sizeof(TRSSBox_Element);
	case SLIM_OUTLINE_TYPEID_TEXT:
		return sizeof(TRSSBox_Text);
	default:
		return in_default_size;
	}
}

void
RSSTransformer_InitNetDocProcessor(TNetDocProcessorClass *procclass)
{
	procclass->fStartProc = RSSTransformer_NotifyStart;
	procclass->fItemSizeProc = RSSTransformer_ItemSize;
}

#endif /* SLIM_CONFIG_USE_RSS */
