/*
	nf_meta_extractor.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/nf/metapack/metapack.h>

/* meta info */

static void
TPageOutline_TidyMetainfoEntry(TPageOutline *self, slim_pix in_entry_pix)
{
	TPageOutlineTraverse trav;
	TMetainfoEntry *entry;
	TMetainfoItem *item;
	slim_pix pix, prev_pix;
	slim_int dir;

	entry = TPageOutline_LockItem(self, in_entry_pix);
	prev_pix = slim_pix_nil;
	TPageOutlineTraverse_Initialize(&trav, in_entry_pix, SLIM_DOWN);
	TPageOutlineTraverse_Next(&trav, self, &pix, &dir);	/* skip entry */
	for (;;) {
		TPageOutlineTraverse_Next(&trav, self, &pix, &dir);
		if (prev_pix != slim_pix_nil) {
			if (entry->fNotifyItemProc) {
				(*entry->fNotifyItemProc)(entry->fNotifier, prev_pix,
					entry->fItems - 1, SLIM_METAINFO_NTFY_REMOVE, entry->fNotifyItemAux);
			}
			item = TPageOutline_LocateItem(self, prev_pix);
			(entry->fTidyItemProc)(self, item);
			TPageOutline_UnlocateItem(self, prev_pix);
			TPageOutline_RemoveItem(self, prev_pix);
			entry->fItems--;
			prev_pix = slim_pix_nil;
		}
		if (TPageOutlineTraverse_Visited(&trav, in_entry_pix, SLIM_UP))
			break;
		if (dir == SLIM_UP) {
			prev_pix = pix;
		}
	}
	TPageOutline_UnlockItem(self, in_entry_pix);
}

slim_pix
TPageOutline_FindMetainfoEntry(TPageOutline *self, slim_pix in_pool_pix, slim_int in_type)
{
	TMetainfoEntry *entry;
	slim_pix entry_pix;
	slim_bool found = slim_false;

	if (in_pool_pix == slim_pix_nil)
		return slim_pix_nil;
	entry_pix = TPageOutline_FirstChild(self, in_pool_pix);
	while (entry_pix != slim_pix_nil) {
		entry = TPageOutline_LocateItem(self, entry_pix);
		if (entry->fType == in_type)
			found = slim_true;
		TPageOutline_UnlocateItem(self, entry_pix);
		if (found)
			break;
		entry_pix = TPageOutline_NextItem(self, entry_pix);
	}
	return entry_pix;
}

slim_pix
TPageOutline_NewMetainfoItem(TPageOutline *self, slim_pix in_entry_pix, slim_int in_flag,
							 slim_opaque in_identifier, slim_opaque in_predicate,
							 slim_opaque in_subject, slim_opaque in_object)
{
	TMetainfoEntry *entry;
	TMetainfoItem *item;
	slim_pix item_pix;
	slim_bool ok;

	item_pix = TPageOutline_NewItem(self, sizeof(TMetainfoItem));
	if (item_pix == slim_pix_nil)
		return slim_pix_nil;

	entry = TPageOutline_LockItem(self, in_entry_pix);
	item = TPageOutline_LockItem(self, item_pix);
	item->fFlag = in_flag;
	ok = (*entry->fInitItemProc)(self, item, in_identifier, in_predicate, in_subject, in_object);
	if (ok)
		entry->fItems++;
	TPageOutline_UnlockItem(self, item_pix);
	TPageOutline_UnlockItem(self, in_entry_pix);
	if (ok)
		return item_pix;
	TPageOutline_RemoveItem(self, item_pix);
	return slim_pix_nil;
}

void
TPageOutline_DeleteMetainfoItem(TPageOutline *self, slim_pix in_entry_pix, slim_pix in_item_pix)
{
	TMetainfoEntry *entry;
	TMetainfoItem *item;

	entry = TPageOutline_LockItem(self, in_entry_pix);
	item = TPageOutline_LockItem(self, in_item_pix);
	if (entry->fNotifyItemProc) {
		(*entry->fNotifyItemProc)(entry->fNotifier, in_item_pix,
			entry->fItems - 1, SLIM_METAINFO_NTFY_REMOVE, entry->fNotifyItemAux);
	}
	(*entry->fTidyItemProc)(self, item);
	entry->fItems--;
	TPageOutline_UnlockItem(self, in_item_pix);
	TPageOutline_RemoveItem(self, in_item_pix);
	TPageOutline_UnlockItem(self, in_entry_pix);
}

SLIM_API void
TPageOutline_GetMetainfoItem(TPageOutline *self, slim_pix in_item_pix, TMetainfoItem *out_item)
{
	TMetainfoItem *item;

	item = TPageOutline_LocateItem(self, in_item_pix);
	out_item->fFlag = item->fFlag;
	out_item->fIdentifier = item->fIdentifier;
	out_item->fPredicate = item->fPredicate;
	out_item->fSubject = item->fSubject;
	out_item->fObject = item->fObject;
	TPageOutline_UnlocateItem(self, in_item_pix);
}

slim_pix
TPageOutline_NewMetainfoPool(TPageOutline *self)
{
	return TPageOutline_NewItem(self, 1);
}

void
TPageOutline_DeleteMetainfoPool(TPageOutline *self, slim_pix in_pool_pix)
{
	slim_pix entry_pix, next_entry_pix;

	if (in_pool_pix == slim_pix_nil)
		return;
	entry_pix = TPageOutline_FirstChild(self, in_pool_pix);
	while (entry_pix != slim_pix_nil) {
		next_entry_pix = TPageOutline_NextItem(self, entry_pix);
		TPageOutline_TidyMetainfoEntry(self, entry_pix);
		TPageOutline_RemoveItem(self, entry_pix);
		entry_pix = next_entry_pix;
	}
}

/* meta info holder */

SLIM_API slim_pix
TMetainfoHolder_FirstChild(TMetainfoHolder *self, slim_pix in_pix)
{
	return TPageOutline_FirstChild(self->fOutline, in_pix);
}

SLIM_API slim_pix
TMetainfoHolder_LastChild(TMetainfoHolder *self, slim_pix in_pix)
{
	return TPageOutline_LastChild(self->fOutline, in_pix);
}

SLIM_API slim_pix
TMetainfoHolder_NextItem(TMetainfoHolder *self, slim_pix in_pix)
{
	return TPageOutline_NextItem(self->fOutline, in_pix);
}

SLIM_API slim_pix
TMetainfoHolder_PrevItem(TMetainfoHolder *self, slim_pix in_pix)
{
	return TPageOutline_PrevItem(self->fOutline, in_pix);
}

/*
 * list of URL
 *
 * fIdentifier	outline pix
 * fPredicate	subtype
 * fSubject		title string
 * fObject		URL
 */

static slim_bool
TPageOutline_InitMetaURLListItem(TPageOutline *self, TMetainfoItem *in_item,
								 slim_opaque in_identifier, slim_opaque in_predicate,
								 slim_opaque in_subject, slim_opaque in_object)
{
	TFixedString title, new_title = slim_nil;
	TURLString url, new_url = slim_nil;

	title = (TFixedString)in_subject;
	url = (TURLString)in_object;

	if (title) {
		new_title = FixedString_NewFS(title);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (new_title == slim_nil)
			goto memory_error;
#endif
	}
	if (url) {
		new_url = URLString_NewUS(url);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (new_url == slim_nil)
			goto memory_error;
#endif
	}

	in_item->fIdentifier = in_identifier;
	in_item->fPredicate = in_predicate;
	in_item->fSubject = (slim_opaque)new_title;
	in_item->fObject = (slim_opaque)new_url;
	return slim_true;

#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
memory_error:
	if (new_url)
		TURLString_Delete(new_url);
	if (new_title)
		TFixedString_Delete(new_title);
	return slim_false;
#endif
}

static void
TPageOutline_TidyMetaURLListItem(TPageOutline *self, TMetainfoItem *in_item)
{
	TFixedString title;
	TURLString url;

	title = (TFixedString)in_item->fSubject;
	url = (TURLString)in_item->fObject;
	if (title) {
		TFixedString_Delete(title);
		in_item->fSubject = slim_nil;
	}
	if (url) {
		TURLString_Delete(url);
		in_item->fObject = slim_nil;
	}
}

static void
TPageOutline_InsertMetaURLListItem(TPageOutline *self, slim_pix in_entry_pix, slim_pix in_item_pix)
{
	TMetainfoItem *item;
	slim_int cmp;
	slim_pix outline_pix, pix;
	slim_bool found = slim_false;

	item = TPageOutline_LocateItem(self, in_item_pix);
	outline_pix = (slim_pix)(item->fIdentifier);
	TPageOutline_UnlocateItem(self, in_item_pix);

	pix = TPageOutline_LastChild(self, in_entry_pix);
	while (pix) {
		item = TPageOutline_LocateItem(self, pix);
		if ((slim_pix)(item->fIdentifier) != outline_pix) {
			cmp = TPageOutline_NodeCmp(self, (slim_pix)(item->fIdentifier), SLIM_DOWN,
				outline_pix, SLIM_DOWN);
			if (cmp == SLIM_NODE_CMP_PRECEDING || cmp == SLIM_NODE_CMP_DIFFERENT_TREE) {
				found = slim_true;
			}
		}
		TPageOutline_UnlocateItem(self, pix);
		if (found) {
			TPageOutline_ChainChildAfter(self, in_entry_pix, pix, in_item_pix);
			return;
		}
		pix = TPageOutline_PrevItem(self, pix);
	}
	TPageOutline_ChainChildFirst(self, in_entry_pix, in_item_pix);
}

static slim_pix
TPageOutline_FindMetaURLListItem(TPageOutline *self, slim_pix in_start_pix, slim_pix in_outline_pix)
{
	TMetainfoItem *item;
	slim_pix pix;
	slim_bool found = slim_false;

	pix = in_start_pix;
	while (pix) {
		item = TPageOutline_LocateItem(self, pix);
		if ((slim_pix)(item->fIdentifier) == in_outline_pix)
			found = slim_true;
		TPageOutline_UnlocateItem(self, pix);
		if (found)
			break;
		pix = TPageOutline_NextItem(self, pix);
	}
	return pix;
}

slim_pix
TPageOutline_NthMetaURLListItem(TPageOutline *self, slim_pix in_entry_pix, slim_int in_nth)
{
	slim_pix pix;

	pix = TPageOutline_FirstChild(self, in_entry_pix);
	while (pix && in_nth > 0) {
		pix = TPageOutline_NextItem(self, pix);
		in_nth--;
	}
	return pix;
}

slim_bool
TPageOutline_AppendMetaURLListItem(TPageOutline *self, slim_pix in_entry_pix, slim_pix in_outline_pix,
								   slim_int in_subtype, TFixedString in_title, TURLString in_url)
{
	TMetainfoEntry *entry;
	slim_pix pix;

	pix = TPageOutline_NewMetainfoItem(self, in_entry_pix, SLIM_FLAG_NONE,
		(slim_opaque)in_outline_pix, (slim_opaque)in_subtype,
		(slim_opaque)in_title, (slim_opaque)in_url);
	if (pix == slim_pix_nil)
		return slim_false;
	TPageOutline_ChainChildLast(self, in_entry_pix, pix);
	entry = TPageOutline_LockItem(self, in_entry_pix);
	if (entry->fNotifyItemProc) {
		(*entry->fNotifyItemProc)(entry->fNotifier, pix,
			entry->fItems, SLIM_METAINFO_NTFY_ADD, entry->fNotifyItemAux);
	}
	TPageOutline_UnlockItem(self, in_entry_pix);
	return slim_true;
}

slim_bool
TPageOutline_UpdateMetaURLListItem(TPageOutline *self, slim_pix in_entry_pix, slim_pix in_outline_pix,
								   slim_int in_subtype, TFixedString in_title, TURLString in_url)
{
	TMetainfoEntry *entry;
	TMetainfoItem *item;
	TURLString url = slim_nil;
	TFixedString title = slim_nil;
	slim_pix pix;

	pix = TPageOutline_FindMetaURLListItem(self,
		TPageOutline_FirstChild(self, in_entry_pix), in_outline_pix);
	if (pix) {
		if (in_url) {
			url = URLString_NewUS(in_url);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
			if (url == slim_nil)
				return slim_false;
#endif
		}
		if (in_title) {
			title = FixedString_NewFS(in_title);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
			if (title == slim_nil) {
				if (url)
					TURLString_Delete(url);
				return slim_false;
			}
#endif
		}
		item = TPageOutline_LocateItem(self, pix);
		TPageOutline_TidyMetaURLListItem(self, item);
		item->fPredicate = (slim_opaque)in_subtype;
		item->fSubject = (slim_opaque)title;
		item->fObject = (slim_opaque)url;
		TPageOutline_UnlocateItem(self, pix);
		TPageOutline_InsertMetaURLListItem(self, in_entry_pix, pix);
		entry = TPageOutline_LockItem(self, in_entry_pix);
		if (entry->fNotifyItemProc) {
			(*entry->fNotifyItemProc)(entry->fNotifier, pix,
				entry->fItems, SLIM_METAINFO_NTFY_UPDATE, entry->fNotifyItemAux);
		}
		TPageOutline_UnlockItem(self, in_entry_pix);
	} else {
		pix = TPageOutline_NewMetainfoItem(self, in_entry_pix, SLIM_FLAG_NONE,
			(slim_opaque)in_outline_pix, (slim_opaque)in_subtype,
			(slim_opaque)in_title, (slim_opaque)in_url);
		if (pix == slim_pix_nil)
			return slim_false;
		TPageOutline_InsertMetaURLListItem(self, in_entry_pix, pix);
		entry = TPageOutline_LockItem(self, in_entry_pix);
		if (entry->fNotifyItemProc) {
			(*entry->fNotifyItemProc)(entry->fNotifier, pix,
				entry->fItems, SLIM_METAINFO_NTFY_ADD, entry->fNotifyItemAux);
		}
		TPageOutline_UnlockItem(self, in_entry_pix);
	}
	return slim_true;
}

slim_pix
TPageOutline_NewMetaURLListEntry(TPageOutline *self, slim_pix in_pool_pix, slim_int in_type)
{
	TMetainfoEntry *entry;
	slim_pix pix;

	pix = TPageOutline_NewItem(self, sizeof(TMetainfoEntry));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	entry = TPageOutline_LocateItem(self, pix);
	entry->fType = in_type;
	entry->fItems = 0;
	entry->fInitItemProc = TPageOutline_InitMetaURLListItem;
	entry->fTidyItemProc = TPageOutline_TidyMetaURLListItem;
	entry->fNotifyItemProc = slim_nil;
	entry->fNotifier = slim_nil;
	entry->fNotifyItemAux = slim_nil;
	TPageOutline_UnlocateItem(self, pix);
	TPageOutline_ChainChildLast(self, in_pool_pix, pix);
	return pix;
}

slim_pix
TNetDoc_MetaURLListEntry(TNetDoc *self, slim_int in_type)
{
	slim_pix pool_pix;

	pool_pix = (slim_pix)self->fMetainfoPool;
	if (pool_pix == slim_pix_nil)
		return slim_pix_nil;
	return TPageOutline_FindMetainfoEntry(
		&self->fPageOutline, pool_pix, in_type);
}

slim_bool
TMetainfoHolder_Init(TMetainfoHolder *self, slim_int in_type, TNetDoc *in_netdoc)
{
	TMetainfoEntry *entry;
	slim_pix entry_pix;

	entry_pix = TNetDoc_MetaURLListEntry(in_netdoc, in_type);
	if (entry_pix == slim_pix_nil)
		return slim_false;
	self->fOutline = &in_netdoc->fPageOutline;
	self->fEntryPix = entry_pix;
	entry = TPageOutline_LocateItem(self->fOutline, entry_pix);
	self->fItems = entry->fItems;
	TPageOutline_UnlocateItem(self->fOutline, entry_pix);
	return slim_true;
}

SLIM_API slim_bool
TMetainfoHolder_InitByPane(TMetainfoHolder *self, slim_int in_type, TBrowserPane *in_pane)
{
	TNetDoc *netdoc;

	if (!TBrowserPane_IsStarted(in_pane))
		return slim_false;
	netdoc = TBrowserPane_NetDoc(in_pane);
	if (netdoc == slim_nil)
		return slim_false;
	return TMetainfoHolder_Init(self, in_type, netdoc);
}

SLIM_API void
TMetainfoHolder_Tidy(TMetainfoHolder *self)
{
	;
}

/* extractor for HTML */

static slim_bool
TNetDoc_PreCheckMetaExtractor(TNetDoc *self, slim_pix in_outline_pix)
{
	TOutlineItem *item;
	THTMLElementInfo *info;

	if (in_outline_pix == slim_pix_nil)
		return slim_false;
	item = TPageOutline_LocateItem(&self->fPageOutline, in_outline_pix);
	if (!TOutlineItem_IsHTMLElement(item)) {
		TPageOutline_UnlocateItem(&self->fPageOutline, in_outline_pix);
		return slim_false;
	}
	info = TOutlineItem_GetHTMLElementInfo(item);
	TPageOutline_UnlocateItem(&self->fPageOutline, in_outline_pix);
	if (!info || info->fBase.fID != SLIM_TKID_HTEL_link)
		return slim_false;
	return slim_true;
}

static slim_bool
TNetDoc_CheckHTMLLINK(TNetDoc *self, slim_pix in_outline_pix,
					  slim_int *out_type, slim_int *out_subtype,
					  TFixedString *out_title, TURLString *out_url)
{
	TPageOutline *outline = &self->fPageOutline;
	TOutlineItem_Element *item;
	TOutlineAttributesReader reader;
	TURLString url = slim_nil;
	TFixedString title = slim_nil;
	slim_bool alternate = slim_false, stylesheet = slim_false;
	slim_bool shortcut = slim_false, icon = slim_false;
	slim_bool css = slim_true, rss = slim_false, atom = slim_false;
	slim_bool rdf = slim_false, xml = slim_false;
	slim_bool rss_title = slim_false;
	slim_bool prefetch = slim_false, next = slim_false;
	slim_int chset, mimetype, err = SLIM_E_OK;
	slim_split_ss ss[2];
	slim_pix attr_pix;

	chset = TPageOutline_ContentStringCharSet(outline);
	item = TPageOutline_LocateItem(outline, in_outline_pix);
	attr_pix = item->fAttrPix;
	TPageOutline_UnlocateItem(outline, in_outline_pix);
	TOutlineAttributesReader_Start(&reader, outline, attr_pix);
	while (TOutlineAttributesReader_Next(&reader, slim_nil, slim_nil, slim_nil)) {
		switch (TOutlineNameID_ToHTMLAttrInfo(reader.fNameID)->fBase.fID) {
		case SLIM_TKID_HTAT_href:
			SLIM_ASSERT(url == slim_nil);
			ss[0] = reader.fValue;
			slim_ss_zapwhite(&ss[0].s, &ss[0].len);
			if (ss[0].s && ss[0].len > 0) {
				err = slim_www_make_html_url(TNetDoc_BaseURL(self), ss[0].s, ss[0].len,
					chset, self->fClass->fContentClass->fURLSchemeInfoClass,
					self->fNetDocChain->fPane, &url, slim_nil);
			}
			break;
		case SLIM_TKID_HTAT_rel:
			ss[0] = reader.fValue;
			slim_ss_zapwhite(&ss[0].s, &ss[0].len);
			while (slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE)) {
				if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("stylesheet"), 10))
					stylesheet = slim_true;
				else if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("alternate"), 9))
					alternate = slim_true;
				else if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("icon"), 4))
					icon = slim_true;
				else if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("shortcut"), 8))
					shortcut = slim_true;
				else if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("prefetch"), 8))
					prefetch = slim_true;
				else if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("next"), 4))
					next = slim_true;
			}
			break;
		case SLIM_TKID_HTAT_type:
			if (MIMEInfo_ReadContentTypeHeader(self->fClass->fContentClass->fMIMEInfoClass,
				reader.fValue.s, reader.fValue.len, &mimetype, slim_nil)) {
				if (mimetype == SLIM_MIME_TEXT_CSS) {
					css = slim_true;
				} else {
					css = slim_false;
					switch (mimetype) {
					case SLIM_MIME_APPLICATION_RSS:
						rss = slim_true; break;
					case SLIM_MIME_APPLICATION_ATOM:
						atom = slim_true; break;
					case SLIM_MIME_APPLICATION_RDF:
						rdf = slim_true; break;
					case SLIM_MIME_TEXT_XML:
					case SLIM_MIME_APPLICATION_XML:
						xml = slim_true; break;
					default:
						break;
					}
				}
			}
			break;
		case SLIM_TKID_HTAT_title:
			ss[0] = reader.fValue;
			if (ss[0].s && ss[0].len > 0) {
				SLIM_ASSERT(title == slim_nil);
				title = FixedString_NewSS(ss[0].s, ss[0].len);
				if (title) {
					slim_ss_zapwhite(&ss[0].s, &ss[0].len);
					while (slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE)) {
						if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("rss"), 3))
							rss_title = slim_true;
					}
				} else {
					err = SLIM_E_NOMEM;
				}
			}
			break;
		default:
			break;
		}
		/* ignore href attribute of LINK tag, when slim_www_make_html_url() returns SLIM_E_INVAL */
		if (err == SLIM_E_NOMEM)
			break;
	}
	TOutlineAttributesReader_End(&reader);
	if (err == SLIM_E_NOMEM) {
		if (url)
			TURLString_Delete(url);
		if (title)
			TFixedString_Delete(title);
		return slim_false;
	}

	*out_type = SLIM_METAINFO_TYPE_UNKNOWN;
	*out_subtype = SLIM_METAINFO_UNKNOWN_enums;
	if (url) {
		if (stylesheet && css) {
			/* CSS */
		} else if (icon) {
			*out_type = SLIM_METAINFO_TYPE_FAVICONURL;
			if (shortcut)
				*out_subtype = SLIM_METAINFO_FAVICON_SHORTCUTICON;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
			else
				*out_subtype = SLIM_METAINFO_FAVICON_ICON;
#endif
		} else if (prefetch) {
			*out_type = SLIM_METAINFO_TYPE_PREFETCHURL;
			*out_subtype = SLIM_METAINFO_PREFETCH_PREFETCH;
		} else if (next) {
			*out_type = SLIM_METAINFO_TYPE_PREFETCHURL;
			*out_subtype = SLIM_METAINFO_PREFETCH_NEXT;
		} else if (alternate) {
			if (rss) {
				*out_type = SLIM_METAINFO_TYPE_FEEDURL;
				*out_subtype = SLIM_METAINFO_FEED_RSS;
			} else if (atom) {
				*out_type = SLIM_METAINFO_TYPE_FEEDURL;
				*out_subtype = SLIM_METAINFO_FEED_ATOM;
			} else if (rss_title) {
				if (rdf) {
					*out_type = SLIM_METAINFO_TYPE_FEEDURL;
					*out_subtype = SLIM_METAINFO_FEED_RDF_RSS;
				} else if (xml) {
					*out_type = SLIM_METAINFO_TYPE_FEEDURL;
					*out_subtype = SLIM_METAINFO_FEED_XML_RSS;
				}
			}
		}
	}
	*out_title = title;
	*out_url = url;
	return slim_true;
}

static slim_int
TNetDoc_UpdateMetaURLByHTMLLINK(TNetDoc *self, slim_pix in_pool_pix, slim_pix in_outline_pix)
{
	TPageOutline *outline = &self->fPageOutline;
	TURLString url = slim_nil;
	TFixedString title = slim_nil;
	slim_int err, type, subtype;
	slim_pix entry_pix = slim_pix_nil;

	if (!TNetDoc_CheckHTMLLINK(self, in_outline_pix, &type, &subtype, &title, &url))
		return SLIM_E_NOMEM;

	switch (type) {
	case SLIM_METAINFO_TYPE_FEEDURL:
	case SLIM_METAINFO_TYPE_FAVICONURL:
	case SLIM_METAINFO_TYPE_PREFETCHURL:
		entry_pix = TPageOutline_FindMetainfoEntry(outline, in_pool_pix, type);
		break;
	default:
		break;
	}
	if (entry_pix != slim_pix_nil) {
		if (TPageOutline_UpdateMetaURLListItem(outline, entry_pix, in_outline_pix, subtype, title, url))
			err = SLIM_E_OK;
		else
			err = SLIM_E_NOMEM;
	} else {
		err = SLIM_E_NOTFOUND;
	}
	if (title)
		TFixedString_Delete(title);
	if (url)
		TURLString_Delete(url);
	return err;
}

static void
TNetDoc_RemoveMetaURLByHTMLLINK(TNetDoc *self, slim_pix in_pool_pix, slim_pix in_outline_pix)
{
	TPageOutline *outline = &self->fPageOutline;
	slim_pix feed_entry_pix, favicon_entry_pix, prefetch_entry_pix, item_pix, start_item_pix;

	feed_entry_pix = TNetDoc_FeedURLListEntry(self);
	if (feed_entry_pix != slim_pix_nil) {
		start_item_pix = TPageOutline_FirstChild(outline, feed_entry_pix);
		while (start_item_pix) {
			item_pix = TPageOutline_FindMetaURLListItem(outline, start_item_pix, in_outline_pix);
			if (item_pix == slim_pix_nil)
				break;
			start_item_pix = TPageOutline_NextItem(outline, item_pix);
			TPageOutline_DeleteMetainfoItem(outline, feed_entry_pix, item_pix);
		}
	}
	favicon_entry_pix = TNetDoc_FaviconURLListEntry(self);
	if (favicon_entry_pix != slim_pix_nil) {
		start_item_pix = TPageOutline_FirstChild(outline, favicon_entry_pix);
		while (start_item_pix) {
			item_pix = TPageOutline_FindMetaURLListItem(outline, start_item_pix, in_outline_pix);
			if (item_pix == slim_pix_nil)
				break;
			start_item_pix = TPageOutline_NextItem(outline, item_pix);
			TPageOutline_DeleteMetainfoItem(outline, favicon_entry_pix, item_pix);
		}
	}
	prefetch_entry_pix = TNetDoc_PrefetchURLListEntry(self);
	if (prefetch_entry_pix != slim_pix_nil) {
		start_item_pix = TPageOutline_FirstChild(outline, prefetch_entry_pix);
		while (start_item_pix) {
			item_pix = TPageOutline_FindMetaURLListItem(outline, start_item_pix, in_outline_pix);
			if (item_pix == slim_pix_nil)
				break;
			start_item_pix = TPageOutline_NextItem(outline, item_pix);
			TPageOutline_DeleteMetainfoItem(outline, prefetch_entry_pix, item_pix);
		}
	}
}

slim_bool
TNetDoc_NotifyMetaExtractor(TNetDoc *self, slim_int in_type, slim_pix in_pix)
{
	TPageOutline *outline = &self->fPageOutline;
	TBrowserPane *pane = self->fNetDocChain->fPane;
	slim_int err, enable_mask = SLIM_FLAG_NONE;
	slim_pix pool_pix, entry_pix, pref_pix;
	slim_bool ok = slim_true;

	SLIM_PIX_UNINITIALIZE(pref_pix);

	if (self->fMetainfoPool == slim_nil) {
		if (in_type == SLIM_NETDOC_NTFY_DOC_START) {
			pool_pix = TPageOutline_NewMetainfoPool(outline);
			if (pool_pix != slim_pix_nil) {
				if (pane) {
					TBrowserWindow_GetMetaExtrPref(pane->fBrowserWindow, &enable_mask, &pref_pix);
				} else {
					enable_mask = ~SLIM_FLAG_NONE;
					pref_pix = slim_pix_nil;
				}
			}
			if (enable_mask & (1 << SLIM_METAINFO_TYPE_FEEDURL)) {
				if (pool_pix != slim_pix_nil) {
					entry_pix = TPageOutline_NewFeedURLListEntry(outline, pool_pix);
					if (entry_pix) {
						if (pref_pix) {
							TBrowser_SetMetainfoEntryNotifyProc(self->fClass->fBrowser,
								pref_pix, SLIM_METAINFO_TYPE_FEEDURL,
								self, entry_pix);
						}
					} else {
						TPageOutline_DeleteMetainfoPool(outline, pool_pix);
						pool_pix = slim_pix_nil;
					}
				}
			}
			if (enable_mask & (1 << SLIM_METAINFO_TYPE_FAVICONURL)) {
				if (pool_pix != slim_pix_nil) {
					entry_pix = TPageOutline_NewFaviconURLListEntry(outline, pool_pix);
					if (entry_pix) {
						if (pref_pix) {
							SLIM_ASSERT(pane != slim_nil);
							TBrowser_SetMetainfoEntryNotifyProc(self->fClass->fBrowser,
								pref_pix, SLIM_METAINFO_TYPE_FAVICONURL,
								self, entry_pix);
						}
					} else {
						TPageOutline_DeleteMetainfoPool(outline, pool_pix);
						pool_pix = slim_pix_nil;
					}
				}
			}
			if (enable_mask & (1 << SLIM_METAINFO_TYPE_PREFETCHURL)) {
				if (pool_pix != slim_pix_nil) {
					entry_pix = TPageOutline_NewPrefetchURLListEntry(outline, pool_pix);
					if (entry_pix) {
						if (pref_pix) {
							SLIM_ASSERT(pane != slim_nil);
							TBrowser_SetMetainfoEntryNotifyProc(self->fClass->fBrowser,
								pref_pix, SLIM_METAINFO_TYPE_PREFETCHURL,
								self, entry_pix);
						}
					} else {
						TPageOutline_DeleteMetainfoPool(outline, pool_pix);
						pool_pix = slim_pix_nil;
					}
				}
			}
			self->fMetainfoPool = (slim_opaque)pool_pix;
			if (pool_pix == slim_pix_nil)
				return slim_false;
		}
		return slim_true;
	}
	pool_pix = (slim_pix)self->fMetainfoPool;

	switch (in_type) {
	case SLIM_NETDOC_NTFY_ELEM_PARSE:
	case SLIM_NETDOC_NTFY_ELEM_CHAIN:
		SLIM_ASSERT(in_pix != slim_pix_nil);
		SLIM_METAEXTRACTOR_DP(("%s elem %x", in_type == SLIM_NETDOC_NTFY_ELEM_PARSE ? SLIM_T("parsed") : SLIM_T("chained"), in_pix));
		if (TNetDoc_PreCheckMetaExtractor(self, in_pix)) {
			err = TNetDoc_UpdateMetaURLByHTMLLINK(self, pool_pix, in_pix);
			if (err == SLIM_E_OK) {
				/* notify update */
			} else if (err == SLIM_E_NOMEM) {
				ok = slim_false;
			}
		}
		break;
	case SLIM_NETDOC_NTFY_ELEM_UNCHAIN:
		SLIM_ASSERT(in_pix != slim_pix_nil);
		SLIM_METAEXTRACTOR_DP(("unchaining elem %x", in_pix));
		if (TNetDoc_PreCheckMetaExtractor(self, in_pix)) {
			TNetDoc_RemoveMetaURLByHTMLLINK(self, pool_pix, in_pix);
			/* notify update */
		}
		break;
	case SLIM_NETDOC_NTFY_ATTR_MODIFY:
	case SLIM_NETDOC_NTFY_ATTR_REMOVE:
		SLIM_ASSERT(in_pix != slim_pix_nil);
		SLIM_METAEXTRACTOR_DP(("%s attr %x", in_type == SLIM_NETDOC_NTFY_ATTR_MODIFY ? SLIM_T("modified") : SLIM_T("removed"), in_pix));
		if (TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_pix)) {
			if (TNetDoc_PreCheckMetaExtractor(self, in_pix)) {
				err = TNetDoc_UpdateMetaURLByHTMLLINK(self, pool_pix, in_pix);
				if (err == SLIM_E_NOTFOUND) {
					TNetDoc_RemoveMetaURLByHTMLLINK(self, pool_pix, in_pix);
					/* notify update */
				} else if (err == SLIM_E_OK) {
					/* notify update */
				} else if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				}
			}
		}
		break;
	case SLIM_NETDOC_NTFY_TEXT_PARSE:
		SLIM_METAEXTRACTOR_DP(("parsed text %x", in_pix));
		break;
	case SLIM_NETDOC_NTFY_TEXT_CHAIN:
		SLIM_METAEXTRACTOR_DP(("chained text %x", in_pix));
		break;
	case SLIM_NETDOC_NTFY_TEXT_UNCHAIN:
		SLIM_METAEXTRACTOR_DP(("unchaining text %x", in_pix));
		break;
	case SLIM_NETDOC_NTFY_TEXT_MODIFY:
		SLIM_METAEXTRACTOR_DP(("modified text %x", in_pix));
		break;
	case SLIM_NETDOC_NTFY_PI_PARSE:
		SLIM_METAEXTRACTOR_DP(("parsed pi %x", in_pix));
		break;
	case SLIM_NETDOC_NTFY_PI_CHAIN:
		SLIM_METAEXTRACTOR_DP(("chained pi %x", in_pix));
		break;
	case SLIM_NETDOC_NTFY_PI_UNCHAIN:
		SLIM_METAEXTRACTOR_DP(("unchaining pi %x", in_pix));
		break;
	case SLIM_NETDOC_NTFY_PI_MODIFY:
		SLIM_METAEXTRACTOR_DP(("modified pi %x", in_pix));
		break;
	case SLIM_NETDOC_NTFY_DOC_TIDY:
		TPageOutline_DeleteMetainfoPool(outline, (slim_pix)(self->fMetainfoPool));
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return ok;
}

void
TContentParser_NotifyStartMetaExtractor(TContentParser *self)
{
	self->fNetDoc->fNotifyMetainfoPoolProc = TNetDoc_NotifyMetaExtractor;
}

SLIM_API void
TBrowser_EnableMetaExtractor(TBrowser *self)
{
	self->fTextHTMLParserClass.fBase.fNotifyStartProc = TContentParser_NotifyStartMetaExtractor;
#ifdef SLIM_CONFIG_USE_TINYHTML
	self->fTinyHTMLParserClass.fBase.fBase.fNotifyStartProc = TContentParser_NotifyStartMetaExtractor;
#endif
#ifdef SLIM_CONFIG_USE_WML
	self->fWMLParserClass.fBase.fNotifyStartProc = TContentParser_NotifyStartMetaExtractor;
#endif
}

SLIM_API void
TBrowser_DisableMetaExtractor(TBrowser *self)
{
	self->fTextHTMLParserClass.fBase.fNotifyStartProc = slim_nil;
#ifdef SLIM_CONFIG_USE_TINYHTML
	self->fTinyHTMLParserClass.fBase.fBase.fNotifyStartProc = slim_nil;
#endif
#ifdef SLIM_CONFIG_USE_WML
	self->fWMLParserClass.fBase.fNotifyStartProc = slim_nil;
#endif
}

SLIM_API slim_bool
TBrowser_SetMetaExtractorNotifyProc(TBrowser *self, slim_int in_type,
									MetainfoPool_NotifyItemProc in_proc, slim_opaque in_userdata)
{
	TDataArena *arena;
	TMetaBLP_Extractor param_src;
	TMetaExtrNotifyProcEntry *proc_entry;
	slim_pix lp_pix, pix;

	SLIM_ASSERT(in_type >= 0 && in_type < 32);
	arena = &self->fDataArena;
	lp_pix = TBrowser_FindLocalParam(self, SLIM_METAPACK_LCPARAM_EXTRACTOR);
	if (lp_pix == slim_pix_nil) {
		TBRLocalParam_Init(&param_src.fBase, SLIM_METAPACK_LCPARAM_EXTRACTOR, slim_nil);
		lp_pix = TBrowser_AppendLocalParam(self, &param_src.fBase, sizeof(TMetaBLP_Extractor));
		if (lp_pix == slim_pix_nil)
			return slim_false;
	}
	pix = TDataArena_FirstChild(arena, lp_pix);
	while (pix) {
		proc_entry = TDataArena_LocateItem(arena, pix);
		if (proc_entry->fType == in_type) {
			proc_entry->fNotifyItemProc = in_proc;
			proc_entry->fNotifyItemAux = in_userdata;
			TDataArena_UnlocateItem(arena, pix);
			return slim_true;
		}
		TDataArena_UnlocateItem(arena, pix);
		pix = TDataArena_NextItem(arena, pix);
	}
	pix = TDataArena_NewItem(arena, sizeof(TMetaExtrNotifyProcEntry));
	if (pix == slim_pix_nil)
		return slim_false;
	proc_entry = TDataArena_LocateItem(arena, pix);
	proc_entry->fType = in_type;
	proc_entry->fNotifyItemProc = in_proc;
	proc_entry->fNotifyItemAux = in_userdata;
	TDataArena_UnlocateItem(arena, pix);
	TDataArena_ChainChildLast(arena, lp_pix, pix);
	return slim_true;
}

SLIM_API slim_bool
TBrowserWindow_SetMetaExtractor(TBrowserWindow *self, slim_int in_type, slim_bool in_enable)
{
	TDataArena *arena;
	TMetaWLP_Extractor param_src, *param;
	slim_pix lp_pix;

	SLIM_ASSERT(in_type >= 0 && in_type < 32);
	arena = &self->fApp->fDataArena;
	lp_pix = TBrowserWindow_FindLocalParam(self, SLIM_METAPACK_LCPARAM_EXTRACTOR);
	if (lp_pix == slim_pix_nil) {
		param_src.fTypeEnableMask = SLIM_FLAG_NONE;
		TBRLocalParam_Init(&param_src.fBase, SLIM_METAPACK_LCPARAM_EXTRACTOR, slim_nil);
		lp_pix = TBrowserWindow_AppendLocalParam(self, &param_src.fBase, sizeof(TMetaWLP_Extractor));
		if (lp_pix == slim_pix_nil)
			return slim_false;
	}
	param = TDataArena_LocateItem(arena, lp_pix);
	if (in_enable) {
		param->fTypeEnableMask |= (1 << in_type);
	} else {
		param->fTypeEnableMask &= ~(1 << in_type); 
	}
	TDataArena_UnlocateItem(arena, lp_pix);
	return slim_true;
}

void
TBrowserWindow_GetMetaExtrPref(TBrowserWindow *self, slim_int *out_enable_mask, slim_pix *out_global_pref_pix)
{
	TDataArena *arena;
	TMetaWLP_Extractor *param;
	slim_int enable_mask;
	slim_pix lp_pix;

	arena = &self->fApp->fDataArena;
	lp_pix = TBrowserWindow_FindLocalParam(self, SLIM_METAPACK_LCPARAM_EXTRACTOR);
	if (lp_pix == slim_pix_nil) {
		*out_enable_mask = SLIM_FLAG_NONE;
	} else {
		param = TDataArena_LocateItem(arena, lp_pix);
		enable_mask = param->fTypeEnableMask;
		TDataArena_UnlocateItem(arena, lp_pix);
		*out_enable_mask = enable_mask;
	}
	if (out_global_pref_pix)
		*out_global_pref_pix = TBrowser_FindLocalParam(self->fApp, SLIM_METAPACK_LCPARAM_EXTRACTOR);
}

SLIM_API slim_bool
TBrowserWindow_MetaExtractorIsEnabled(TBrowserWindow *self, slim_int in_type)
{
	slim_int enable_mask;

	SLIM_ASSERT(in_type >= 0 && in_type < 32);
	TBrowserWindow_GetMetaExtrPref(self, &enable_mask, slim_nil);
	return (enable_mask & (1 << in_type));
}

void
TBrowser_SetMetainfoEntryNotifyProc(TBrowser *self, slim_pix in_global_pref_pix, slim_int in_type,
									TNetDoc *in_netdoc, slim_pix in_entry_pix)
{
	TDataArena *arena = &self->fDataArena;
	TPageOutline *outline = &in_netdoc->fPageOutline;
	TBrowserPane *pane = in_netdoc->fNetDocChain->fPane;
	TMetaExtrNotifyProcEntry *proc_entry;
	TMetainfoEntry *entry;
	MetainfoPool_NotifyItemProc notifyproc = slim_nil;
	slim_opaque userdata = slim_nil;
	slim_pix pix;

	if (pane == slim_nil || in_global_pref_pix == slim_pix_nil)
		return;

	pix = TDataArena_FirstChild(arena, in_global_pref_pix);
	while (pix) {
		proc_entry = TDataArena_LocateItem(arena, pix);
		if (proc_entry->fType == in_type) {
			notifyproc = proc_entry->fNotifyItemProc;
			userdata = proc_entry->fNotifyItemAux;
			TDataArena_UnlocateItem(arena, pix);
			break;
		}
		TDataArena_UnlocateItem(arena, pix);
		pix = TDataArena_NextItem(arena, pix);
	}
	if (pix) {
		entry = TPageOutline_LocateItem(outline, in_entry_pix);
		entry->fNotifyItemProc = notifyproc;
		entry->fNotifier = (slim_opaque)pane;
		entry->fNotifyItemAux = userdata;
		TPageOutline_UnlocateItem(outline, in_entry_pix);
	}
}
