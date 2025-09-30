/*
	loom_dom_util.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/npglue.h>
#include <slim/www/loom_dom.h>
#include <slim/www/domevent.h>
#include <slim/private/basis/base.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/domevent.h>
#include <slim/private/www/dombind.h>
#include <slim/private/token/domev.h>
#include <slim/private/www/loom_dom_typedarrays.h>

#ifdef STB_PATCHES_ALLOW_CORS_REQUESTS
#include <slim/peer_securitypolicy.h>
#endif /* STB_PATCHES_ALLOW_CORS_REQUESTS */

#ifdef SLIM_CONFIG_USE_MEDIA 
#include <slim/www/miglue.h>
#endif /* SLIM_CONFIG_USE_MEDIA */

#ifdef SLIM_CONFIG_USE_HBBTV
#include <libwww/dom/slim_dom_ext_util.h>
#include <libwww/dom/slim_dom_ext_framework.h>

/* prevent a flood of DOM debug messages - enable if needed */
#ifdef SLIM_DP
#undef SLIM_DP
#endif
#define SLIM_DP(arg) ((void)0)

slim_bool OIPFChannelList_NewChannelInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);
slim_bool OIPFDRMControlInfoCollection_NewDRMControlInformationInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);
slim_bool OIPFDownloadCollection_NewDownloadInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);
slim_bool OIPFParentalRatingCollection_NewParentalRatingInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);
slim_bool OIPFParentalRatingSchemeCollection_NewParentalRatingSchemeInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);
slim_bool OIPFProgrammeCollection_NewProgrammeInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);
slim_bool OIPFAVComponentArray_NewAVComponentInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);

extern slim_int DOM822EventInfo_EventType(slim_int item_id);

#endif /* SLIM_CONFIG_USE_HBBTV */

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

static slim_bool
DOMUtil_ChainListItem(TDOMBind *in_bind, TDOMBindEntry *in_entry, TScriptEngine in_engine, TDOMObj in_obj)
{
	TDOMBindSimpleListEntry *list = &in_entry->fSimpleList;
	slim_pix item_pix;
	slim_bool result = slim_false;

	SLIM_ASSERT((in_entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST) ||
		(in_entry->fBase.fType == SLIM_DOM_BIND_TYPE_TAGNAME_LIST) ||
		(in_entry->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST));
	item_pix = TDOMBind_NewListItem(in_bind);
	if (item_pix != slim_pix_nil) {
		/* chain to list */
		TDOMBindListItem *item;
		list->fLength++;
		result = slim_true;

		item = TDOMBind_LocateListItem(in_bind, item_pix);
		item->fObj = in_obj;
		item->fNext = slim_pix_nil;
		item->fPrev = list->fLastItem;
		TDOMBind_UnlocateListItem(in_bind, item_pix);
		if (list->fLastItem) {
			TDOMBindListItem *last_item;
			last_item = TDOMBind_LocateListItem(in_bind, list->fLastItem);
			last_item->fNext = item_pix;
			TDOMBind_UnlocateListItem(in_bind, list->fLastItem);
		} else {
			list->fFirstItem = item_pix;
		}
		list->fLastItem = item_pix;
	} else {
		TScriptEngine_SetMemoryError(in_engine);
	}
	return result;
}

static void
DOMUtil_RemoveListItem(TDOMBind *in_bind, TDOMBindSimpleListEntry *inout_list, slim_pix in_item_pix, slim_pix in_prev_pix)
{
	slim_pix next_pix;
	TDOMBindListItem *item, *prev_item, *next_item;

	SLIM_ASSERT((inout_list->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST) ||
		(inout_list->fBase.fType == SLIM_DOM_BIND_TYPE_TAGNAME_LIST) ||
		(inout_list->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST));

	item = TDOMBind_LocateListItem(in_bind, in_item_pix);
	next_pix = item->fNext;
	SLIM_ASSERT(item->fPrev == in_prev_pix);
	TDOMBind_UnlocateListItem(in_bind, in_item_pix);

	if (next_pix != slim_pix_nil) {
		next_item = TDOMBind_LocateListItem(in_bind, next_pix);
		next_item->fPrev = in_prev_pix;
		TDOMBind_UnlocateListItem(in_bind, next_pix);
	}

	if (in_prev_pix) {
		prev_item = TDOMBind_LocateListItem(in_bind, in_prev_pix);
		prev_item->fNext = next_pix;
		TDOMBind_UnlocateListItem(in_bind, in_prev_pix);
	} else {
		inout_list->fFirstItem = next_pix;
	}
	if (inout_list->fLastItem == in_item_pix)
		inout_list->fLastItem = in_prev_pix;
	inout_list->fLength--;
	TDOMBind_RemoveListItem(in_bind, in_item_pix);
}

static slim_pix
DOMUtil_TraverseForm(TNetDoc *in_netdoc, TScriptEngine in_engine,
					 slim_int in_mode, TPageOutlineTraverse *inout_trav,
					 slim_pix in_start_pix, slim_pix in_stop_pix, slim_int in_stop_dir,
					 slim_char *in_attr_str, slim_char *in_name_str)
{
	slim_pix result_pix = slim_pix_nil;
	slim_bool found = slim_false;
	slim_pix current_pix, sub_root_pix;
	slim_int current_dir, tkid;
	TOutlineItem *item;
	slim_char *str;
	slim_int len, off;
	TPageOutline *outline = TNetDoc_PageOutline(in_netdoc);

	if (inout_trav->fPix == slim_pix_nil)
		return slim_pix_nil;
	sub_root_pix = TPageOutline_TraverseRootPix(outline, in_start_pix);
	/* do not skip the first pix, other wise skip pix (because pix entry is checked by previous call) */
	while (!result_pix) {
		if (TPageOutlineTraverse_Visited(inout_trav, in_stop_pix, in_stop_dir))
			break;
		if (TPageOutlineTraverse_Visited(inout_trav, sub_root_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(inout_trav, outline, &current_pix, &current_dir);
		if (current_dir == SLIM_DOWN) {
			item = TPageOutline_LocateItem(outline, current_pix);
			if (TPageOutline_IsDOMReadableItem(outline, item)) {
				tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
				switch(tkid) {
				case SLIM_TKID_HTEL_img:
				case SLIM_TKID_HTEL_input:
				case SLIM_TKID_HTEL_select:
				case SLIM_TKID_HTEL_button:
				case SLIM_TKID_HTEL_textarea:
				case SLIM_TKID_HTEL_output:
					if (in_mode == SLIM_DOM_TRAVERSE_MODE_FORM_IMAGE && tkid != SLIM_TKID_HTEL_img)
						break;
					if (in_mode == SLIM_DOM_TRAVERSE_MODE_INPUT && tkid == SLIM_TKID_HTEL_img)
						break;
					/* assume same alignment */
					if (in_name_str) {
						off = 0;
						len = 0;
						if (TPageOutline_FindElemSpecialAttr(outline, current_pix,
							SLIM_MLAT_FLAG_NAME, slim_nil, &off, &len, slim_nil, slim_nil)) {
							str = TPageOutline_LocateContentString(outline, off);
							found = slim_ss_streq_cs(str, len, in_name_str);
							TPageOutline_UnlocateContentString(outline);
						}
						if (!found && TPageOutline_FindElemSpecialAttr(outline, current_pix,
							SLIM_MLAT_FLAG_ID, slim_nil, &off, &len, slim_nil, slim_nil)) {
							str = TPageOutline_LocateContentString(outline, off);
							found = slim_ss_streq_cs(str, len, in_name_str);
							TPageOutline_UnlocateContentString(outline);
						}
					} else {
						/* wild card, all inputs */
						found = slim_true;
					}
					break;
				case SLIM_TKID_HTEL__end_form:
					/* end of form, finish traverse */
					inout_trav->fPix = slim_pix_nil;
					TPageOutline_UnlocateItem(outline, current_pix);
					return slim_pix_nil;
				}
			}
			TPageOutline_UnlocateItem(outline, current_pix);
			if (found)
				result_pix = current_pix;
		}
	}
	return result_pix;
}

static slim_pix
DOMUtil_TraverseRowsCells(TNetDoc *in_netdoc, TScriptEngine in_engine,
					 slim_int in_mode, TPageOutlineTraverse *inout_trav,
					 slim_pix in_start_pix, slim_pix in_stop_pix, slim_int in_stop_dir)
{
	slim_pix result_pix = slim_pix_nil;
	slim_pix current_pix;
	slim_int current_dir, tkid, cmp;
	TOutlineItem *item;
	TPageOutline *outline = TNetDoc_PageOutline(in_netdoc);
	slim_bool dom_readable;

	while (!result_pix) {
		if (TPageOutlineTraverse_Visited(inout_trav, in_stop_pix, in_stop_dir))
			break;
		if (TPageOutlineTraverse_Visited(inout_trav, in_start_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(inout_trav, outline, &current_pix, &current_dir);
		item = TPageOutline_LocateItem(outline, current_pix);
		tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
		dom_readable = TPageOutline_IsDOMReadableItem(outline, item);
		TPageOutline_UnlocateItem(outline, current_pix);
		if (current_dir == SLIM_DOWN) {
			if (dom_readable) {
				switch(tkid) {
				case SLIM_TKID_HTEL_tr:
					if (in_mode == SLIM_DOM_TRAVERSE_MODE_ROWS) {
						TPageOutlineTraverse_SkipDescendants(inout_trav);
						result_pix = current_pix;
					}
					break;
				case SLIM_TKID_HTEL_td:
				case SLIM_TKID_HTEL_th:
					if (in_mode == SLIM_DOM_TRAVERSE_MODE_CELLS) {
						TPageOutlineTraverse_SkipDescendants(inout_trav);
						result_pix = current_pix;
					}
					break;
				}
			}
		} else {
			switch(tkid) {
			case SLIM_TKID_HTEL_tr:
				if (in_mode == SLIM_DOM_TRAVERSE_MODE_ROWS) {
					cmp = TPageOutline_NodeCmp(outline, in_stop_pix, in_stop_dir, current_pix, current_dir);
					if (cmp == SLIM_NODE_CMP_PRECEDING) {
						/* retry same pix */
						inout_trav->fVisited = 0;
						return slim_pix_nil;
					}
				}
				break;
			case SLIM_TKID_HTEL_td:
			case SLIM_TKID_HTEL_th:
				if (in_mode == SLIM_DOM_TRAVERSE_MODE_CELLS) {
					cmp = TPageOutline_NodeCmp(outline, in_stop_pix, in_stop_dir, current_pix, current_dir);
					if (cmp == SLIM_NODE_CMP_PRECEDING) {
						/* retry same pix */
						inout_trav->fVisited = 0;
						return slim_pix_nil;
					}
				}
				break;
			}
		}
	}
	return result_pix;
}

static slim_pix
DOMUtil_TraverseDocumentProperty(TNetDoc *in_netdoc, TScriptEngine in_engine,
					 slim_int in_mode, TPageOutlineTraverse *inout_trav, TDOMBindEntry *inout_entry,
					 slim_pix in_start_pix, slim_pix in_stop_pix, slim_int in_stop_dir,
					 slim_char *in_attr_str, slim_int in_attr_len, slim_char *in_name_str, slim_int in_name_len)
{
	slim_pix result_pix = slim_pix_nil;
	slim_bool found = slim_false;
	slim_pix current_pix;
	slim_int current_dir, tkid;
	TOutlineItem *item;
	slim_char *str;
	slim_int len, off, name_len;
	TPageOutline *outline = TNetDoc_PageOutline(in_netdoc);

	SLIM_ASSERT(in_mode == SLIM_DOM_TRAVERSE_MODE_DOCPROP);
	SLIM_ASSERT(in_attr_str == slim_nil); /* not used */

	if (inout_trav->fPix == slim_pix_nil)
		return slim_pix_nil;
	if (inout_entry == slim_nil) {
		SLIM_ASSERT(slim_false);
		return slim_pix_nil;
	}
	SLIM_ASSERT(inout_entry->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST);
	name_len = in_name_str ? in_name_len : 0;
	while (!result_pix) {
		if (TPageOutlineTraverse_Visited(inout_trav, in_stop_pix, in_stop_dir))
			break;
		if (TPageOutlineTraverse_Visited(inout_trav, in_start_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(inout_trav, outline, &current_pix, &current_dir);
		if (current_dir == SLIM_DOWN) {
			item = TPageOutline_LocateItem(outline, current_pix);
			if (TPageOutline_IsDOMReadableItem(outline, item)) {
				tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
				switch(tkid) {
				case SLIM_TKID_HTEL_applet:
				case SLIM_TKID_HTEL_embed:
				case SLIM_TKID_HTEL_img:
				case SLIM_TKID_HTEL_object:
					if (inout_entry->fComplexList.fFoundOutlinePixById == slim_pix_nil) {
						if (in_name_str) {
							off = 0;
							len = 0;
							if (TPageOutline_FindElemSpecialAttr(outline, current_pix,
								SLIM_MLAT_FLAG_ID, slim_nil, &off, &len, slim_nil, slim_nil)) {
								str = TPageOutline_LocateContentString(outline, off);
								found = slim_ss_streq_ss(str, len, in_name_str, name_len);
								TPageOutline_UnlocateContentString(outline);
							}
						} else {
							/* wild card, all applets, embeds, imgs, objects */
							found = slim_true;
						}
						if (found) {
							inout_entry->fComplexList.fFoundOutlinePixById = current_pix;
							found = slim_false;
						}
					}
					/* fall through */
				case SLIM_TKID_HTEL_form:
				case SLIM_TKID_HTEL_iframe: /* IE compatibility */
					if (in_name_str) {
						off = 0;
						len = 0;
						if (TPageOutline_FindElemSpecialAttr(outline, current_pix,
							SLIM_MLAT_FLAG_NAME, slim_nil, &off, &len, slim_nil, slim_nil)) {
							str = TPageOutline_LocateContentString(outline, off);
							found = slim_ss_streq_ss(str, len, in_name_str, name_len);
							TPageOutline_UnlocateContentString(outline);
						}
					} else {
						/* wild card, all applets, embeds, forms, imgs, objects, iframes */
						found = slim_true;
					}
					break;
				}
			}
			TPageOutline_UnlocateItem(outline, current_pix);
			if (found)
				result_pix = current_pix;
		}
	}
	return result_pix;
}

static slim_bool
DOMUtil_FindElementFromClassedElementList(TPageOutline *in_outline, slim_pix in_element_pix, slim_char *in_name_str, slim_int in_name_len)
{
	slim_split_ss classes_ss[2];
	slim_bool case_insensitive, found;
	slim_pix list_pix, info_pix;

	case_insensitive = (in_outline->fFlag & SLIM_OUTLINE_HTMLQUIRKSMODE);
	classes_ss[0].s = in_name_str;
	classes_ss[0].len = in_name_len;
	slim_ss_zapwhite(&classes_ss[0].s, &classes_ss[0].len);
	found = slim_true;
	while (slim_spltoken_delim_ctype(classes_ss, SLIM_CLIB_CTYPE_SPACE)) {
		info_pix = slim_pix_nil;
		if (case_insensitive)
			list_pix = TPageOutline_FindClassedElemCIListBySS(in_outline, &classes_ss[1]);
		else
			list_pix = TPageOutline_FindClassedElemCSListBySS(in_outline, &classes_ss[1]);

		if (list_pix != slim_pix_nil)
			info_pix = TPageOutline_FindGroupedElemInfo2(in_outline, list_pix, !case_insensitive, slim_pix_nil,
				in_element_pix, 0, SLIM_OLGREL_FIND_SELF, SLIM_OLGREL_SRC_CLASS, SLIM_FLAG_NONE, slim_nil);

		if (info_pix == slim_pix_nil) {
			found = slim_false;
			break;
		}
	}

	return found;
}

static slim_bool
DOMUtil_FindElementFromClassNameAttr(TPageOutline *in_outline, slim_pix in_element_pix, slim_char *in_name_str, slim_int in_name_len)
{
	slim_split_ss classes_ss[2], attr_ss[2];
	slim_char *str;
	slim_int off, len;
	slim_bool case_insensitive, found, one_class_found;

	case_insensitive = (in_outline->fFlag & SLIM_OUTLINE_HTMLQUIRKSMODE);
	classes_ss[0].s = in_name_str;
	classes_ss[0].len = in_name_len;
	slim_ss_zapwhite(&classes_ss[0].s, &classes_ss[0].len);

	if (TPageOutline_FindElemSpecialAttr(in_outline, in_element_pix,
		SLIM_MLAT_FLAG_CLASS, slim_nil, &off, &len, slim_nil, slim_nil)) {
		str = TPageOutline_LocateContentString(in_outline, off);
		found = slim_true;
		while (found && slim_spltoken_delim_ctype(classes_ss, SLIM_CLIB_CTYPE_SPACE)) {
			one_class_found = slim_false;
			attr_ss[0].s = str;
			attr_ss[0].len = len;
			slim_ss_zapwhite(&attr_ss[0].s, &attr_ss[0].len);
			while (slim_spltoken_delim_ctype(attr_ss, SLIM_CLIB_CTYPE_SPACE)) {
				if (case_insensitive) {
					if (slim_ss_istreq_ss(classes_ss[1].s, classes_ss[1].len, attr_ss[1].s, attr_ss[1].len)) {
						one_class_found = slim_true;
						break;
					}
				} else {
					if (slim_ss_streq_ss(classes_ss[1].s, classes_ss[1].len, attr_ss[1].s, attr_ss[1].len)) {
						one_class_found = slim_true;
						break;
					}
				}
			}
			if (one_class_found == slim_false) {
				found = slim_false;
				break;
			}
		}
		TPageOutline_UnlocateContentString(in_outline);
		return found;
	}

	return slim_false;
}

static slim_pix
DOMUtil_TraverseTreeFromHere(TNetDoc *in_netdoc, TScriptEngine in_engine,
							 slim_int in_mode, TPageOutlineTraverse *inout_trav, TDOMBindEntry *inout_entry,
							 slim_pix in_start_pix, slim_pix in_stop_pix, slim_int in_stop_dir,
							 slim_char *in_attr_str, slim_int in_attr_len, slim_char *in_name_str, slim_int in_name_len)
{
	slim_pix result_pix = slim_pix_nil;
	slim_pix current_pix;
	slim_int type, tkid, current_dir, off, len, local_name_len, uri_len;
	slim_char *local_name_s, *uri_s;
	TPageOutline *outline;
	TOutlineItem *item;
	TFixedString uri;
	slim_bool dom_readable, html_readable;
	slim_bool found;

	SLIM_ASSERT((in_mode == SLIM_DOM_TRAVERSE_MODE_ATTR) ||
				(in_mode == SLIM_DOM_TRAVERSE_MODE_TAG) ||
				(in_mode == SLIM_DOM_TRAVERSE_MODE_CHILD) ||
				(in_mode == SLIM_DOM_TRAVERSE_MODE_INPUT) ||
				(in_mode == SLIM_DOM_TRAVERSE_MODE_FORM_IMAGE) ||
				(in_mode == SLIM_DOM_TRAVERSE_MODE_ELEMENT_CHILDREN) ||
				(in_mode == SLIM_DOM_TRAVERSE_MODE_ROWS) ||
				(in_mode == SLIM_DOM_TRAVERSE_MODE_CELLS) ||
				(in_mode == SLIM_DOM_TRAVERSE_MODE_TAGNAME) ||
				(in_mode == SLIM_DOM_TRAVERSE_MODE_DOCPROP));
	outline = TNetDoc_PageOutline(in_netdoc);

	/* if invalid tarverse info, because of Document abort */
	if (inout_trav->fPix == slim_pix_nil)
		return slim_pix_nil;

	switch(in_mode) {
	case SLIM_DOM_TRAVERSE_MODE_CHILD:
		if (in_start_pix == inout_trav->fPix) {
			result_pix = TPageOutline_FirstChild(outline, in_start_pix);
		} else {
			result_pix = TPageOutline_NextItem(outline, inout_trav->fPix);
		}
		while(result_pix != slim_pix_nil) {
			item = TPageOutline_LocateItem(outline, result_pix);
			dom_readable = TPageOutline_IsDOMReadableItem(outline, item);
			tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
			TPageOutline_UnlocateItem(outline, result_pix);
			if (dom_readable && tkid != SLIM_TKID_HTEL__end_form)
				break;
			result_pix = TPageOutline_NextItem(outline, result_pix);
		}
		if (result_pix != slim_pix_nil)
			inout_trav->fPix = result_pix;
		return result_pix;
	case SLIM_DOM_TRAVERSE_MODE_ELEMENT_CHILDREN:
		if (in_start_pix == inout_trav->fPix) {
			result_pix = TPageOutline_FirstChild(outline, in_start_pix);
		} else {
			result_pix = TPageOutline_NextItem(outline, inout_trav->fPix);
		}
		while(result_pix != slim_pix_nil) {
			item = TPageOutline_LocateItem(outline, result_pix);
			dom_readable = TPageOutline_IsDOMReadableItem(outline, item);
			type = item->uObject.fType->fID;
			tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
			TPageOutline_UnlocateItem(outline, result_pix);
			if (dom_readable && type == SLIM_OUTLINE_TYPEID_ELEMENT && tkid != SLIM_TKID_HTEL__end_form)
				break;
			result_pix = TPageOutline_NextItem(outline, result_pix);
		}
		if (result_pix != slim_pix_nil)
			inout_trav->fPix = result_pix;
		return result_pix;
	case SLIM_DOM_TRAVERSE_MODE_INPUT:
	case SLIM_DOM_TRAVERSE_MODE_FORM_IMAGE:
		return DOMUtil_TraverseForm(in_netdoc, in_engine, in_mode, inout_trav,
			in_start_pix, in_stop_pix, in_stop_dir, in_attr_str, in_name_str);
	case SLIM_DOM_TRAVERSE_MODE_ROWS:
	case SLIM_DOM_TRAVERSE_MODE_CELLS:
		return DOMUtil_TraverseRowsCells(in_netdoc, in_engine, in_mode, inout_trav,
			in_start_pix, in_stop_pix, in_stop_dir);
	case SLIM_DOM_TRAVERSE_MODE_TAGNAME:
		if (in_attr_str == slim_nil) {
			if (in_name_str == slim_nil) {
				while (result_pix == slim_pix_nil) {
					if (TPageOutlineTraverse_Visited(inout_trav, in_stop_pix, in_stop_dir))
						break;
					if (TPageOutlineTraverse_Visited(inout_trav, in_start_pix, SLIM_UP))
						break;
					TPageOutlineTraverse_Next(inout_trav, outline, &current_pix, &current_dir);
					if (current_dir == SLIM_DOWN) {
						item = TPageOutline_LocateItem(outline, current_pix);
						if (TPageOutline_IsDOMReadableItem(outline, item) && TOutlineItem_IsElement(item)){
							if (TOutlineItem_GetHTMLElementInfo(item)->fBase.fID != SLIM_TKID_HTEL__end_form) {
								if (current_pix != in_start_pix) {
									result_pix = current_pix;
								}
							}
						}
						TPageOutline_UnlocateItem(outline, current_pix);
					}
				}
			} else {
				local_name_s = in_name_str;
				local_name_len = in_name_len;
				while (result_pix == slim_pix_nil) {
					if (TPageOutlineTraverse_Visited(inout_trav, in_stop_pix, in_stop_dir))
						break;
					if (TPageOutlineTraverse_Visited(inout_trav, in_start_pix, SLIM_UP))
						break;
					TPageOutlineTraverse_Next(inout_trav, outline, &current_pix, &current_dir);
					if (current_dir == SLIM_DOWN) {
						item = TPageOutline_LocateItem(outline, current_pix);
						if (TPageOutline_IsDOMReadableItem(outline, item) && TOutlineItem_IsElement(item)){
							if (TOutlineItem_GetHTMLElementInfo(item)->fBase.fID != SLIM_TKID_HTEL__end_form) {
								/* check localName */
								found = TOutlineNameID_MatchByX(&item->uElement.fNameID, local_name_s, local_name_len, SLIM_xxML_ANON, slim_true);
								if (found && (current_pix != in_start_pix)) {
									result_pix = current_pix;
								}
							}
						}
						TPageOutline_UnlocateItem(outline, current_pix);
					}
				}
			}
		} else {
			uri_s = in_attr_str;
			uri_len = in_attr_len;
			if (in_name_str == slim_nil) {
				while (result_pix == slim_pix_nil) {
					if (TPageOutlineTraverse_Visited(inout_trav, in_stop_pix, in_stop_dir))
						break;
					if (TPageOutlineTraverse_Visited(inout_trav, in_start_pix, SLIM_UP))
						break;
					TPageOutlineTraverse_Next(inout_trav, outline, &current_pix, &current_dir);
					if (current_dir == SLIM_DOWN) {
						item = TPageOutline_LocateItem(outline, current_pix);
						if (TPageOutline_IsDOMReadableItem(outline, item) && TOutlineItem_IsElement(item)) {
							if (TOutlineItem_GetHTMLElementInfo(item)->fBase.fID != SLIM_TKID_HTEL__end_form) {
								/* check namespaceURI */
								TPageOutline_ElementURIAndPrefix(outline, current_pix, &uri, slim_nil);
								if (uri) {
									found = TFixedString_EqualSS(uri, uri_s, uri_len);
								} else {
									found = (uri_len == 0); /* ok? */
								}
								if (found) {
									if (current_pix != in_start_pix) {
										result_pix = current_pix;
									}
								}
							}
						}
						TPageOutline_UnlocateItem(outline, current_pix);
					}
				}
			} else {
				local_name_s = in_name_str;
				local_name_len = in_name_len;
				while (result_pix == slim_pix_nil) {
					if (TPageOutlineTraverse_Visited(inout_trav, in_stop_pix, in_stop_dir))
						break;
					if (TPageOutlineTraverse_Visited(inout_trav, in_start_pix, SLIM_UP))
						break;
					TPageOutlineTraverse_Next(inout_trav, outline, &current_pix, &current_dir);
					if (current_dir == SLIM_DOWN) {
						item = TPageOutline_LocateItem(outline, current_pix);
						if (TPageOutline_IsDOMReadableItem(outline, item) && TOutlineItem_IsElement(item)) {
							if (TOutlineItem_GetHTMLElementInfo(item)->fBase.fID != SLIM_TKID_HTEL__end_form) {
								/* check namespaceURI */
								TPageOutline_ElementURIAndPrefix(outline, current_pix, &uri, slim_nil);
								if (uri) {
									found = TFixedString_EqualSS(uri, uri_s, uri_len);
								} else {
									found = (uri_len == 0); /* ok? */
								}
								if (found) {
									/* check localName */
									found = TOutlineNameID_MatchByX(&item->uElement.fNameID, local_name_s, local_name_len, SLIM_xxML_ANON, slim_true);
									if (found && (current_pix != in_start_pix)) {
										result_pix = current_pix;
									}
								}
							}
						}
						TPageOutline_UnlocateItem(outline, current_pix);
					}
				}
			}
		}
		return result_pix;
	case SLIM_DOM_TRAVERSE_MODE_DOCPROP:
		return DOMUtil_TraverseDocumentProperty(in_netdoc, in_engine, in_mode, inout_trav, inout_entry,
			in_start_pix, in_stop_pix, in_stop_dir, in_attr_str, in_attr_len, in_name_str, in_name_len);
	}

	SLIM_ASSERT((in_mode == SLIM_DOM_TRAVERSE_MODE_ATTR) ||
				(in_mode == SLIM_DOM_TRAVERSE_MODE_TAG));

	/* do not skip the first pix, other wise skip pix (because pix entry is checked by previous call) */
	while (result_pix == slim_pix_nil) {
		if (TPageOutlineTraverse_Visited(inout_trav, in_stop_pix, in_stop_dir))
			break;
		if (TPageOutlineTraverse_Visited(inout_trav, in_start_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(inout_trav, outline, &current_pix, &current_dir);
		if (current_dir == SLIM_DOWN) {
			found = slim_false;

			if (in_mode == SLIM_DOM_TRAVERSE_MODE_TAG) {
				/* TAG */
				item = TPageOutline_LocateItem(outline, current_pix);
				if (TPageOutline_IsDOMReadableItem(outline, item) &&
					TOutlineItem_IsHTMLElement(item)){
					THTMLElementInfo *info = TOutlineItem_GetHTMLElementInfo(item);
					if (info->fBase.fID != SLIM_TKID_HTEL__end_form) {
						if (SLIM_TOKEN_DOM1A_links == (TDOM1AttrInfo*)in_name_str) {
							/* special case links includes all A and AREA */
							/* (DOM2) 1.5. Objects related to HTML documents
								links of type HTMLCollection, readonly
							   A collection of all AREA elements and anchor (A) elements
							in a document with a value for the href attribute. */
							if ((info == SLIM_TOKEN_HTEL_a) || (info == SLIM_TOKEN_HTEL_area)) {
								found = TPageOutline_FindHTMLElementAttributeByTKID(outline, current_pix, SLIM_TKID_HTAT_href, &off, slim_nil) && off >= 0;
							}
						} else if (SLIM_TOKEN_DOM1A_anchors == (TDOM1AttrInfo*)in_name_str) {
							/* special case anchors includes all A */
							/* (DOM2) 1.5. Objects related to HTML documents
								anchors of type HTMLCollection, readonly
								A collection of all the anchor (A) elements in a document 
								with a value for the name attribute. */
							if (info == SLIM_TOKEN_HTEL_a) {
								found = TPageOutline_FindHTMLElementAttributeByTKID(outline, current_pix, SLIM_TKID_HTAT_name, &off, slim_nil) && off >= 0;
							}
						} else if (SLIM_TOKEN_DOM1A_applets == (TDOM1AttrInfo*)in_name_str) {
							/* special case IE, Opera treat object as applet in "objects" list */					
							found = ((info == SLIM_TOKEN_HTEL_applet) ||
									 (info == SLIM_TOKEN_HTEL_object));
						} else {
							found = ((HTMLElementInfo_GetItemName(info->fBase.fID) == in_attr_str) ||
									 (in_attr_str == slim_nil/* wild card */)) && (current_pix != in_start_pix);
						}
					}
				}
				TPageOutline_UnlocateItem(outline, current_pix);
			} else {
				SLIM_ASSERT(in_mode == SLIM_DOM_TRAVERSE_MODE_ATTR);
				SLIM_ASSERT((in_attr_str == (slim_char *)DOM1MethodInfo_GetItemName(SLIM_TKID_DOM1M_getElementsByName)) ||
							(in_attr_str == (slim_char *)DOM1MethodInfo_GetItemName(SLIM_TKID_DOM1M_getElementsByClassName)));
				/* for getElementsByName, getElementsByClassName */
				item = TPageOutline_LocateItem(outline, current_pix);
				html_readable = TPageOutline_IsDOMReadableItem(outline, item) && TOutlineItem_IsHTMLElement(item);
				TPageOutline_UnlocateItem(outline, current_pix);
				if (html_readable) {
					if (in_attr_str == (slim_char *)DOM1MethodInfo_GetItemName(SLIM_TKID_DOM1M_getElementsByName)) {
						/* for getElementsByName */
						slim_char *str;
						if (TPageOutline_FindElemSpecialAttr(outline, current_pix,
							SLIM_MLAT_FLAG_NAME, slim_nil, &off, &len, slim_nil, slim_nil)) {
							str = TPageOutline_LocateContentString(outline, off);
							found = slim_ss_streq_ss(str, len, in_name_str, in_name_len);
							TPageOutline_UnlocateContentString(outline);
						}
					} else {
						/* for getElementsByClassName */
						SLIM_ASSERT(in_attr_str == (slim_char *)DOM1MethodInfo_GetItemName(SLIM_TKID_DOM1M_getElementsByClassName));
						/*
						 * CAUTION:
						 * 1. If current_pix == in_start_pix, skip
						 * 2. If in_name_len <= 0, skip
						 */
						if (current_pix != in_start_pix && in_name_len > 0) {
							if (TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), current_pix)) {
								found = DOMUtil_FindElementFromClassedElementList(outline, current_pix, in_name_str, in_name_len);
							} else {
								found = DOMUtil_FindElementFromClassNameAttr(outline, current_pix, in_name_str, in_name_len);
							}
						}
					}
				}
			}
			if (found)
				result_pix = current_pix;
		}
	}
	return result_pix;
}

static slim_int
DOMUtil_UpdateNodeList(TDOMBind *in_bind, TDOMBindEntry *in_entry, TScriptEngine in_engine, slim_int in_nth)
{
	slim_pix window_pix, start_pix, stop_pix, result_pix = slim_pix_nil;
	slim_int stop_dir, err, len1 = 0, len2 = 0;
	slim_char *arg1 = slim_nil, *arg2 = slim_nil;
	TDOMBindSimpleListEntry *list = &in_entry->fSimpleList;
	TDOMBindComplexListEntry *complex_list = &in_entry->fComplexList;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TNetDoc *netdoc;
	TPageOutline *outline;
	
	SLIM_DP(("DOMUtil_UpdateNodeList"));

	SLIM_ASSERT((in_entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST) ||
		(in_entry->fBase.fType == SLIM_DOM_BIND_TYPE_TAGNAME_LIST) ||
		(in_entry->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST));

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, list->fParent);
	if (!TDOMObj_GetNetDocPix(engine_class, list->fParent, &netdoc, &start_pix)) {
		return SLIM_E_OK;
	}
	outline = TNetDoc_PageOutline(netdoc);
	TPageOutline_Readable(outline, &stop_pix, &stop_dir);
	if (TPageOutlineTraverse_Visited(&list->fTrav, stop_pix, stop_dir)) {
		return SLIM_E_OK;
	}
	if (TNetDoc_IsWaitForMutation(netdoc, start_pix)) {
		TScriptEngine_WouldBlock(in_engine);
		return SLIM_E_WOULDBLOCK;
	}

	/* find mode */
	if (list->fMode == SLIM_DOM_TRAVERSE_MODE_ATTR) {
		SLIM_ASSERT((complex_list->fToken == &SLIM_TOKEN_DOM1M_getElementsByName->fBase) ||
					(complex_list->fToken == &SLIM_TOKEN_DOM1M_getElementsByClassName->fBase));
		/* CAUTION: Put token name(sii_wchar *) as an identifier */
		if (complex_list->fToken == &SLIM_TOKEN_DOM1M_getElementsByName->fBase) {
			arg1 = (slim_char *)DOM1MethodInfo_GetItemName(SLIM_TKID_DOM1M_getElementsByName);
			len1 = DOM1MethodInfo_GetItemNameLen(SLIM_TKID_DOM1M_getElementsByName);
		} else {
			SLIM_ASSERT(complex_list->fToken == &SLIM_TOKEN_DOM1M_getElementsByClassName->fBase);
			arg1 = (slim_char *)DOM1MethodInfo_GetItemName(SLIM_TKID_DOM1M_getElementsByClassName);
			len1 = DOM1MethodInfo_GetItemNameLen(SLIM_TKID_DOM1M_getElementsByClassName);
		}
		arg2 = TFixedString_Lock(in_entry->fComplexList.fArg);
		len2 = TFixedString_Length(in_entry->fComplexList.fArg);
	} else if (list->fMode == SLIM_DOM_TRAVERSE_MODE_DOCPROP) {
		arg1 = slim_nil;
		arg2 = TFixedString_Lock(in_entry->fComplexList.fArg);
		len1 = 0;
		len2 = TFixedString_Length(in_entry->fComplexList.fArg);
	} else if (list->fMode == SLIM_DOM_TRAVERSE_MODE_INPUT ||
			   list->fMode == SLIM_DOM_TRAVERSE_MODE_FORM_IMAGE) {
		if (in_entry->fComplexList.fArg) {
			arg2 = TFixedString_Lock(in_entry->fComplexList.fArg);
			len2 = TFixedString_Length(in_entry->fComplexList.fArg);
		} else {
			arg2 = slim_nil;
			len2 = 0;
		}
	} else if (list->fMode == SLIM_DOM_TRAVERSE_MODE_TAG) {
		arg1 = (slim_char *)list->fHTMLElemName;
		arg2 = (slim_char *)list->fToken;
		len1 = arg1 ? slim_strlen(arg1) : 0;
		len2 = arg2 ? slim_strlen(arg2) : 0;
	} else if (list->fMode == SLIM_DOM_TRAVERSE_MODE_TAGNAME) {
		if (in_entry->fTagNameList.fNamespaceURI) {
			arg1 = TFixedString_Lock(in_entry->fTagNameList.fNamespaceURI);
			len1 = TFixedString_Length(in_entry->fTagNameList.fNamespaceURI);
		} else {
			arg1 = slim_nil;
			len1 = 0;
		}
		if (in_entry->fTagNameList.fLocalName) {
			arg2 = TFixedString_Lock(in_entry->fTagNameList.fLocalName);
			len2 = TFixedString_Length(in_entry->fTagNameList.fLocalName);
		} else {
			arg2 = slim_nil;
			len2 = 0;
		}
	}

	err = SLIM_E_OK;
	/* find list tail */
	do {
		if (in_nth >= 0 && in_entry->fSimpleList.fLength > in_nth)
			break;
		result_pix = DOMUtil_TraverseTreeFromHere(netdoc, in_engine, list->fMode, &list->fTrav, in_entry,
												  start_pix, stop_pix, stop_dir, arg1, len1, arg2, len2);
		if (result_pix) {
			/* add new node */
			TDOMObj obj = DOMBind_CreateNodeObj(bind_class, in_engine, window_pix, result_pix,
												 SLIM_DOM_READWRITE, -1 /* auto supply */, slim_nil);
			if (obj) {
				/* create and chain list item, if fails it will release obj and set memory error */
				DOMUtil_ChainListItem(in_bind, in_entry, in_engine, obj);
			}
			else if (in_engine->fThreadFlag & JSTHREAD_FLAG_WOULDBLOCK) {
				/* in case the wouldblock flag is set, the object is created later */
#ifdef STB_PATCHES_233_TIMING_PLUGIN_JS
				/* important: re-initialize traverse list for next retry cycle */
				TPageOutlineTraverse_Initialize(&list->fTrav, start_pix, SLIM_DOWN);
				err = SLIM_E_WOULDBLOCK;
#endif /* STB_PATCHES_233_TIMING_PLUGIN_JS */
				break;
			}
			else {
				TScriptEngine_SetMemoryError(in_engine);
				err = SLIM_E_NOMEM;
				break;
			}
		}
	} while (result_pix);
	
	if (list->fMode == SLIM_DOM_TRAVERSE_MODE_ATTR ||
		list->fMode == SLIM_DOM_TRAVERSE_MODE_DOCPROP) {
		TFixedString_Unlock(in_entry->fComplexList.fArg);
	} else if (list->fMode == SLIM_DOM_TRAVERSE_MODE_INPUT ||
			   list->fMode == SLIM_DOM_TRAVERSE_MODE_FORM_IMAGE) {
		if (in_entry->fComplexList.fArg)
			TFixedString_Unlock(in_entry->fComplexList.fArg);
	} else if (list->fMode == SLIM_DOM_TRAVERSE_MODE_TAGNAME) {
		if (in_entry->fTagNameList.fNamespaceURI)
			TFixedString_Unlock(in_entry->fTagNameList.fNamespaceURI);
		if (in_entry->fTagNameList.fLocalName)
			TFixedString_Unlock(in_entry->fTagNameList.fLocalName);
	}
	return err;
}

static slim_int
DOMUtil_UpdateAttrNodeMap(TDOMBind *in_bind, TScriptEngine in_engine, TDOMBindSimpleListEntry *in_entry)
{
	slim_pix window_pix, tree_pix;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TOutlineItem *item;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_int err = SLIM_E_OK;
	SLIM_ASSERT(in_entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	SLIM_ASSERT(in_entry->fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes);
	
	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_entry->fParent);
	if (!TDOMObj_GetNetDocPix(engine_class, in_entry->fParent, &netdoc, &tree_pix))
		return SLIM_E_OK;
	/* create attr node items */
	if (in_entry->fTrav.fDirection == SLIM_DOWN) {
		outline = TNetDoc_PageOutline(netdoc);
		item = TPageOutline_LockItem(outline, tree_pix);
		/* make attribute list, if attribte string is specified */
		if(TOutlineItem_IsElement(item)){
			TOutlineAttributesReader reader;
			TOutlineNameID *nameid;
			TFixedString uri, prefix;
			slim_split_ss uri_ss, prefix_ss, localname_ss, value_ss;
			TOutlineAttributesReader_Start(&reader, outline, item->uElement.fAttrPix);
			while(TOutlineAttributesReader_Next(&reader, &nameid, &value_ss.s, &value_ss.len)){
				TDOMObj obj;
				if (TOutlineNameID_Lock(nameid, slim_false, &localname_ss)) {
					TOutlineAttributesReader_CurrentURIAndPrefix(&reader, &uri, &prefix);
					if (uri) {
						SLIM_SPLIT_SS_SET(uri_ss, TFixedString_Lock(uri), TFixedString_Length(uri));
					} else {
						SLIM_SPLIT_SS_SET(uri_ss, slim_nil, 0);
					}
					if (prefix) {
						SLIM_SPLIT_SS_SET(prefix_ss, TFixedString_Lock(prefix), TFixedString_Length(prefix));
					} else {
						SLIM_SPLIT_SS_SET(prefix_ss, slim_nil, 0);
					}
					obj = DOMBind_CreateAttrNodeObj(bind_class, in_engine, window_pix, in_entry->fParent,
						&uri_ss, &prefix_ss, &localname_ss, &value_ss, SLIM_FLAG_NONE, slim_nil);
					if (prefix)
						TFixedString_Unlock(prefix);
					if (uri)
						TFixedString_Unlock(uri);
					TOutlineNameID_Unlock(nameid, slim_false);
					if (obj) {
						/* create and chain list item, if fails it will release obj and set memory error */
						DOMUtil_ChainListItem(in_bind, (TDOMBindEntry*)in_entry, in_engine, obj);
					} else {
						TScriptEngine_SetMemoryError(in_engine);
						err = SLIM_E_NOMEM;
						break;
					}
				}
			}
			TOutlineAttributesReader_End(&reader);
		}
		TPageOutline_UnlockItem(outline, tree_pix);
		in_entry->fTrav.fDirection = SLIM_UP;
	}
	return err;
}

static slim_int
DOMUtil_SearchAttrNodeMapByObj(TDOMBind *in_bind, TScriptEngine in_engine, TDOMBindSimpleListEntry *in_entry,
	TDOMObj in_obj, slim_pix *out_item_pix, slim_pix *out_prev_pix)
{
	TDOMObj result = TDOMObj_Nil;
	TDOMBindListItem *item;
	slim_pix item_pix, next_pix, prev_pix;
	slim_int err;

	/* NamedNodeMap is SIMPLE LIST (method, parent) */
	SLIM_ASSERT(in_entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	SLIM_ASSERT(in_entry->fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes);

	err = DOMUtil_UpdateAttrNodeMap(in_bind, in_engine, in_entry);
	if (err != SLIM_E_OK)
		return err;
	item_pix = in_entry->fFirstItem;
	prev_pix = slim_pix_nil;
	while (item_pix) {
		item = TDOMBind_LocateListItem(in_bind, item_pix);
		next_pix = item->fNext;
		if (TDOMObj_IsEqual(item->fObj, in_obj)) {
			result = item->fObj;
		}
		TDOMBind_UnlocateListItem(in_bind, item_pix);
		if (result)
			break;
		prev_pix = item_pix;
		item_pix = next_pix;
	}
	*out_item_pix = item_pix;
	if (out_prev_pix)
		*out_prev_pix = prev_pix;
	return SLIM_E_OK;
}

static slim_int
DOMUtil_SearchAttrNodeMapByName(TDOMBind *in_bind, TScriptEngine in_engine, TDOMBindSimpleListEntry *in_entry,
	slim_char *in_name_s, slim_int in_name_len, TDOMObj *out_attr_obj, slim_pix *out_item_pix, slim_pix *out_prev_pix)
{
	TScriptEngineClass *engine_class = TDOMBind_ScriptEngineClass(in_bind);
	TDOMObj result = TDOMObj_Nil;
	TDOMBindListItem *item;
	slim_pix item_pix, next_pix, prev_pix, attr_entry_pix;
	TDOMBind *attr_bind;
	TDOMBindEntry *attr_entry;
	slim_int err;

	/* NamedNodeMap is SIMPLE LIST (method, parent) */
	SLIM_ASSERT(in_entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	SLIM_ASSERT(in_entry->fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes);

	err = DOMUtil_UpdateAttrNodeMap(in_bind, in_engine, in_entry);
	if (err != SLIM_E_OK)
		return err;
	item_pix = in_entry->fFirstItem;
	prev_pix = slim_pix_nil;
	while (item_pix) {
		item = TDOMBind_LocateListItem(in_bind, item_pix);
		next_pix = item->fNext;
		TDOMObj_GetBindAndBindPix(engine_class, item->fObj, &attr_bind, &attr_entry_pix);
		attr_entry = TDOMBind_LocateEntry(attr_bind, attr_entry_pix);
		SLIM_ASSERT(attr_entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
		if (TFixedString_IEqualSS(attr_entry->fAttrNode.fLocalName, in_name_s, in_name_len)) {
			result = item->fObj;
		}
		TDOMBind_UnlocateEntry(attr_bind, attr_entry_pix);
		TDOMBind_UnlocateListItem(in_bind, item_pix);
		if (result)
			break;
		prev_pix = item_pix;
		item_pix = next_pix;
	}
	if (out_attr_obj)
		*out_attr_obj = result;
	if (out_item_pix)
		*out_item_pix = item_pix;
	if (out_prev_pix)
		*out_prev_pix = prev_pix;
	return SLIM_E_OK;
}

slim_int
DOMUtil_GetNamedItem(TScriptEngine in_engine, TDOMObj in_nodemap_obj,
	slim_char *in_name_s, slim_int in_name_len, TDOMObj *out_obj)
{
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMBindEntry *entry;
	TScriptEngineClass *engine_class;
	slim_int err;

	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_GetBindAndBindPix(engine_class, in_nodemap_obj, &bind, &entry_pix);
	entry = TDOMBind_LockEntry(bind, entry_pix);
	/* NamedNodeMap is SIMPLE LIST (method, parent) */
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	SLIM_ASSERT((entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes) ||
				(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_entities) ||
				(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_notations));
	if (entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes) {
		/* map of attributes */
		err = DOMUtil_SearchAttrNodeMapByName(bind, in_engine, &entry->fSimpleList, in_name_s, in_name_len, out_obj, slim_nil, slim_nil);
	} else {
		/* N/A */
		err = SLIM_E_OK;
		*out_obj = TDOMObj_Nil;
	}
	TDOMBind_UnlockEntry(bind, entry_pix);
	return err;
}

slim_int
DOMUtil_SetNamedItem(TScriptEngine in_engine, TDOMObj in_nodemap_obj,
	slim_char *in_name_s, slim_int in_name_len, TDOMString in_value)
{
	TDOMBind *bind;
	slim_pix entry_pix, window_pix;
	TDOMBindEntry *entry;
	TScriptEngineClass *engine_class;
	slim_int err;
	TDOMObj attr_obj;
	slim_split_ss localname_ss, value_ss;

	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_GetBindAndBindPix(engine_class, in_nodemap_obj, &bind, &entry_pix);
	entry = TDOMBind_LockEntry(bind, entry_pix);
	/* NamedNodeMap is SIMPLE LIST (method, parent) */
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	SLIM_ASSERT(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes);
	/* map of attributes */
	err = DOMUtil_SearchAttrNodeMapByName(bind, in_engine, &entry->fSimpleList, in_name_s, in_name_len, &attr_obj, slim_nil, slim_nil);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOMEM);
		TDOMBind_UnlockEntry(bind, entry_pix);
		return err;
	}
	if (TDOMObj_IsNil(attr_obj)) {
		TDOMBindClass *bind_class = TScriptEngineClass_GetBindClass(engine_class);
		window_pix = TDOMObj_GetWindowPix(engine_class, entry->fSimpleList.fParent);
		SLIM_SPLIT_SS_SET(localname_ss, in_name_s, in_name_len);
		SLIM_SPLIT_SS_SET(value_ss, TDOMString_Lock(in_value), TDOMString_Length(in_value));
		attr_obj = DOMBind_CreateAttrNodeObj(bind_class, in_engine, window_pix, entry->fSimpleList.fParent,
			slim_nil, slim_nil, &localname_ss, &value_ss, SLIM_FLAG_NONE, slim_nil);
		TDOMString_Unlock(in_value);
		if (TDOMObj_IsNil(attr_obj))
			return SLIM_E_NOMEM;
		DOMUtil_ChainListItem(bind, entry, in_engine, attr_obj);
	} else {
		err = DOMUtil_SetAttrNodeValue(in_engine, attr_obj, in_value);
	}
	TDOMBind_UnlockEntry(bind, entry_pix);
	return err;
}

static slim_int
DOMUtil_SearchAttrNodeMapNS(TDOMBind *in_bind, TScriptEngine in_engine, TDOMBindSimpleListEntry *in_entry,
	slim_split_ss *in_uri_ss, slim_split_ss *in_localname_ss, TDOMObj *out_attr_obj, slim_pix *out_item_pix, slim_pix *out_prev_pix)
{
	TScriptEngineClass *engine_class = TDOMBind_ScriptEngineClass(in_bind);
	TDOMObj attr_obj = TDOMObj_Nil;
	TDOMBindListItem *item;
	slim_pix item_pix, next_pix, prev_pix, attr_entry_pix;
	TDOMBind *attr_bind;
	TDOMBindEntry *attr_entry;
	slim_int err;
	slim_bool match;

	/* NamedNodeMap is SIMPLE LIST (method, parent) */
	SLIM_ASSERT(in_entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	SLIM_ASSERT(in_entry->fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes);

	err = DOMUtil_UpdateAttrNodeMap(in_bind, in_engine, in_entry);
	if (err != SLIM_E_OK)
		return err;
	item_pix = in_entry->fFirstItem;
	prev_pix = slim_pix_nil;
	while (item_pix) {
		item = TDOMBind_LocateListItem(in_bind, item_pix);
		next_pix = item->fNext;
		TDOMObj_GetBindAndBindPix(engine_class, item->fObj, &attr_bind, &attr_entry_pix);
		attr_entry = TDOMBind_LocateEntry(attr_bind, attr_entry_pix);
		SLIM_ASSERT(attr_entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
		if (attr_entry->fAttrNode.fURI)
			match = TFixedString_EqualSS(attr_entry->fAttrNode.fURI, in_uri_ss->s, in_uri_ss->len);
		else
			match = (in_uri_ss->len == 0);
		if (match && TFixedString_EqualSS(attr_entry->fAttrNode.fLocalName, in_localname_ss->s, in_localname_ss->len)) {
			attr_obj = item->fObj;
		}
		TDOMBind_UnlocateEntry(attr_bind, attr_entry_pix);
		TDOMBind_UnlocateListItem(in_bind, item_pix);
		if (attr_obj)
			break;
		prev_pix = item_pix;
		item_pix = next_pix;
	}
	if (out_attr_obj)
		*out_attr_obj = attr_obj;
	if (out_item_pix)
		*out_item_pix = item_pix;
	if (out_prev_pix)
		*out_prev_pix = prev_pix;
	return SLIM_E_OK;
}

slim_int
DOMUtil_GetNamedItemNS(TScriptEngine in_engine, TDOMObj in_map_obj, TDOMString in_uri, TDOMString in_localname,
	TDOMObj *out_attr_obj)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBind *bind;
	TDOMBindSimpleListEntry *entry;
	slim_pix entry_pix;
	slim_int err;
	slim_split_ss uri_ss, localname_ss;
	TDOMObj attr_obj;

	TDOMObj_GetBindAndBindPix(engine_class, in_map_obj, &bind, &entry_pix);
	entry = &(TDOMBind_LockEntry(bind, entry_pix)->fSimpleList);
	/* NamedNodeMap is SIMPLE LIST (method, parent) */
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	SLIM_ASSERT(entry->fToken == &SLIM_TOKEN_DOM1A_attributes->fBase);

	if (in_uri) {
		SLIM_SPLIT_SS_SET(uri_ss, TDOMString_Lock(in_uri), TDOMString_Length(in_uri));
	} else {
		SLIM_SPLIT_SS_SET(uri_ss, slim_nil, 0);
	}
	SLIM_SPLIT_SS_SET(localname_ss, TDOMString_Lock(in_localname), TDOMString_Length(in_localname));
	err = DOMUtil_SearchAttrNodeMapNS(bind, in_engine, entry, &uri_ss, &localname_ss, &attr_obj, slim_nil, slim_nil);
	TDOMString_Unlock(in_localname);
	if (in_uri)
		TDOMString_Unlock(in_uri);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOMEM);
		TDOMBind_UnlockEntry(bind, entry_pix);
		return err;
	}
	*out_attr_obj = attr_obj;
	TDOMBind_UnlockEntry(bind, entry_pix);
	return SLIM_E_OK;
}

slim_int
DOMUtil_SetNamedItemNS(TScriptEngine in_engine, TDOMObj in_map_obj, slim_split_ss *in_uri_ss, slim_split_ss *in_prefix_ss,
	slim_split_ss *in_localname_ss, TDOMString in_value)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBind *bind, *node_bind;
	TDOMBindEntry *entry, *node_entry;
	slim_pix entry_pix, node_entry_pix, window_pix;
	TDOMObj attr_obj;
	slim_int err;
	TFixedString prefix;
	TDOMString value;
	slim_split_ss value_ss;

	TDOMObj_GetBindAndBindPix(engine_class, in_map_obj, &bind, &entry_pix);
	entry = TDOMBind_LockEntry(bind, entry_pix);
	/* NamedNodeMap is SIMPLE LIST (method, parent) */
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	SLIM_ASSERT(entry->fSimpleList.fToken == &SLIM_TOKEN_DOM1A_attributes->fBase);

	err = DOMUtil_SearchAttrNodeMapNS(bind, in_engine, &entry->fSimpleList, in_uri_ss, in_localname_ss, &attr_obj, slim_nil, slim_nil);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOMEM);
		TDOMBind_UnlockEntry(bind, entry_pix);
		return err;
	}
	if (TDOMObj_IsNil(attr_obj)) {
		TDOMBindClass *bind_class = TScriptEngineClass_GetBindClass(engine_class);
		window_pix = TDOMObj_GetWindowPix(engine_class, entry->fSimpleList.fParent);
		SLIM_SPLIT_SS_SET(value_ss, TDOMString_Lock(in_value), TDOMString_Length(in_value));
		attr_obj = DOMBind_CreateAttrNodeObj(bind_class, in_engine, window_pix, entry->fSimpleList.fParent,
			in_uri_ss, in_prefix_ss, in_localname_ss, &value_ss, SLIM_FLAG_NONE, slim_nil);
		TDOMString_Unlock(in_value);
		if (TDOMObj_IsNil(attr_obj))
			return SLIM_E_NOMEM;
		DOMUtil_ChainListItem(bind, entry, in_engine, attr_obj);
	} else {
		prefix = FixedString_NewSS(in_prefix_ss->s, in_prefix_ss->len);
		if (!prefix) {
			TScriptEngine_SetMemoryError(in_engine);
			return SLIM_E_NOMEM;
		}
		value = DOMString_NewDS(in_value);
		if (!value) {
			TFixedString_Delete(prefix);
			TScriptEngine_SetMemoryError(in_engine);
			return SLIM_E_NOMEM;
		}
		TDOMObj_GetBindAndBindPix(engine_class, attr_obj, &node_bind, &node_entry_pix);
		node_entry = TDOMBind_LocateEntry(node_bind, node_entry_pix);
		SLIM_ASSERT(node_entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
		if (node_entry->fAttrNode.fPrefix)
			TFixedString_Delete(node_entry->fAttrNode.fPrefix);
		node_entry->fAttrNode.fPrefix = prefix;
		if (node_entry->fAttrNode.fValue)
			TDOMString_Delete(node_entry->fAttrNode.fValue);
		node_entry->fAttrNode.fValue = value;
		TDOMBind_UnlocateEntry(node_bind, node_entry_pix);
	}
	TDOMBind_UnlockEntry(bind, entry_pix);
	return err;
}

slim_int
DOMUtil_SetAttrNodeMapNode(TScriptEngine in_engine, TDOMObj in_nodemap_obj,
	TDOMObj in_node_obj, TDOMObj *out_old_obj)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBind *nodemap_bind, *node_bind;
	slim_pix entry_pix, node_entry_pix, item_pix, prev_pix;
	TDOMBindEntry *entry, *node_entry;
	TFixedString uri, name;
	slim_split_ss uri_ss, localname_ss;
	slim_char *name_s;
	slim_int name_len, err;
	TDOMBindListItem *item;
	TDOMObj elem_obj;
	TDOMBindClass *bind_class;

	TDOMObj_GetBindAndBindPix(engine_class, in_nodemap_obj, &nodemap_bind, &entry_pix);
	entry = TDOMBind_LockEntry(nodemap_bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	SLIM_ASSERT(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes);
	/* map of attributes */
	TDOMObj_GetBindAndBindPix(engine_class, in_node_obj, &node_bind, &node_entry_pix);
	node_entry = TDOMBind_LocateEntry(node_bind, node_entry_pix);
	SLIM_ASSERT(node_entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
	uri = node_entry->fAttrNode.fURI;
	name = node_entry->fAttrNode.fLocalName;
	TDOMBind_UnlocateEntry(node_bind, node_entry_pix);

	name_s = TFixedString_Lock(name);
	name_len = TFixedString_Length(name);
	if (uri) {
		SLIM_SPLIT_SS_SET(uri_ss, TFixedString_Lock(uri), TFixedString_Length(uri));
	} else {
		SLIM_SPLIT_SS_SET(uri_ss, slim_nil, 0);
	}
	SLIM_SPLIT_SS_SET(localname_ss, name_s, name_len);
	err = DOMUtil_SearchAttrNodeMapNS(nodemap_bind, in_engine, &entry->fSimpleList, &uri_ss, &localname_ss, slim_nil, &item_pix, &prev_pix);
	if (uri)
		TFixedString_Unlock(uri);

	TFixedString_Unlock(name);
	if (err == SLIM_E_NOMEM) {
		TDOMBind_UnlockEntry(nodemap_bind, entry_pix);
		return SLIM_E_NOMEM;
	}
	if (item_pix) {
		item = TDOMBind_LocateListItem(nodemap_bind, item_pix);
		if (out_old_obj) {
			*out_old_obj = item->fObj;
			if (!TDOMObj_GCLock(engine_class, *out_old_obj)) {
				*out_old_obj = TDOMObj_Nil;
				TDOMBind_UnlocateListItem(nodemap_bind, item_pix);
				return SLIM_E_NOMEM;
			}
			TDOMObj_GetBindAndBindPix(engine_class, *out_old_obj, &node_bind, &node_entry_pix);
			node_entry = TDOMBind_LocateEntry(node_bind, node_entry_pix);
			SLIM_ASSERT(node_entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
			node_entry->fAttrNode.fNodeObj = TDOMObj_Nil;
			TDOMBind_UnlocateEntry(node_bind, node_entry_pix);
		}
		item->fObj = in_node_obj;
		TDOMBind_UnlocateListItem(nodemap_bind, item_pix);
	} else {
		if (!DOMUtil_ChainListItem(nodemap_bind, entry, in_engine, in_node_obj)) {
			TDOMBind_UnlockEntry(nodemap_bind, entry_pix);
			return SLIM_E_NOMEM;
		}
		if (out_old_obj) {
			*out_old_obj = TDOMObj_Nil;
		}
	}
	elem_obj = entry->fSimpleList.fParent;
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	SLIM_ASSERT(DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, TDOMObj_GetInterface(engine_class, elem_obj)));

	TDOMObj_GetBindAndBindPix(engine_class, in_node_obj, &node_bind, &node_entry_pix);
	node_entry = TDOMBind_LocateEntry(node_bind, node_entry_pix);
	SLIM_ASSERT(node_entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
	SLIM_ASSERT(TDOMObj_IsNil(node_entry->fAttrNode.fNodeObj));
	node_entry->fAttrNode.fNodeObj = elem_obj;
	TDOMBind_UnlocateEntry(node_bind, node_entry_pix);

	TDOMBind_UnlockEntry(nodemap_bind, entry_pix);
	return SLIM_E_OK;
}

static TDOMObj
DOMUtil_SearchAttrNodeMap(TDOMBind *in_bind, TScriptEngine in_engine, TDOMBindSimpleListEntry *in_entry,
						  slim_int in_mode, slim_int *inout_nth, slim_char *in_name)
{
	TDOMObj result = TDOMObj_Nil;
	TDOMBindListItem *item;
	slim_pix next;
		
	SLIM_ASSERT((in_mode == SLIM_DOM_SEARCH_MODE_LENGTH) ||
				(in_mode == SLIM_DOM_SEARCH_MODE_NTH));
	/* NamedNodeMap is SIMPLE LIST (method, parent) */
	SLIM_ASSERT(in_entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	SLIM_ASSERT(in_entry->fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes);

	DOMUtil_UpdateAttrNodeMap(in_bind, in_engine, in_entry);
	if (in_mode == SLIM_DOM_SEARCH_MODE_LENGTH) {
		*inout_nth = in_entry->fLength;
	} else {
		/* item nth or name */
		slim_int items = 0;
		slim_pix item_pix;
		item_pix = in_entry->fFirstItem;
		while (item_pix) {
			item = TDOMBind_LocateListItem(in_bind, item_pix);
			next = item->fNext;
			/* nth */
			if (items++ == *inout_nth) {
				result = item->fObj;
				next = slim_pix_nil;
			}
			TDOMBind_UnlocateListItem(in_bind, item_pix);
			item_pix = next;
		}
	}
	return result;
}

static TDOMObj
DOMUtil_RemoveAttrNodeMapListItem(TDOMBind *in_bind, TDOMBindSimpleListEntry *inout_list, slim_pix in_item_pix, slim_pix in_prev_pix)
{
	TScriptEngineClass *engine_class = TDOMBind_ScriptEngineClass(in_bind);
	TDOMBindListItem *item;
	TDOMObj old_obj;
	TDOMBind *old_bind;
	slim_pix attr_entry_pix;
	TDOMBindEntry *attr_entry;

	item = TDOMBind_LocateListItem(in_bind, in_item_pix);
	old_obj = item->fObj;
	TDOMBind_UnlocateListItem(in_bind, in_item_pix);

	/* clear Attr::ownerElement */
	TDOMObj_GetBindAndBindPix(engine_class, old_obj, &old_bind, &attr_entry_pix);
	attr_entry = TDOMBind_LocateEntry(old_bind, attr_entry_pix);
	SLIM_ASSERT(attr_entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
	attr_entry->fAttrNode.fNodeObj = TDOMObj_Nil;
	TDOMBind_UnlocateEntry(old_bind, attr_entry_pix);
	inout_list->fRecentItem.fItem = slim_pix_nil;
	inout_list->fRecentItem.fNth = SLIM_DOM_RECENT_ITEM_UNKNOWN;
	DOMUtil_RemoveListItem(in_bind, inout_list, in_item_pix, in_prev_pix);
	return old_obj;
}

slim_int
DOMUtil_RemoveAttrNodeMapByObj(TScriptEngine in_engine, TDOMObj in_nodemap_obj,
	TDOMObj in_attr_obj, TDOMObj *out_attr_obj)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBind *bind;
	slim_int err;
	slim_pix item_pix, prev_pix;
	slim_pix entry_pix;
	TDOMBindSimpleListEntry *entry;
	TDOMObj old_obj;

	TDOMObj_GetBindAndBindPix(engine_class, in_nodemap_obj, &bind, &entry_pix);
	entry = &(TDOMBind_LockEntry(bind, entry_pix)->fSimpleList);

	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	SLIM_ASSERT(entry->fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes);

	err = DOMUtil_SearchAttrNodeMapByObj(bind, in_engine, entry, in_attr_obj, &item_pix, &prev_pix);
	if (err != SLIM_E_OK) {
		TDOMBind_UnlockEntry(bind, entry_pix);
		return err;
	}
	if (item_pix == slim_pix_nil) {
		if (out_attr_obj) {
			*out_attr_obj = TDOMObj_Nil;
		}
	} else {
		old_obj = DOMUtil_RemoveAttrNodeMapListItem(bind, entry, item_pix, prev_pix);
		if (out_attr_obj) {
			if (TDOMObj_GCLock(engine_class, old_obj)) {
				*out_attr_obj = old_obj;
			} else {
				*out_attr_obj = TDOMObj_Nil;
				TDOMBind_UnlockEntry(bind, entry_pix);
				return SLIM_E_NOMEM;
			}
		}
	}
	TDOMBind_UnlockEntry(bind, entry_pix);
	return SLIM_E_OK;
}

slim_int
DOMUtil_RemoveNamedItem(TScriptEngine in_engine, TDOMObj in_nodemap_obj,
	slim_char *in_name_s, slim_int in_name_len, TDOMObj *out_attr_obj)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBind *bind;
	slim_int err;
	slim_pix item_pix, prev_pix;
	slim_pix entry_pix;
	TDOMBindSimpleListEntry *entry;
	TDOMObj old_obj;

	TDOMObj_GetBindAndBindPix(engine_class, in_nodemap_obj, &bind, &entry_pix);
	entry = &(TDOMBind_LockEntry(bind, entry_pix)->fSimpleList);

	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	SLIM_ASSERT(entry->fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes);

	err = DOMUtil_SearchAttrNodeMapByName(bind, in_engine, entry, in_name_s, in_name_len, slim_nil, &item_pix, &prev_pix);
	if (err != SLIM_E_OK) {
		TDOMBind_UnlockEntry(bind, entry_pix);
		return err;
	}
	if (item_pix == slim_pix_nil) {
		if (out_attr_obj) {
			*out_attr_obj = TDOMObj_Nil;
		}
	} else {
		old_obj = DOMUtil_RemoveAttrNodeMapListItem(bind, entry, item_pix, prev_pix);
		if (out_attr_obj) {
			if (TDOMObj_GCLock(engine_class, old_obj)) {
				*out_attr_obj = old_obj;
			} else {
				*out_attr_obj = TDOMObj_Nil;
				TDOMBind_UnlockEntry(bind, entry_pix);
				return SLIM_E_NOMEM;
			}
		}
	}
	TDOMBind_UnlockEntry(bind, entry_pix);
	return SLIM_E_OK;
}

slim_int
DOMUtil_RemoveNamedItemNS(TScriptEngine in_engine, TDOMObj in_nodemap_obj,
	slim_split_ss *in_uri_ss, slim_split_ss *in_localname_ss, TDOMObj *out_attr_obj)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBind *bind;
	slim_int err;
	slim_pix item_pix, prev_pix;
	slim_pix entry_pix;
	TDOMBindSimpleListEntry *entry;
	TDOMObj old_obj;

	TDOMObj_GetBindAndBindPix(engine_class, in_nodemap_obj, &bind, &entry_pix);
	entry = &(TDOMBind_LockEntry(bind, entry_pix)->fSimpleList);

	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	SLIM_ASSERT(entry->fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes);

	err = DOMUtil_SearchAttrNodeMapNS(bind, in_engine, entry, in_uri_ss, in_localname_ss, slim_nil, &item_pix, &prev_pix);
	if (err != SLIM_E_OK) {
		TDOMBind_UnlockEntry(bind, entry_pix);
		return err;
	}
	if (item_pix == slim_pix_nil) {
		if (out_attr_obj) {
			*out_attr_obj = TDOMObj_Nil;
		}
	} else {
		old_obj = DOMUtil_RemoveAttrNodeMapListItem(bind, entry, item_pix, prev_pix);
		if (out_attr_obj) {
			if (TDOMObj_GCLock(engine_class, old_obj)) {
				*out_attr_obj = old_obj;
			} else {
				*out_attr_obj = TDOMObj_Nil;
				TDOMBind_UnlockEntry(bind, entry_pix);
				return SLIM_E_NOMEM;
			}
		}
	}
	TDOMBind_UnlockEntry(bind, entry_pix);
	return SLIM_E_OK;
}
#ifdef SLIM_CONFIG_USE_WEBGL
static slim_int
DOMUtil_SearchFloat64Array(TScriptEngine in_engine, TDOMObj in_obj,
						   slim_int in_nth, TDOMValue *out_val)
{
	WebGLArrayInfo* iarrayinfo;
	slim_handle harrayinfo;
	slim_byte * parray;
	slim_double * array;
	if (out_val) {
		harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		iarrayinfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
		
		if(iarrayinfo->fcount>in_nth && in_nth>-1)
		{
			slim_double* nanArray=slim_handle_lock(iarrayinfo->fNaNarray);
			parray=(slim_byte*)(slim_handle_lock(iarrayinfo->farray));
			parray+=iarrayinfo->fbyteOffset;
			array=(slim_double*)parray;
			if(nanArray[in_nth])
				TDOMValue_SetNaN(out_val);
			else
			TDOMValue_SetDouble(in_engine, out_val,(slim_double) array[in_nth]);
			slim_handle_unlock(iarrayinfo->farray);
			slim_handle_unlock(iarrayinfo->fNaNarray);
			slim_handle_unlock(harrayinfo);
			return SLIM_E_OK;
		}
		slim_handle_unlock(harrayinfo);
		TDOMValue_SetUndefined(out_val);
	}
	return SLIM_E_OK;
}

static void
DOMUtil_SetFloat64Array(TScriptEngine in_engine, TDOMObj in_obj,
						slim_int in_nth, TDOMValue * in_val)
{
	typedef slim_double typedArrayCell;
	slim_int cellSize=sizeof(typedArrayCell);

	typedArrayCell isNaN;
	slim_handle harray,harraybuf,harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	WebGLArrayInfo* arrayInfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
	typedArrayCell * array;
	typedArrayCell * arrayBuf;
	slim_byte * parray;

	slim_double val=TDOMValue_GetDouble(in_val);
	slim_memset(&isNaN,0xcdcdcdcd,cellSize);
	if(!jsFValue_IsNumberNaN(*((jsFValue*)in_val)))
	{
		isNaN=0;
	}
	harray=arrayInfo->farray;
	
	if(arrayInfo->fcount>in_nth && in_nth>-1)
	{
		parray=(slim_byte*)slim_handle_lock(harray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harray);
		parray=slim_handle_lock(arrayInfo->fNaNarray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=isNaN;
		slim_handle_unlock(arrayInfo->fNaNarray);
	}
	else if(arrayInfo->fmaxCount==-1 && in_nth>-1) /*arrayInfo->fmaxCount=-1 => fmaxCount disabled*/
	{
		harraybuf=slim_handle_zeroalloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=slim_handle_lock(arrayInfo->fNaNarray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=isNaN;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(arrayInfo->fNaNarray);
		slim_handle_free(arrayInfo->fNaNarray);
		arrayInfo->fNaNarray=harraybuf;

		harraybuf=slim_handle_alloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=(typedArrayCell*)slim_handle_lock(harray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		arrayInfo->farray=harraybuf;
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(harray);
		slim_handle_free(harray);
		arrayInfo->fcount=in_nth+1;
		arrayInfo->fbyteLength=arrayInfo->fcount*cellSize;		
	}
	slim_handle_unlock(harrayinfo);
}


static slim_int
DOMUtil_SearchFloat32Array(TScriptEngine in_engine, TDOMObj in_obj,
						   slim_int in_nth, TDOMValue *out_val)
{
	WebGLArrayInfo* iarrayinfo;
	slim_handle harrayinfo;
	slim_byte * parray;
	slim_float * array;
	if (out_val) {
		harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		iarrayinfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
		
		if(iarrayinfo->fcount>in_nth && in_nth>-1)
		{
			slim_float* nanArray=slim_handle_lock(iarrayinfo->fNaNarray);
			parray=(slim_byte*)(slim_handle_lock(iarrayinfo->farray));
			parray+=iarrayinfo->fbyteOffset;
			array=(slim_float*)parray;
			if(nanArray[in_nth]!=0)
				TDOMValue_SetNaN(out_val);
			else
			TDOMValue_SetDouble(in_engine, out_val,(slim_double) array[in_nth]);
			slim_handle_unlock(iarrayinfo->farray);
			slim_handle_unlock(iarrayinfo->fNaNarray);
			slim_handle_unlock(harrayinfo);
			return SLIM_E_OK;
		}
		slim_handle_unlock(harrayinfo);
		TDOMValue_SetUndefined(out_val);
	}
	return SLIM_E_OK;
}

static void
DOMUtil_SetFloat32Array(TScriptEngine in_engine, TDOMObj in_obj,
						slim_int in_nth, TDOMValue * in_val)
{
	typedef slim_float typedArrayCell;
	slim_int cellSize=sizeof(typedArrayCell);

	typedArrayCell isNaN;
	slim_handle harray,harraybuf,harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	WebGLArrayInfo* arrayInfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
	typedArrayCell * array;
	typedArrayCell * arrayBuf;
	slim_byte * parray;

	slim_double val=TDOMValue_GetDouble(in_val);
	slim_memset(&isNaN,0xcdcdcdcd,cellSize);
	if(!jsFValue_IsNumberNaN(*((jsFValue*)in_val)))
	{
		isNaN=0;
	}
	harray=arrayInfo->farray;
	
	if(arrayInfo->fcount>in_nth && in_nth>-1)
	{
		parray=(slim_byte*)slim_handle_lock(harray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harray);
		parray=slim_handle_lock(arrayInfo->fNaNarray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=isNaN;
		slim_handle_unlock(arrayInfo->fNaNarray);
	}
	else if(arrayInfo->fmaxCount==-1 && in_nth>-1) /*arrayInfo->fmaxCount=-1 => fmaxCount disabled*/
	{
		harraybuf=slim_handle_zeroalloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=slim_handle_lock(arrayInfo->fNaNarray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=isNaN;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(arrayInfo->fNaNarray);
		slim_handle_free(arrayInfo->fNaNarray);
		arrayInfo->fNaNarray=harraybuf;

		harraybuf=slim_handle_alloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=(typedArrayCell*)slim_handle_lock(harray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		arrayInfo->farray=harraybuf;
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(harray);
		slim_handle_free(harray);
		arrayInfo->fcount=in_nth+1;
		arrayInfo->fbyteLength=arrayInfo->fcount*cellSize;		
	}
	slim_handle_unlock(harrayinfo);
}


static slim_int
DOMUtil_SearchUint32Array(TScriptEngine in_engine, TDOMObj in_obj,
						 slim_int in_nth, TDOMValue *out_val)
{
	WebGLArrayInfo* iarrayinfo;
	slim_handle harrayinfo;
	slim_byte * parray;
	slim_word * array;
	if (out_val) {
		harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		iarrayinfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
		
		if(iarrayinfo->fcount>in_nth && in_nth>-1)
		{
			parray=(slim_byte*)(slim_handle_lock(iarrayinfo->farray));
			parray+=iarrayinfo->fbyteOffset;
			array=(slim_word*)parray;
			TDOMValue_SetDouble(in_engine, out_val,(slim_double) array[in_nth]);
			slim_handle_unlock(iarrayinfo->farray);
			slim_handle_unlock(harrayinfo);
			return SLIM_E_OK;
		}
		slim_handle_unlock(harrayinfo);
		TDOMValue_SetUndefined(out_val);
	}
	return SLIM_E_OK;
}

static void
DOMUtil_SetUint32Array(TScriptEngine in_engine, TDOMObj in_obj,
					  slim_int in_nth, TDOMValue* in_val)
{
	typedef slim_word typedArrayCell;
	slim_int cellSize=sizeof(typedArrayCell);

	typedArrayCell isNaN=0;
	slim_handle harray,harraybuf,harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	WebGLArrayInfo* arrayInfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
	typedArrayCell * array;
	typedArrayCell * arrayBuf;
	slim_byte * parray;

	typedArrayCell val=(typedArrayCell)TDOMValue_GetDouble(in_val);

	harray=arrayInfo->farray;
	
	if(arrayInfo->fcount>in_nth && in_nth>-1)
	{
		parray=(slim_byte*)slim_handle_lock(harray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harray);
		parray=slim_handle_lock(arrayInfo->fNaNarray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=isNaN;
		slim_handle_unlock(arrayInfo->fNaNarray);
	}
	else if(arrayInfo->fmaxCount==-1 && in_nth>-1) /*arrayInfo->fmaxCount=-1 => fmaxCount disabled*/
	{
		harraybuf=slim_handle_zeroalloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=slim_handle_lock(arrayInfo->fNaNarray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=isNaN;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(arrayInfo->fNaNarray);
		slim_handle_free(arrayInfo->fNaNarray);
		arrayInfo->fNaNarray=harraybuf;

		harraybuf=slim_handle_alloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=(typedArrayCell*)slim_handle_lock(harray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		arrayInfo->farray=harraybuf;
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(harray);
		slim_handle_free(harray);
		arrayInfo->fcount=in_nth+1;
		arrayInfo->fbyteLength=arrayInfo->fcount*cellSize;		
	}
	slim_handle_unlock(harrayinfo);
}

static slim_int
DOMUtil_SearchInt32Array(TScriptEngine in_engine, TDOMObj in_obj,
						 slim_int in_nth, TDOMValue *out_val)
{
	WebGLArrayInfo* iarrayinfo;
	slim_handle harrayinfo;
	slim_byte * parray;
	slim_int * array;
	if (out_val) {
		harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		iarrayinfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
		
		if(iarrayinfo->fcount>in_nth && in_nth>-1)
		{
			parray=(slim_byte*)(slim_handle_lock(iarrayinfo->farray));
			parray+=iarrayinfo->fbyteOffset;
			array=(slim_int*)parray;
			TDOMValue_SetInt(in_engine, out_val,(slim_int) array[in_nth]);
			slim_handle_unlock(iarrayinfo->farray);
			slim_handle_unlock(harrayinfo);
			return SLIM_E_OK;
		}
		slim_handle_unlock(harrayinfo);
		TDOMValue_SetUndefined(out_val);
	}
	return SLIM_E_OK;
}

static void
DOMUtil_SetInt32Array(TScriptEngine in_engine, TDOMObj in_obj,
					  slim_int in_nth, TDOMValue* in_val)
{
	typedef slim_int typedArrayCell;
	slim_int cellSize=sizeof(typedArrayCell);
	
	typedArrayCell isNaN=0;
	slim_handle harray,harraybuf,harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	WebGLArrayInfo* arrayInfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
	typedArrayCell * array;
	typedArrayCell * arrayBuf;
	slim_byte * parray;
	
	slim_double val=TDOMValue_GetDouble(in_val);

	harray=arrayInfo->farray;
	
	if(arrayInfo->fcount>in_nth && in_nth>-1)
	{
		parray=(slim_byte*)slim_handle_lock(harray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harray);
		parray=slim_handle_lock(arrayInfo->fNaNarray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=isNaN;
		slim_handle_unlock(arrayInfo->fNaNarray);
	}
	else if(arrayInfo->fmaxCount==-1 && in_nth>-1) /*arrayInfo->fmaxCount=-1 => fmaxCount disabled*/
	{
		harraybuf=slim_handle_zeroalloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=slim_handle_lock(arrayInfo->fNaNarray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=isNaN;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(arrayInfo->fNaNarray);
		slim_handle_free(arrayInfo->fNaNarray);
		arrayInfo->fNaNarray=harraybuf;
		
		harraybuf=slim_handle_alloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=(typedArrayCell*)slim_handle_lock(harray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		arrayInfo->farray=harraybuf;
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(harray);
		slim_handle_free(harray);
		arrayInfo->fcount=in_nth+1;
		arrayInfo->fbyteLength=arrayInfo->fcount*cellSize;		
	}
	slim_handle_unlock(harrayinfo);
}

static slim_int
DOMUtil_SearchInt16Array(TScriptEngine in_engine, TDOMObj in_obj,
						  slim_int in_nth, TDOMValue *out_val)
{
	WebGLArrayInfo* iarrayinfo;
	slim_handle harrayinfo;
	slim_byte * parray;
	slim_short * array;
	if (out_val) {
		harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		iarrayinfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
		
		if(iarrayinfo->fcount>in_nth && in_nth>-1)
		{
			parray=(slim_byte*)(slim_handle_lock(iarrayinfo->farray));
			parray+=iarrayinfo->fbyteOffset;
			array=(slim_short*)parray;
			TDOMValue_SetInt(in_engine, out_val,(slim_int) array[in_nth]);
			slim_handle_unlock(iarrayinfo->farray);
			slim_handle_unlock(harrayinfo);
			return SLIM_E_OK;
		}
		slim_handle_unlock(harrayinfo);
		TDOMValue_SetUndefined(out_val);
	}
	return SLIM_E_OK;
}

static void
DOMUtil_SetInt16Array(TScriptEngine in_engine, TDOMObj in_obj,
					   slim_int in_nth, TDOMValue* in_val)
{
	typedef slim_short typedArrayCell;
	slim_int cellSize=sizeof(typedArrayCell);
	
	typedArrayCell isNaN=0;
	slim_handle harray,harraybuf,harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	WebGLArrayInfo* arrayInfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
	typedArrayCell * array;
	typedArrayCell * arrayBuf;
	slim_byte * parray;
	
	slim_double val=TDOMValue_GetDouble(in_val);

	harray=arrayInfo->farray;
	
	if(arrayInfo->fcount>in_nth && in_nth>-1)
	{
		parray=(slim_byte*)slim_handle_lock(harray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harray);
		parray=slim_handle_lock(arrayInfo->fNaNarray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=isNaN;
		slim_handle_unlock(arrayInfo->fNaNarray);
	}
	else if(arrayInfo->fmaxCount==-1 && in_nth>-1) /*arrayInfo->fmaxCount=-1 => fmaxCount disabled*/
	{
		harraybuf=slim_handle_zeroalloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=slim_handle_lock(arrayInfo->fNaNarray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=isNaN;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(arrayInfo->fNaNarray);
		slim_handle_free(arrayInfo->fNaNarray);
		arrayInfo->fNaNarray=harraybuf;
		
		harraybuf=slim_handle_alloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=(typedArrayCell*)slim_handle_lock(harray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		arrayInfo->farray=harraybuf;
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(harray);
		slim_handle_free(harray);
		arrayInfo->fcount=in_nth+1;
		arrayInfo->fbyteLength=arrayInfo->fcount*cellSize;		
	}
	slim_handle_unlock(harrayinfo);
}
static slim_int
DOMUtil_SearchUint16Array(TScriptEngine in_engine, TDOMObj in_obj,
						   slim_int in_nth, TDOMValue *out_val)
{
	WebGLArrayInfo* iarrayinfo;
	slim_handle harrayinfo;
	slim_byte * parray;
	slim_half * array;
	if (out_val) {
		harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		iarrayinfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
		 
		if(iarrayinfo->fcount>in_nth && in_nth>-1)
		{
			parray=(slim_byte*)(slim_handle_lock(iarrayinfo->farray));
			parray+=iarrayinfo->fbyteOffset;
			array=(slim_half*)parray;
			TDOMValue_SetInt(in_engine, out_val,(slim_int) array[in_nth]);
			slim_handle_unlock(iarrayinfo->farray);
			slim_handle_unlock(harrayinfo);
			return SLIM_E_OK;
		}
		slim_handle_unlock(harrayinfo);
		TDOMValue_SetUndefined(out_val);
	}
	return SLIM_E_OK;
}

static void
DOMUtil_SetUint16Array(TScriptEngine in_engine, TDOMObj in_obj,
						slim_int in_nth, TDOMValue* in_val)
{
	typedef slim_half typedArrayCell;
	slim_int cellSize=sizeof(typedArrayCell);
	
	typedArrayCell isNaN=0;
	slim_handle harray,harraybuf,harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	WebGLArrayInfo* arrayInfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
	typedArrayCell * array;
	typedArrayCell * arrayBuf;
	slim_byte * parray;
	
	slim_double val=TDOMValue_GetDouble(in_val);

	harray=arrayInfo->farray;
	
	if(arrayInfo->fcount>in_nth && in_nth>-1)
	{
		parray=(slim_byte*)slim_handle_lock(harray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harray);
		parray=slim_handle_lock(arrayInfo->fNaNarray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=isNaN;
		slim_handle_unlock(arrayInfo->fNaNarray);
	}
	else if(arrayInfo->fmaxCount==-1 && in_nth>-1) /*arrayInfo->fmaxCount=-1 => fmaxCount disabled*/
	{
		harraybuf=slim_handle_zeroalloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=slim_handle_lock(arrayInfo->fNaNarray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=isNaN;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(arrayInfo->fNaNarray);
		slim_handle_free(arrayInfo->fNaNarray);
		arrayInfo->fNaNarray=harraybuf;
		
		harraybuf=slim_handle_alloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=(typedArrayCell*)slim_handle_lock(harray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		arrayInfo->farray=harraybuf;
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(harray);
		slim_handle_free(harray);
		arrayInfo->fcount=in_nth+1;
		arrayInfo->fbyteLength=arrayInfo->fcount*cellSize;		
	}
	slim_handle_unlock(harrayinfo);
}

static slim_int
DOMUtil_SearchInt8Array(TScriptEngine in_engine, TDOMObj in_obj,
						  slim_int in_nth, TDOMValue *out_val)
{
	WebGLArrayInfo* iarrayinfo;
	slim_handle harrayinfo;
	slim_byte * parray;
	slim_tiny * array;
	if (out_val) {
		harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		iarrayinfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
		
		if(iarrayinfo->fcount>in_nth && in_nth>-1)
		{
			parray=(slim_byte*)(slim_handle_lock(iarrayinfo->farray));
			parray+=iarrayinfo->fbyteOffset;
			array=(slim_tiny*)parray;
			TDOMValue_SetInt(in_engine, out_val,(slim_int) array[in_nth]);
			slim_handle_unlock(iarrayinfo->farray);
			slim_handle_unlock(harrayinfo);
			return SLIM_E_OK;
		}
		slim_handle_unlock(harrayinfo);
		TDOMValue_SetUndefined(out_val);
	}
	return SLIM_E_OK;
}

static void
DOMUtil_SetInt8Array(TScriptEngine in_engine, TDOMObj in_obj,
					   slim_int in_nth, TDOMValue* in_val)
{
	typedef slim_tiny typedArrayCell;
	slim_int cellSize=sizeof(typedArrayCell);
	
	typedArrayCell isNaN=0;
	slim_handle harray,harraybuf,harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	WebGLArrayInfo* arrayInfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
	typedArrayCell * array;
	typedArrayCell * arrayBuf;
	slim_byte * parray;

	slim_double val=TDOMValue_GetDouble(in_val);

	harray=arrayInfo->farray;
	
	if(arrayInfo->fcount>in_nth && in_nth>-1)
	{
		parray=(slim_byte*)slim_handle_lock(harray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harray);
		parray=slim_handle_lock(arrayInfo->fNaNarray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=isNaN;
		slim_handle_unlock(arrayInfo->fNaNarray);
	}
	else if(arrayInfo->fmaxCount==-1 && in_nth>-1) /*arrayInfo->fmaxCount=-1 => fmaxCount disabled*/
	{
		harraybuf=slim_handle_zeroalloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=slim_handle_lock(arrayInfo->fNaNarray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=isNaN;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(arrayInfo->fNaNarray);
		slim_handle_free(arrayInfo->fNaNarray);
		arrayInfo->fNaNarray=harraybuf;
		
		harraybuf=slim_handle_alloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=(typedArrayCell*)slim_handle_lock(harray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		arrayInfo->farray=harraybuf;
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(harray);
		slim_handle_free(harray);
		arrayInfo->fcount=in_nth+1;
		arrayInfo->fbyteLength=arrayInfo->fcount*cellSize;		
	}
	slim_handle_unlock(harrayinfo);
}

static slim_int
DOMUtil_SearchUint8Array(TScriptEngine in_engine, TDOMObj in_obj,
						slim_int in_nth, TDOMValue *out_val)
{
	WebGLArrayInfo* iarrayinfo;
	slim_handle harrayinfo;
	slim_byte * parray;
	slim_byte * array;
	if (out_val) {
		harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		iarrayinfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
		
		if(iarrayinfo->fcount>in_nth && in_nth>-1)
		{
			parray=(slim_byte*)(slim_handle_lock(iarrayinfo->farray));
			parray+=iarrayinfo->fbyteOffset;
			array=(slim_byte*)parray;
			TDOMValue_SetInt(in_engine, out_val,(slim_int) array[in_nth]);
			slim_handle_unlock(iarrayinfo->farray);
			slim_handle_unlock(harrayinfo);
			return SLIM_E_OK;
		}
		slim_handle_unlock(harrayinfo);
		TDOMValue_SetUndefined(out_val);
	}
	return SLIM_E_OK;
}

static void
DOMUtil_SetUint8Array(TScriptEngine in_engine, TDOMObj in_obj,
					 slim_int in_nth, TDOMValue* in_val)
{
	typedef slim_byte typedArrayCell;
	slim_int cellSize=sizeof(typedArrayCell);
	
	typedArrayCell isNaN=0;
	slim_handle harray,harraybuf,harrayinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	WebGLArrayInfo* arrayInfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
	typedArrayCell * array;
	typedArrayCell * arrayBuf;
	slim_byte * parray;
	
	slim_double val=TDOMValue_GetDouble(in_val);

	harray=arrayInfo->farray;
	
	if(arrayInfo->fcount>in_nth && in_nth>-1)
	{
		parray=(slim_byte*)slim_handle_lock(harray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harray);
		parray=slim_handle_lock(arrayInfo->fNaNarray);
		parray+=arrayInfo->fbyteOffset;
		array=(typedArrayCell*)parray;
		array[in_nth]=isNaN;
		slim_handle_unlock(arrayInfo->fNaNarray);
	}
	else if(arrayInfo->fmaxCount==-1 && in_nth>-1) /*arrayInfo->fmaxCount=-1 => fmaxCount disabled*/
	{
		harraybuf=slim_handle_zeroalloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=slim_handle_lock(arrayInfo->fNaNarray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=isNaN;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(arrayInfo->fNaNarray);
		slim_handle_free(arrayInfo->fNaNarray);
		arrayInfo->fNaNarray=harraybuf;
		
		harraybuf=slim_handle_alloc(cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		array=(typedArrayCell*)slim_handle_lock(harray);
		parray=(slim_byte*)slim_handle_lock(harraybuf);
		slim_memcpy(parray,array,cellSize*(in_nth+1)+arrayInfo->fbyteOffset);
		arrayInfo->farray=harraybuf;
		parray+=arrayInfo->fbyteOffset;
		arrayBuf=(typedArrayCell*)parray;
		arrayBuf[in_nth]=(typedArrayCell)val;
		slim_handle_unlock(harraybuf);
		slim_handle_unlock(harray);
		slim_handle_free(harray);
		arrayInfo->fcount=in_nth+1;
		arrayInfo->fbyteLength=arrayInfo->fcount*cellSize;		
	}
	slim_handle_unlock(harrayinfo);
}
#endif /*SLIM_CONFIG_USE_WEBGL*/
static TDOMObj
DOMUtil_SearchPluginArray(TDOMBindClass *in_bind_class, TScriptEngine in_engine, TDOMObj in_obj,
							slim_int in_mode, slim_int *inout_nth, slim_char *in_str)
{
	TNSPlugin *plugin;
	slim_pix pix;
	plugin = in_bind_class->fPlugin;
	pix = slim_pix_nil;
	if (in_mode == SLIM_DOM_SEARCH_MODE_NTH)
		pix = TNSPlugin_SearchPluginByIndex(plugin, *inout_nth);
	else if (in_mode == SLIM_DOM_SEARCH_MODE_NAME)
		pix = TNSPlugin_SearchPluginByName(plugin, in_str, slim_strlen(in_str));
	if (pix) {
		return DOMBind_CreateIndexedObj(in_bind_class, in_engine, in_obj,
										 pix, slim_true, SLIM_DOM0_IF_Plugin, slim_nil);
	}
	return TDOMObj_Nil;
}

static TDOMObj
DOMUtil_SearchPlugin(TDOMBind *in_bind, TScriptEngine in_engine, TDOMObj in_obj,
							slim_int in_mode, slim_int *inout_nth, slim_char *in_str)
{
	TNSPlugin *plugin;
	slim_pix pix, entry_pix, index;
	TScriptEngineClass *engine_class;
	TDOMBindEntry *entry;

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	plugin = in_bind->fClass->fPlugin;
	entry_pix = TDOMObj_GetBindPix(engine_class, in_obj);
	entry = TDOMBind_LocateEntry(in_bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_INDEXED_OBJECT);
	index = entry->fIndexedObj.fIndex;
	TDOMBind_UnlocateEntry(in_bind, entry_pix);

	pix = slim_pix_nil;
	if (in_mode == SLIM_DOM_SEARCH_MODE_NTH)
		pix = TNSPlugin_SearchMIMETypeByIndexOne(plugin, index, *inout_nth);
	else if (in_mode == SLIM_DOM_SEARCH_MODE_NAME)
		pix = TNSPlugin_SearchMIMETypeByTypeOne(plugin, index, in_str, slim_strlen(in_str));
	if (pix) {
		return DOMBind_CreateIndexedObj(in_bind->fClass, in_engine, in_obj,
										 pix, slim_true, SLIM_DOM0_IF_MimeType, slim_nil);
	}
	return TDOMObj_Nil;
}

static TDOMObj
DOMUtil_SearchMimeTypeArray(TDOMBindClass *in_bind_class, TScriptEngine in_engine, TDOMObj in_obj,
							slim_int in_mode, slim_int *inout_nth, slim_char *in_str)
{
	TNSPlugin *plugin;
	slim_pix pix;
	plugin = in_bind_class->fPlugin;
	pix = slim_pix_nil;
	if (in_mode == SLIM_DOM_SEARCH_MODE_NTH)
		pix = TNSPlugin_SearchMIMETypeByIndex(plugin, *inout_nth);
	else if (in_mode == SLIM_DOM_SEARCH_MODE_NAME)
		pix = TNSPlugin_SearchMIMETypeByType(plugin, in_str, slim_strlen(in_str));
	if (pix) {
		return DOMBind_CreateIndexedObj(in_bind_class, in_engine, in_obj,
										 pix, slim_true, SLIM_DOM0_IF_MimeType, slim_nil);
	}
	return TDOMObj_Nil;
}

slim_int
DOMUtil_StyleSheetListLength(TScriptEngine in_engine, TDOMObj in_obj, slim_int *out_length)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TPageDepot *depot;
	slim_pix pix, outline_pix;
	TPageStyle *page_style;
	slim_int length;

	length = 0;
	*out_length = 0;
	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc))
		return SLIM_E_OK;
	outline = TNetDoc_PageOutline(netdoc);
	depot = TNetDoc_PageDepot(netdoc);
	pix = TPageDepot_FirstChild(depot, depot->fPageStyleTree);
	while(pix != slim_pix_nil) {
		page_style = TPageDepot_LocateItem(depot, pix);
		if (TPageStyle_Source(page_style) == SLIM_PAGESTYLE_SRC_EMBEDDED ||
			TPageStyle_Source(page_style) == SLIM_PAGESTYLE_SRC_LINKED) {
			outline_pix = (slim_pix)page_style->fIdentifier;
			SLIM_TRACE_IF(outline_pix == slim_pix_nil);
			if (outline_pix != slim_pix_nil && TPageOutline_IsDOMReadableNode(outline, outline_pix)) {
				length++;
			}
		}
		TPageDepot_UnlocateItem(depot, pix);
		pix = TPageDepot_NextItem(depot, pix);
	}
	*out_length = length;
	return SLIM_E_OK;
}

slim_int
DOMUtil_StyleSheetListItem(TDOMBindClass *in_bind_class, TScriptEngine in_engine, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TPageDepot *depot;
	slim_pix pix, outline_pix;
	TPageStyle *page_style;
	slim_int index;

	if (in_index < 0)
		return SLIM_E_NOTFOUND;
	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc))
		return SLIM_E_NOTFOUND;
	index = 0;
	outline = TNetDoc_PageOutline(netdoc);
	depot = TNetDoc_PageDepot(netdoc);
	pix = TPageDepot_FirstChild(depot, depot->fPageStyleTree);
	while(pix != slim_pix_nil) {
		page_style = TPageDepot_LocateItem(depot, pix);
		if (TPageStyle_Source(page_style) == SLIM_PAGESTYLE_SRC_EMBEDDED ||
			TPageStyle_Source(page_style) == SLIM_PAGESTYLE_SRC_LINKED) {
			outline_pix = (slim_pix)page_style->fIdentifier;
			SLIM_TRACE_IF(outline_pix == slim_pix_nil);
			if (outline_pix != slim_pix_nil && TPageOutline_IsDOMReadableNode(outline, outline_pix)) {
				if (index == in_index) {
					TPageDepot_UnlocateItem(depot, pix);
					break;
				}
				index++;
			}
		}
		TPageDepot_UnlocateItem(depot, pix);
		pix = TPageDepot_NextItem(depot, pix);
	}
	if (pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}
	*out_obj = DOMBind_CreateIndexedObj(in_bind_class, in_engine, in_obj, pix, slim_true, SLIM_DOM2_IF_StyleSheet, slim_nil);
	if (TDOMObj_IsNil(*out_obj))
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static TDOMObj
DOMUtil_SearchWindow(TDOMBind *in_bind, TScriptEngine in_engine, TDOMObj in_obj,
					 slim_int in_mode, slim_int *inout_nth, slim_char *in_str)
{
	TScriptEngineClass *engine_class;
	TBrowserPaneTraverse trav;
	TBrowserPane *root, *pane, *found;
	slim_int length, dir;
	TDOMValue new_window;

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if (!TDOMObj_GetPane(engine_class, in_obj, &root)) {
		return TDOMObj_Nil;
	}
	length = 0;

	found = slim_nil;
	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	/* if MODE_NTH, first Child should be NOT nill */
	if ((in_mode == SLIM_DOM_SEARCH_MODE_NTH) && root->fFirstChild) {
		while(sii_true) {
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
			if (TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP))
				break;
			if (dir == SLIM_DOWN) {
				if ((pane != root) && (pane->fPaneFlag & (SLIM_PANE_FRAMESET_ROOT | SLIM_PANE_IFRAME_PARENT)))
					TBrowserPaneTraverse_SkipDescendants(&trav);
			} else {
				/* UP */
				if (in_mode == SLIM_DOM_SEARCH_MODE_NTH) {
					/* do not take into acount nested frameset to length */
					if (!(pane->fPaneFlag & SLIM_PANE_FRAMESET_NEST)) {
						if (length == *inout_nth) {
							found = pane;
							break;
						}
						length++;
					}
				}
			}
		}
	} else if (in_mode == SLIM_DOM_SEARCH_MODE_NAME) {
		/* no frameset, 0 */
		TBrowserWindow *window;
		TFixedString name;
		window = root->fBrowserWindow;
		do {
			TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
			while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
				TBrowserPaneTraverse_Next(&trav, &pane, &dir);
				name = pane->fNameStr;
				if ((dir == SLIM_DOWN) && (pane != root) && name && (TFixedString_EqualCS(name, in_str))) {
					found = pane;
					break;
				}
			}
			window = window->fNext;
		} while (!found && window != root->fBrowserWindow);
	}

	if (found) {
		if (TDOMBind_CreateWindowObj(in_bind, in_engine, TDOMObj_Nil, &new_window, found,
									 slim_false /* not the first self window object */))
			return TDOMValue_GetObj(&new_window);
	}
	return TDOMObj_Nil;
}

slim_int
DOMUtil_GetFrameWindow(TDOMBind *in_bind, TScriptEngine in_engine, TNetDoc *in_netdoc, slim_pix in_tree_pix, slim_bool in_need_sop, TDOMValue *out_val)
{
	TPageDepot *depot;
	TPageOutline *outline;
	slim_pix pix;
	THTMLBox *box;
	THTMLElementInfo *element_info;
	TPageFrame *page_frame;
	TBrowserPane *frame_pane;
	TURLString target_url;
	slim_bool violate_sop, target_domain_override;
	TPageDepot *frame_depot;
	TPageDepotScriptEngine *engine;

	if (!out_val)
		return SLIM_E_OK;

	if (DOMUtil_IsWaitForEditor(in_netdoc, in_tree_pix)) {
		/* outline tree is ready, but editor tree is not ready yet */
		TScriptEngine_WouldBlock(in_engine);
		/* since editor tree is not ready, "undefined" will be return
		to advoid crash in JS engine */
		TDOMValue_SetUndefined(out_val);
		return SLIM_E_WOULDBLOCK;
	}
	outline = TNetDoc_PageOutline(in_netdoc);
	box = TPageOutline_LocateItem(outline, in_tree_pix);
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem*)box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_iframe:
	case SLIM_TKID_HTEL_frame:
		pix = box->uFrameElement.fPageFrame;
		break;
	default:
		pix = slim_pix_nil;
		break;
	}
	TPageOutline_UnlocateItem(outline, in_tree_pix);

	if (pix == slim_pix_nil) {
		TDOMValue_SetNull(out_val);
		return SLIM_E_OK;
	}
	depot = TNetDoc_PageDepot(in_netdoc);
	page_frame = TPageDepot_LocateItem(depot, pix);
	frame_pane = page_frame->fBrowserPane;
	TPageDepot_UnlocateItem(depot, pix);
	if (!frame_pane) {
		TDOMValue_SetNull(out_val);
		return SLIM_E_OK;
	}
	if (!TBrowserPane_IsStarted(frame_pane)) {
		SLIM_ASSERT(frame_pane->fContent == slim_nil);
		if (frame_pane->fNextContent == slim_nil) {
			SLIM_ASSERT(frame_pane->fParent->fPageDepot.fFlag & SLIM_DEPOT_STARTED);
			SLIM_ASSERT(frame_pane->fPageFramePix != slim_pix_nil);
			page_frame = TPageDepot_LocateItem(&(frame_pane->fParent->fPageDepot), frame_pane->fPageFramePix);
			if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_ONLOAD_DONE) {
				TDOMValue_SetNull(out_val);
				TPageDepot_UnlocateItem(&(frame_pane->fParent->fPageDepot), frame_pane->fPageFramePix);
				return SLIM_E_OK;
			}
			TPageDepot_UnlocateItem(&(frame_pane->fParent->fPageDepot), frame_pane->fPageFramePix);
		}
		/* wait for first content, if exists. */
		TScriptEngine_WouldBlock(in_engine);
		return SLIM_E_WOULDBLOCK;
	}
	SLIM_ASSERT_MSG(frame_pane->fContent != slim_nil, "It is unexpected that frame window has no content.");
	frame_depot = TBrowserPane_PageDepot(frame_pane);
	engine = TPageDepot_FindScriptEngine(frame_depot, SLIM_MIME_TEXT_JAVASCRIPT, slim_false);
	if (engine != slim_nil && engine->fContext != slim_nil && engine->fDOMBind.fSOPURL != slim_nil) {
		target_url = engine->fDOMBind.fSOPURL;
		target_domain_override = TDOMBind_IsDomainManualOverride(&engine->fDOMBind);
	} else {
		target_url = TContent_URL(frame_pane->fContent);
		target_domain_override = slim_false;
	}
	SLIM_ASSERT(target_url != slim_nil);

	if (in_need_sop) {
		if (frame_pane->fContent == slim_nil) {
			/* We prohibit getting frame window
			   that has no content */
			violate_sop = slim_true;
		} else {
			violate_sop = (!TScriptEngine_CheckSameOriginPolicyUS(in_engine, target_url, target_domain_override));
		}
		if (violate_sop) {
			TDOMValue_SetNull(out_val);
			return SLIM_E_OK;
		}
	}
	if (TURLString_IsAboutBlank(target_url) && !(TBrowserPane_PageOutline(frame_pane)->fFlag & SLIM_OUTLINE_DOCTREEREADY)) {
		/* In other browesr, opening iframe with not src attr is done without interruption.
		 * To make NFB compatible with other browsers,
		 * this code waits formatting of "about:blank" page.
		 */
		TScriptEngine_WouldBlock(in_engine);
		/* since outline tree is not ready, "undefined" will be return
			to advoid crash in JS engine */
		TDOMValue_SetUndefined(out_val);
		return SLIM_E_WOULDBLOCK;
	}
	if (!TDOMBind_CreateWindowObj(in_bind, in_engine, TDOMObj_Nil, out_val, frame_pane, slim_false /* not the first self window object */))
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static slim_int
DOMUtil_GetWindowProperty(TScriptEngine self, TDOMObj in_obj, jsbFString *in_prop_wchar, TFixedString in_prop, TDOMValue *out_val)
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TDOMBind *bind;
	slim_split_ss name_ss;
	TDOMObj obj;
	TBrowserPane *pane;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix start_pix, pix, frame_pix, found_pix, window_pix, list_pix, info_pix;
	slim_int iftype, tkid, src;
	TOutlineItem *item;
	TOutlineGroupedElemInfo *info;

	SLIM_INT_UNINITIALIZE(tkid);

	if (!TScriptEngine_CheckSameOriginPolicy(self, in_obj, slim_nil, SLIM_DOM_SOP_TYPE_GET)) {
		return SLIM_E_NOTFOUND;
	}

	engine_class = TScriptEngine_Class(self);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	TDOMObj_GetBindAndInterface(engine_class, in_obj, &bind, &iftype);

	if (DOMBind_FindMethodInfo(bind_class, iftype, in_prop_wchar, slim_nil)) {
		return SLIM_E_NOTFOUND;
	}

	if (!(bind_class->fFlag & SLIM_DOMBIND_DISABLE_XMLHTTPREQUEST)) {
		SLIM_SPLIT_SS_SET(name_ss, SLIM_T("XMLHttpRequest"), 14);
		if (TFixedString_EqualSS(in_prop, name_ss.s, name_ss.len)) {
			window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
			return DOMBind_NewXMLHttpRequest(bind_class, self, window_pix, out_val);
		}
	}
 	if (TFixedString_EqualSS(in_prop, SLIM_T("XSLTProcessor"), 13)) {
		if (out_val) {
			TDOMValue_SetBool(out_val, slim_true);
		}
 		return SLIM_E_OK;
 	}

	if (!TDOMObj_GetPane(engine_class, in_obj, &pane) || !TBrowserPane_IsStarted(pane)) {
		return SLIM_E_NOTFOUND;
	}

	netdoc = TBrowserPane_NetDoc(pane);
	/* Verify if DOM attribute/method are supported */
	if (!(netdoc->fFlag & SLIM_NETDOC_DOMHTML_SUPPORTED)) {
		return SLIM_E_NOTFOUND;
	}

	SLIM_SPLIT_SS_SET(name_ss, SLIM_T("Image"), 5);
	if (TFixedString_EqualSS(in_prop, name_ss.s, name_ss.len)) {
		if (out_val) {
			window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
			obj = DOMBind_NewMethodBind(self, bind_class, window_pix, SLIM_DOM0_IF_Window,
				TDOMObj_Nil, &bind_class->fNewImageProcInfo, slim_nil);
			if (TDOMObj_IsNil(obj)) {
				return SLIM_E_NOMEM;
			}
			TDOMValue_SetObj(out_val, engine_class, obj);
		}
		return SLIM_E_OK;
	}
	SLIM_SPLIT_SS_SET(name_ss, SLIM_T("Option"), 6);
	if (TFixedString_EqualSS(in_prop, name_ss.s, name_ss.len)) {
		if (out_val) {
			window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
			obj = DOMBind_NewMethodBind(self, bind_class, window_pix, SLIM_DOM0_IF_Window,
				TDOMObj_Nil, &bind_class->fNewOptionProcInfo, slim_nil);
			if (TDOMObj_IsNil(obj)) {
				return SLIM_E_NOMEM;
			}
			TDOMValue_SetObj(out_val, engine_class, obj);
		}
		return SLIM_E_OK;
	}

	outline = &netdoc->fPageOutline;
	start_pix = TPageOutline_Root(outline);
	if (TNetDoc_IsWaitForMutation(netdoc, start_pix)) {
		TScriptEngine_WouldBlock(self);
		return SLIM_E_WOULDBLOCK;
	}

	frame_pix = slim_pix_nil;
	found_pix = slim_pix_nil;
	list_pix = TPageOutline_FindNamedElemCSListByFS(outline, in_prop);
	if (list_pix != slim_pix_nil) {
		info_pix = slim_pix_nil;
		for (;;) {
			info_pix = TPageOutline_FindGroupedElemInfo(outline, list_pix, slim_true,
				info_pix, SLIM_OLGREL_SRC_ID|SLIM_OLGREL_SRC_NAME, SLIM_FLAG_NONE, &pix);
			if (info_pix == slim_pix_nil) {
				break;
			}
			SLIM_ASSERT(TPageOutline_ItemTypeID(outline, pix) == SLIM_OUTLINE_TYPEID_ELEMENT ||
				TPageOutline_ItemTypeID(outline, pix) == SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT);
			info = TPageOutline_LocateItem(outline, info_pix);
			src = info->fSrc;
			TPageOutline_UnlocateItem(outline, info_pix);
			if (src & SLIM_OLGREL_SRC_NAME) {
				item = TPageOutline_LocateItem(outline, pix);
				if (TPageOutline_IsDOMReadableItem(outline, item)) {
					tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
					switch (tkid) {
					case SLIM_TKID_HTEL_frame:
					case SLIM_TKID_HTEL_iframe:
						/* last frame/iframe from the list */
						frame_pix = pix;
						break;
					case SLIM_TKID_HTEL_applet:
					case SLIM_TKID_HTEL_embed:
					case SLIM_TKID_HTEL_form:
					case SLIM_TKID_HTEL_img:
					case SLIM_TKID_HTEL_image:
#ifdef SLIM_CONFIG_USE_CANVAS
					case SLIM_TKID_HTEL_canvas:
#endif /* SLIM_CONFIG_USE_CANVAS */
					case SLIM_TKID_HTEL_object:
					case SLIM_TKID_HTEL_a:
					case SLIM_TKID_HTEL_button:
					case SLIM_TKID_HTEL_input:
					case SLIM_TKID_HTEL_map:
					case SLIM_TKID_HTEL_meta:
					case SLIM_TKID_HTEL_param:
					case SLIM_TKID_HTEL_select:
					case SLIM_TKID_HTEL_textarea:
						if (found_pix == slim_pix_nil) {
							/* first object from the list */
							found_pix = pix;
						}
						break;
					}
				}
				TPageOutline_UnlocateItem(outline, pix);
			} else if (src & SLIM_OLGREL_SRC_ID) {
				item = TPageOutline_LocateItem(outline, pix);
				if (TPageOutline_IsDOMReadableItem(outline, item)) {
					tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
					if (tkid == SLIM_TKID_HTEL_frame || tkid == SLIM_TKID_HTEL_iframe) {
						/* last frame/iframe from the list */
						frame_pix = pix;
					} else {
						if (found_pix == slim_pix_nil) {
							/* first object from the list */
							found_pix = pix;
						}
					}
				}
				TPageOutline_UnlocateItem(outline, pix);
			} else {
				SLIM_ASSERT(slim_false);
			}
		}
	}

	if (frame_pix != slim_pix_nil) {
		/* return the last frame/iframe object */
		return DOMUtil_GetFrameWindow(bind, self, netdoc, frame_pix, slim_false, out_val);
	} else if (found_pix != slim_pix_nil) {
		/* return the first object */
		if (out_val) {
			window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
			obj = DOMBind_CreateNodeObj(bind_class, self, window_pix, found_pix,
				SLIM_DOM_READWRITE, -1 /* auto supply */, out_val);
			if (TDOMObj_IsNil(obj)) {
				return SLIM_E_NOMEM;
			}
		}
		return SLIM_E_OK;
	}

	/* found nothing */
	return SLIM_E_NOTFOUND;
}

static slim_int
DOMUtil_GetDocumentProperty(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *out_val)
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TDOMBind *bind;
	TDOMObj list, obj;
	slim_int err, length, nth, iftype2;
	slim_char *s;
	TNetDoc *netdoc;
	slim_pix tree_pix, window_pix, entry_pix;
	TDOMBindEntry *entry;

	if (!TScriptEngine_CheckSameOriginPolicy(self, in_obj, &SLIM_TOKEN_DOM1M_getElementsByName->fBase, SLIM_DOM_SOP_TYPE_METHOD))
		return SLIM_E_NOTFOUND;

	engine_class = TScriptEngine_Class(self);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);

	/* do getElementsByName(str) and find item */
	s = TFixedString_Lock(in_prop);
	list = DOMBind_CreateComplexList(bind_class, self, in_obj,
									  &SLIM_TOKEN_DOM1A_document->fBase,
									  s, SLIM_DOM_READWRITE, slim_false, SLIM_DOM1_IF_NodeList, slim_nil);
	TFixedString_Unlock(in_prop);
	if (!list) {
		return SLIM_E_NOMEM;
	}
	err = DOMUtil_SearchNodeList(self, list, SLIM_DOM_SEARCH_MODE_LENGTH, &length, slim_nil, slim_nil);
	if (err != SLIM_E_OK)
		return err;

	if (length > 1) {
		/* If threre are two or more nodes found, return as a NodeList */
		if (out_val) {
			TDOMValue_SetObj(out_val, engine_class, list);
		}
		return SLIM_E_OK;
	}
	if (length > 0) {
		/* If there is only one nodes found, return the element or window */
		nth = 0;
		err = DOMUtil_SearchNodeList(self, list, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil, &obj);
		if (err != SLIM_E_OK)
			return err;
		if (obj) {
			iftype2 = TDOMObj_GetInterface(engine_class, obj);
			switch (iftype2) {
			case SLIM_DOM1_IF_HTMLAppletElement:
			case SLIM_DOM1_IF_HTMLEmbedElement:
			case SLIM_DOM1_IF_HTMLFormElement:
			case SLIM_DOM1_IF_HTMLImageElement:
			case SLIM_DOM1_IF_HTMLCanvasElement:
			case SLIM_DOM1_IF_HTMLObjectElement:
				if (out_val) {
					TDOMValue_SetObj(out_val, engine_class, obj);
				}
				return SLIM_E_OK;
			case SLIM_DOM1_IF_HTMLIFrameElement: /* IE compatibility */
				TDOMObj_GetNetDocPix(engine_class, obj, &netdoc, &tree_pix);
				err = DOMUtil_GetFrameWindow(TDOMObj_GetBind(engine_class, obj), self, netdoc, tree_pix, slim_false, out_val);
				return err;
			}
		}
		SLIM_ASSERT(slim_false);
	}
	/* do getElementById(str) and return it */
	TDOMObj_GetBindAndBindPix(engine_class, list, &bind, &entry_pix);
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST);
	tree_pix = entry->fComplexList.fFoundOutlinePixById;
	TDOMBind_UnlocateEntry(bind, entry_pix);
	if (tree_pix != slim_pix_nil) {
		window_pix = TDOMObj_GetWindowPix(engine_class, list);
		obj = DOMBind_CreateNodeObj(bind_class, self, window_pix, tree_pix, SLIM_DOM_READWRITE,
									 -1 /* auto supply */, slim_nil);
		if (obj) {
			if (out_val) {
				TDOMValue_SetObj(out_val, engine_class, obj);
			}
			return SLIM_E_OK;
		}
	}
	return SLIM_E_NOTFOUND;
}

static slim_int
DOMUtil_SearchFormElements(TDOMBindClass *in_bind_class, TScriptEngine self, TDOMObj in_form_obj, slim_char *in_name, TDOMObj *out_obj)
{
	TDOMObj list, obj, obj2;
	slim_int err, length;
	TToken *token;

	/* Try controls first */
	token = &SLIM_TOKEN_DOM1A_elements->fBase;
	for (;;) {
		/* form special case, search tree from FORM to _end_form */
		list = DOMBind_CreateComplexList(in_bind_class, self, in_form_obj, token,
			in_name, SLIM_DOM_READWRITE, slim_true, SLIM_DOM1_IF_HTMLCollection, slim_nil);
		if (TDOMObj_IsNil(list))
			return SLIM_E_NOMEM;

		/* get first item */
		length = 0;
		err = DOMUtil_SearchNodeList(self, list, SLIM_DOM_SEARCH_MODE_NTH, &length, slim_nil, &obj);
		if (err != SLIM_E_OK)
			return err;
		if (!TDOMObj_IsNil(obj)) {
			/* get second item */
			length = 1;
			err = DOMUtil_SearchNodeList(self, list, SLIM_DOM_SEARCH_MODE_NTH, &length, slim_nil, &obj2);
			if (err != SLIM_E_OK)
				return err;
			if (TDOMObj_IsNil(obj2)) {
				*out_obj = obj; /* length == 1 */
			} else {
				*out_obj = list; /* length > 1 */
			}
			return SLIM_E_OK;
		}
		/* length == 0 */

		if (token == &SLIM_TOKEN_DOM1A_elements->fBase)
			/* Then try images */
			token = &SLIM_TOKEN_DOM1A_action->fBase;
		else
			break;
	}
	
	return SLIM_E_NOTFOUND;
}

/* API */
slim_bool
DOMUtil_CheckExistenceGetSpecialCase(TScriptEngine self, TDOMObj in_obj, jsbFString *in_prop)
{
	slim_int err_internal;
	slim_bool success;
	err_internal = DOMUtil_GetSpecialCase(self, in_obj, in_prop, slim_nil);
	switch (err_internal)
	{
	case SLIM_E_OK:
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_IOSLEEP:
		success = slim_true;
		break;
	default:
		success = slim_false;
	}
	return success;
}

#define TFixedString_DeleteIfExist(str) { if (str) TFixedString_Delete(str); }

slim_int
DOMUtil_GetSpecialCase(TScriptEngine self, TDOMObj in_obj, jsbFString *in_prop, TDOMValue *out_val)
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TDOMBind *bind;
	TDOMObj obj, list, parent;
	TDOMBindEntry *entry;
	TDOMString str;
	slim_int nth, length, iftype, err, arch_charset, s_wchar_len, search_list_ret;
	slim_char *s=slim_nil, *out_s;
	slim_pix entry_pix;
	sii_wchar *s_wchar;
	TFixedString prop_arch;

	search_list_ret = SLIM_E_NOTFOUND;
	engine_class = TScriptEngine_Class(self);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	bind = TDOMObj_GetBind(engine_class, in_obj);
	obj = TDOMObj_Nil;

	arch_charset = DOMUtil_GetArchCharSet(engine_class);
	s_wchar = jsbFString_GetBuffer(in_prop);
	s_wchar_len = jsbFString_Length(in_prop);
	s = DOMUtil_NewArchCharSetSSFromUTF16SS(s_wchar, s_wchar_len, DOMUtil_ConvertCharSetToSII(arch_charset), &length);
	if (!s) {
		TScriptEngine_SetMemoryError(self);
		return SLIM_E_NOMEM;
	}
	nth = slim_ss_strtoi(s, length, &out_s, slim_nil, 0 /* auto detect */);
	prop_arch = slim_nil;

	err = SLIM_E_OK;
	/* associated member access */
	if (s != out_s && s + length == out_s) {
		/* if succes number parsing, number is specified */
		/* obj[num] -> obj.num -> obj.item(num) */
		switch (iftype) {
		case SLIM_DOM1_IF_NodeList:
		case SLIM_DOM1_IF_HTMLCollection:
		case SLIM_DOM1_IF_HTMLOptionsCollection:
			err = DOMUtil_SearchNodeList(self, in_obj, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil, &obj);
			search_list_ret = err;
			break;
		case SLIM_DOM1_IF_HTMLSelectElement:
			list = DOMBind_CreateSimpleList(bind_class, self, in_obj,
											 &SLIM_TOKEN_DOM1A_options->fBase, SLIM_TKNAM_HTEL_option,
											 SLIM_DOM_READWRITE, slim_true, SLIM_DOM1_IF_HTMLOptionsCollection, slim_nil);
			if (list) {
				err = DOMUtil_SearchNodeList(self, list, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil, &obj);
			}
			break;
		case SLIM_DOM1_IF_HTMLFormElement:
			list = DOMBind_CreateComplexList(bind_class, self, in_obj, &SLIM_TOKEN_DOM1A_elements->fBase,
											  slim_nil /* wild card */, SLIM_DOM_READWRITE, slim_true,
											  SLIM_DOM1_IF_HTMLCollection, slim_nil);
			if (list) {
				err = DOMUtil_SearchNodeList(self, list, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil, &obj);
			}
			break;
		case SLIM_DOM1_IF_NamedNodeMap:
			obj = DOMUtil_SearchNodeMap(self, in_obj, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil);
			break;
		case SLIM_DOM0_IF_MimeTypeArray:
			obj = DOMUtil_SearchMimeTypeArray(bind_class, self, in_obj, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil);
			break;
		case SLIM_DOM0_IF_PluginArray:
			obj = DOMUtil_SearchPluginArray(bind_class, self, in_obj, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil);
			break;
		case SLIM_DOM0_IF_Plugin:
			obj = DOMUtil_SearchPlugin(bind, self, in_obj, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil);
			break;
		case SLIM_DOM0_IF_WindowCollection:
		case SLIM_DOM0_IF_Window:
			obj = DOMUtil_SearchWindow(bind, self, in_obj, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil);
			break;
		case SLIM_DOM2_IF_StyleSheetList:
			err = DOMUtil_StyleSheetListItem(bind_class, self, in_obj, nth, &obj);
			if (err == SLIM_E_NOTFOUND) {
				obj = TDOMObj_Nil;
				/* SLIM_E_NOTFOUND is treated as an error */
			}
			break;
#ifdef SLIM_CONFIG_USE_WEBGL
		case SLIM_DOM712_IF_Float64Array:
			DOMUtil_DeleteArchCharSetSS(s);
			return DOMUtil_SearchFloat64Array(self,in_obj,nth,out_val);
		case SLIM_DOM712_IF_Float32Array:
			DOMUtil_DeleteArchCharSetSS(s);
			return DOMUtil_SearchFloat32Array(self,in_obj,nth,out_val);
		case SLIM_DOM712_IF_Uint32Array:
			DOMUtil_DeleteArchCharSetSS(s);
			return DOMUtil_SearchUint32Array(self,in_obj,nth,out_val);
		case SLIM_DOM712_IF_Int32Array:
			DOMUtil_DeleteArchCharSetSS(s);
			return DOMUtil_SearchInt32Array(self,in_obj,nth,out_val);
		case SLIM_DOM712_IF_Uint16Array:
			DOMUtil_DeleteArchCharSetSS(s);
			return DOMUtil_SearchUint16Array(self,in_obj,nth,out_val);
		case SLIM_DOM712_IF_Int16Array:
			DOMUtil_DeleteArchCharSetSS(s);
			return DOMUtil_SearchInt16Array(self,in_obj,nth,out_val);
		case SLIM_DOM712_IF_Uint8Array:
			DOMUtil_DeleteArchCharSetSS(s);
			return DOMUtil_SearchUint8Array(self,in_obj,nth,out_val);
		case SLIM_DOM712_IF_Int8Array:
			DOMUtil_DeleteArchCharSetSS(s);
			return DOMUtil_SearchInt8Array(self,in_obj,nth,out_val);
#endif /*SLIM_CONFIG_USE_WEBGL*/
#ifdef SLIM_CONFIG_USE_HBBTV
		case SLIM_DOM822_IF_ProgrammeCollection:
			OIPFProgrammeCollection_NewProgrammeInstance(self, in_obj, nth, &obj);
			break;
		case SLIM_DOM822_IF_ChannelList:
			OIPFChannelList_NewChannelInstance(self, in_obj, nth, &obj);
			break;
		case SLIM_DOM822_IF_AVComponentArray:
			OIPFAVComponentArray_NewAVComponentInstance(self, in_obj, nth, &obj);
			break;
		case SLIM_DOM822_IF_ParentalRatingCollection:
			OIPFParentalRatingCollection_NewParentalRatingInstance(self, in_obj, nth, &obj);
			break;
		case SLIM_DOM822_IF_ParentalRatingSchemeCollection:
			OIPFParentalRatingSchemeCollection_NewParentalRatingSchemeInstance(self, in_obj, nth, &obj);
			break;
		case SLIM_DOM822_IF_DownloadCollection:
			OIPFDownloadCollection_NewDownloadInstance(self, in_obj, nth, &obj);
			break;
		case SLIM_DOM822_IF_DRMControlInfoCollection:
			OIPFDRMControlInfoCollection_NewDRMControlInformationInstance(self, in_obj, nth, &obj);
			break;
#endif	
		}
	} else {
		/* if fail number parsing, name string is specified, do obj.namedItem(str), first try id, second try name */
		switch (iftype) {
		case SLIM_DOM1_IF_NodeList:
		case SLIM_DOM1_IF_HTMLCollection:
			/* check form.elements */
			entry_pix = TDOMObj_GetBindPix(engine_class, in_obj);
			parent = TDOMObj_Nil;
			entry = TDOMBind_LocateEntry(bind, entry_pix);
			if ((entry->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST) &&
				(entry->fComplexList.fToken == &SLIM_TOKEN_DOM1A_elements->fBase) &&
				(entry->fComplexList.fArg == slim_nil)) {
				parent = entry->fComplexList.fParent;
			}
			TDOMBind_UnlocateEntry(bind, entry_pix);
			if (!TDOMObj_IsNil(parent)) {
				err = DOMUtil_SearchFormElements(bind_class, self, parent, s, &obj);
				if (err == SLIM_E_NOTFOUND) {
					obj = TDOMObj_Nil;
					/* SLIM_E_NOTFOUND is treated as an error */
				}
				break;
			}
			/* fall through */
		case SLIM_DOM1_IF_HTMLOptionsCollection:
			err = DOMUtil_SearchNodeList(self, in_obj, SLIM_DOM_SEARCH_MODE_ID, slim_nil, s, &obj);
			if (err == SLIM_E_OK && !obj) {
				err = DOMUtil_SearchNodeList(self, in_obj, SLIM_DOM_SEARCH_MODE_NAME, slim_nil, s, &obj);
			}
			break;
		case SLIM_DOM1_IF_HTMLSelectElement:
			list = DOMBind_CreateSimpleList(bind_class, self, in_obj,
											 &SLIM_TOKEN_DOM1A_options->fBase, SLIM_TKNAM_HTEL_option, 
											 SLIM_DOM_READWRITE, slim_true, SLIM_DOM1_IF_HTMLOptionsCollection, slim_nil);
			if (list) {
				err = DOMUtil_SearchNodeList(self, list, SLIM_DOM_SEARCH_MODE_NAME, slim_nil, s, &obj);
			}
			break;
		case SLIM_DOM1_IF_HTMLFormElement:
			err = DOMUtil_SearchFormElements(bind_class, self, in_obj, s, &obj);
			if (err == SLIM_E_NOTFOUND) {
				obj = TDOMObj_Nil;
				/* SLIM_E_NOTFOUND is treated as an error */
			}
			break;
		case SLIM_DOM1_IF_NamedNodeMap:
			err = DOMUtil_GetNamedItem(self, in_obj, s, length, &obj);
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOMEM);
			break;
		case SLIM_DOM0_IF_MimeTypeArray:
			/* mime type name */
			obj = DOMUtil_SearchMimeTypeArray(bind_class, self, in_obj, SLIM_DOM_SEARCH_MODE_NAME, slim_nil, s);
			break;
		case SLIM_DOM0_IF_PluginArray:
			/* plugins[name] */
			obj = DOMUtil_SearchPluginArray(bind_class, self, in_obj, SLIM_DOM_SEARCH_MODE_NAME, slim_nil, s);
			break;
		case SLIM_DOM0_IF_Plugin:
			obj = DOMUtil_SearchPlugin(bind, self, in_obj, SLIM_DOM_SEARCH_MODE_NAME, slim_nil, s);
			break;
		case SLIM_DOM0_IF_WindowCollection:
			/* window[name] */
			obj = DOMUtil_SearchWindow(bind, self, in_obj, SLIM_DOM_SEARCH_MODE_NAME, slim_nil, s);
			break;
		case SLIM_DOM0_IF_Window:
			prop_arch = FixedString_NewSS(s, length);
			if (!prop_arch) {
				TScriptEngine_SetMemoryError(self);
				DOMUtil_DeleteArchCharSetSS(s);
				return SLIM_E_NOMEM;
			}
			err = DOMUtil_GetWindowProperty(self, in_obj, in_prop, prop_arch, out_val);
			if (err != SLIM_E_NOTFOUND) {
				TFixedString_Delete(prop_arch);
				DOMUtil_DeleteArchCharSetSS(s);
				return err;
			}
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
			err = SLIM_E_OK; /* Ugh!: Need to consider to append VK_* to window obj */
#else /* SLIM_CONFIG_CEA_2014_A_EXTENSION */
			/* SLIM_E_NOTFOUND is treated as an error */
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */
			break;
		case SLIM_DOM1_IF_HTMLDocument:
			prop_arch = FixedString_NewSS(s, length);
			if (!prop_arch) {
				TScriptEngine_SetMemoryError(self);
				DOMUtil_DeleteArchCharSetSS(s);
				return SLIM_E_NOMEM;
			}
			err = DOMUtil_GetDocumentProperty(self, in_obj, prop_arch, out_val);
			if (err != SLIM_E_NOTFOUND) {
				TFixedString_Delete(prop_arch);
				DOMUtil_DeleteArchCharSetSS(s);
				return err;
			}
			/* SLIM_E_NOTFOUND is treated as an error */
			break;
		}
	}
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOTFOUND || err == SLIM_E_WOULDBLOCK || err == SLIM_E_NOMEM);
		TFixedString_DeleteIfExist(prop_arch);
		DOMUtil_DeleteArchCharSetSS(s);
		return err;
	}
	if (!TDOMObj_IsNil(obj)) {
		TFixedString_DeleteIfExist(prop_arch);
		DOMUtil_DeleteArchCharSetSS(s);
		if (out_val) {
			TDOMValue_SetObj(out_val, engine_class, obj);
		}
		return SLIM_E_OK;
	}

	if (iftype == SLIM_DOM1_IF_HTMLObjectElement || iftype == SLIM_DOM1_IF_HTMLEmbedElement) {
		if (!prop_arch) {
			prop_arch = FixedString_NewSS(s, length);
			if (!prop_arch) {
				TScriptEngine_SetMemoryError(self);
				DOMUtil_DeleteArchCharSetSS(s);
				return SLIM_E_NOMEM;
			}
		}
		err = DOMBind_SearchNDCObject(bind, self, in_obj, prop_arch, out_val);
		if (err == SLIM_E_OK || err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP) {
			TFixedString_Delete(prop_arch);
			DOMUtil_DeleteArchCharSetSS(s);
			return err;
		}
	}

	/* special case defined by subclass */
	if (bind_class->fSpecialProc) {
		if (!prop_arch) {
			prop_arch = FixedString_NewSS(s, length);
			if (!prop_arch) {
				TScriptEngine_SetMemoryError(self);
				DOMUtil_DeleteArchCharSetSS(s);
				return SLIM_E_NOMEM;
			}
		}
		err = (*bind_class->fSpecialProc)(self, in_obj, prop_arch, out_val);
		TFixedString_Delete(prop_arch);
		prop_arch = slim_nil;
		switch (err) {
		case SLIM_E_OK:
			/* out_val should be set in fSpecialProc */
			DOMUtil_DeleteArchCharSetSS(s);
			return err;
		case SLIM_E_WOULDBLOCK:
			/* TScriptEngine_WouldBlock() should be called in fSpecialProc */
			DOMUtil_DeleteArchCharSetSS(s);
			return err;
		case SLIM_E_NOMEM:
			/* TScriptEngine_SetMemoryError() should be called in fSpecialProc */
			DOMUtil_DeleteArchCharSetSS(s);
			return err;
		default:
			break;
		}
	}
	TFixedString_DeleteIfExist(prop_arch);

	if (TScriptEngine_CheckSupportESMP(self)) {
		if (slim_ss_strcmp_ss(s, length, SLIM_T("version"), 7)) {
			DOMUtil_DeleteArchCharSetSS(s);
			if (out_val) {
				str = DOMString_NewSS(SLIM_T("1.1.1.1"), 7);
				if (!str) {
					TScriptEngine_SetMemoryError(self);
					return SLIM_E_NOMEM;
				}
				if (!TDOMValue_SetNewDOMString(self, out_val, str)) {
					SLIM_ASSERT(0); /* ugh!; */
					return SLIM_E_GENERIC;
				}
			}
			return SLIM_E_OK;
		}
	}
			
	DOMUtil_DeleteArchCharSetSS(s);
	if(out_val == slim_nil && search_list_ret == SLIM_E_OK && iftype == SLIM_DOM1_IF_HTMLOptionsCollection) {
		/* if called by DOMUtil_CheckExistenceGetSpecialCase(), return SLIM_E_OK */
		return SLIM_E_OK;
	}
	return SLIM_E_NOTFOUND;
}

static slim_pix
TPageOutline_FindPrevHTMLOption(TPageOutline *self, slim_pix in_pix, slim_pix in_root_pix)
{
	TPageOutlineTraverse trav;
	slim_pix pix;
	slim_int dir, tkid;
	TOutlineItem *item;

	if (in_pix == slim_pix_nil)
		TPageOutlineTraverse_Initialize(&trav, in_root_pix, SLIM_DOWN);
	else
		TPageOutlineTraverse_Initialize(&trav, in_pix, SLIM_UP);
	TPageOutlineTraverse_Prev(&trav, self, &pix, &dir);
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_root_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Prev(&trav, self, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageOutline_LocateItem(self, pix);
			tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
			TPageOutline_UnlocateItem(self, pix);
			if (tkid == SLIM_TKID_HTEL_option)
				return pix;
		}
	}
	return slim_pix_nil;
}

slim_int
DOMUtil_ChangeSelectLength(TScriptEngine in_engine, TDOMObj in_col_obj, slim_int in_new_length, TInvokerInfo *in_invoker)
{
	TDOMObj select_obj;
	TDOMBind *bind;
	TDOMBindEntry *entry;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int length, err, i;
	slim_pix outline_sel_pix, entry_pix, outline_start_pix, outline_end_pix, prev_pix;
	TNetDoc *netdoc;
	TPageOutline *outline;

	SLIM_PIX_UNINITIALIZE(outline_end_pix);

	/* first of all, check length */
	/* current length */
	err = DOMUtil_SearchNodeList(in_engine, in_col_obj, SLIM_DOM_SEARCH_MODE_LENGTH, &length, slim_nil, slim_nil);
	if (err != SLIM_E_OK)
		return err;
	TDOMObj_GetBindAndBindPix(engine_class, in_col_obj, &bind, &entry_pix);
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	select_obj = entry->fSimpleList.fParent;
	TDOMBind_UnlocateEntry(bind, entry_pix);

	TDOMObj_GetNetDocPix(engine_class, select_obj, &netdoc, &outline_sel_pix);
	outline = TNetDoc_PageOutline(netdoc);
	
#ifdef SLIM_CONFIG_DEBUG
	{
		slim_int len = 0;
		prev_pix = slim_pix_nil;
		for (;;) {
			prev_pix = TPageOutline_FindPrevHTMLOption(outline, prev_pix, outline_sel_pix);
			if (prev_pix == slim_pix_nil)
				break;
			len++;
		}
		SLIM_ASSERT(len == length);
	}
#endif
	if (length < in_new_length) {
		err = TNetDoc_AppendChildNode(netdoc, outline_sel_pix, slim_pix_nil, slim_pix_nil, in_invoker);
		if (err == SLIM_E_WOULDBLOCK)
			TScriptEngine_WouldBlock(in_engine);
		else if (err == SLIM_E_INVAL)
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		else if (err != SLIM_E_OK)
			TScriptEngine_SetMemoryError(in_engine);
		if (err != SLIM_E_OK)
			return err;
		/* grow list */
		outline_start_pix = outline_end_pix = slim_pix_nil;
		for (i = length; i < in_new_length; i++) {
			err = TNetDoc_CreateElement(netdoc, SLIM_T("option"), 6, SLIM_CHARSET_US_ASCII, &outline_end_pix);
			if (err != SLIM_E_OK) {
				SLIM_ASSERT(err == SLIM_E_NOMEM);
				TScriptEngine_SetMemoryError(in_engine);
				return SLIM_E_NOMEM;
			}
			if (outline_start_pix == slim_pix_nil)
				outline_start_pix = outline_end_pix;
		}
		err = TNetDoc_AppendChildNode(netdoc, outline_sel_pix, outline_start_pix, outline_end_pix, in_invoker);
		if (err == SLIM_E_WOULDBLOCK)
			TScriptEngine_WouldBlock(in_engine);
		else if (err == SLIM_E_INVAL)
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		else if (err != SLIM_E_OK)
			TScriptEngine_SetMemoryError(in_engine);
		return err;
	} else if (length > in_new_length && in_new_length >= 0) {
		outline_start_pix = slim_pix_nil;
		outline_end_pix = slim_pix_nil;
		while(length > in_new_length) {
			prev_pix = TPageOutline_FindPrevHTMLOption(outline, outline_start_pix, outline_sel_pix);
			SLIM_ASSERT(prev_pix != slim_pix_nil);
			if (outline_end_pix == slim_pix_nil) {
				outline_end_pix = prev_pix;
			} else {
				if (prev_pix != TPageOutline_PrevItem(outline, outline_start_pix))
					break;
			}
			outline_start_pix = prev_pix;
			length--;
		}
		err = TNetDoc_RemoveChildNode(netdoc, TPageOutline_ParentItem(outline, outline_start_pix),
									  outline_start_pix, outline_end_pix, in_invoker);
		if (err == SLIM_E_WOULDBLOCK)
			TScriptEngine_WouldBlock(in_engine);
		else if (err == SLIM_E_INVAL)
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		else if (err != SLIM_E_OK)
			TScriptEngine_SetMemoryError(in_engine);
		if (err != SLIM_E_OK)
			return err;
		if (length > in_new_length) {
			TScriptEngine_WouldBlock(in_engine);
			return SLIM_E_WOULDBLOCK;
		}
		return SLIM_E_OK;
	} else {
		return SLIM_E_OK;
	}
}

static slim_int
TDOMUtil_ReplaceOptionElement(TScriptEngine in_engine, TDOMObj in_options, slim_int in_nth, TDOMValue *in_val, TInvokerInfo *in_invoker)
{
	TDOMObj obj, value_obj, select_obj;
	slim_pix tree_pix, parent_pix, value_pix, entry_pix, select_pix;
	TNetDoc *obj_netdoc, *value_netdoc, *select_netdoc;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindEntry *entry;
	slim_int err;

	if (!in_val)
		return SLIM_E_OK;

	if (TDOMValue_IsNull(in_val) || TDOMValue_IsUndefined(in_val)) {
		value_netdoc = slim_nil;
		value_pix = slim_pix_nil;
	} else if (!TDOMValue_IsObj(in_val)) {
		return SLIM_E_OK;
	} else {
		value_obj = TDOMValue_GetObj(in_val);
		if (!TDOMObj_IsDOMObj(engine_class, value_obj) ||
			TDOMObj_GetInterface(engine_class, value_obj) != SLIM_DOM1_IF_HTMLOptionElement)
			return SLIM_E_OK;
		TDOMObj_GetNetDocPix(engine_class, value_obj, &value_netdoc, &value_pix);
	}

	err = DOMUtil_SearchNodeList(in_engine, in_options, SLIM_DOM_SEARCH_MODE_NTH, &in_nth, slim_nil, &obj);
	if (err != SLIM_E_OK)
		return err;
	if (obj) {
		TDOMObj_GetNetDocPix(engine_class, obj, &obj_netdoc, &tree_pix);
		parent_pix = TPageOutline_ParentItem(&obj_netdoc->fPageOutline, tree_pix);
		if (value_pix == slim_pix_nil) {
			/* remove node */
			err = TNetDoc_RemoveChildNode(obj_netdoc, parent_pix, tree_pix, tree_pix, in_invoker);
			if (err == SLIM_E_WOULDBLOCK) {
				TScriptEngine_WouldBlock(in_engine);
			}
		} else if (value_netdoc == obj_netdoc) {
			/* replace obj */
			err = TNetDoc_ReplaceChildNode(obj_netdoc, parent_pix, value_pix, value_pix, tree_pix, in_invoker);
			if (err == SLIM_E_WOULDBLOCK) {
				TScriptEngine_WouldBlock(in_engine);
			}
		} else {
			SLIM_DP(("not yet implemented"));
		}
	} else {
		/* Ugh!: expand select */
		if (value_pix != slim_pix_nil) {
			TDOMBind *bind;
			TDOMObj_GetBindAndBindPix(engine_class, in_options, &bind, &entry_pix);
			entry = TDOMBind_LockEntry(bind, entry_pix);
			SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
			select_obj = entry->fSimpleList.fParent;
			TDOMBind_UnlockEntry(bind, entry_pix);
			TDOMObj_GetNetDocPix(engine_class, select_obj, &select_netdoc, &select_pix);
			if (select_netdoc == value_netdoc) {
				err = TNetDoc_AppendChildNode(value_netdoc, select_pix, value_pix, value_pix, in_invoker);
				if (err == SLIM_E_WOULDBLOCK) {
					TScriptEngine_WouldBlock(in_engine);
				}
			} else {
				SLIM_DP(("not yet implemented"));
			}
		}
	}
	return SLIM_E_OK;
}

slim_bool
DOMUtil_Replace_Attr(TScriptEngine in_engine, TDOMObj in_obj, jsbFString *in_prop, TDOMValue in_val)
{
	jsbFThread *thrd;
	jsbFString *propname;
	jsbFObject *o;
	jsFOwnPropertyRef ownpropref;
	jsFPropertyRef_EError err_ref;
	sii_bool err_add;

	thrd = sii_reint_cast(jsbFThread *, in_engine->fThread);
	o = iTJSObject_CellObject(in_obj);
	propname = in_prop;
	/* make FixedString that never be adapted for LocalGC. */
	if (!jsFCellString_IsFixedString(propname))
		propname = jsFState_NewCellFixedStringFCS(thrd, in_prop);
	if (!propname) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}
	err_ref = jsFCellObject_GetOwnRefK(o, thrd, jsFValue_ValueOfString(propname), &ownpropref);
	if (err_ref == jsFPropertyRef_E_FATAL) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}
	SLIM_ASSERT(err_ref == jsFPropertyRef_E_NOTFOUND);
	err_add = (*ownpropref.v->put)(&ownpropref, thrd, o, in_val, SII_FLAG_NONE);
	if (!err_add) {
		TScriptEngine_SetMemoryError(in_engine);
	}
	return sii_reint_cast(slim_bool, err_add);
}

slim_int
DOMUtil_SetSpecialCaseX(TScriptEngine self, TDOMObj in_obj, jsbFString *in_prop, TDOMValue *in_val, slim_bool in_set_DC)
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TDOMObj list;
	slim_int nth, length, iftype, err, arch_charset, prop_wchar_len;
	slim_char *s, *out_s;
#ifdef SLIM_CONFIG_DEBUG
	TDOMObj parent;
	TToken *method;
#endif
	slim_bool valid_number;
	TInvokerInfo invoker;
    sii_wchar *s_wchar;
	TDOMBind *bind;
	TFixedString prop_arch;

	engine_class = TScriptEngine_Class(self);
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	if (iftype == SLIM_DOM0_IF_Window) {
		if (in_val) {
			if (!DOMUtil_Replace_Attr(self, in_obj, in_prop, *in_val)) {
				return SLIM_E_NOMEM;
			}
		}
		return SLIM_E_OK;
	}

    arch_charset = DOMUtil_GetArchCharSet(engine_class);
    s_wchar = jsbFString_GetBuffer(in_prop);
    prop_wchar_len = jsbFString_Length(in_prop);
    s = DOMUtil_NewArchCharSetSSFromUTF16SS(s_wchar, prop_wchar_len, DOMUtil_ConvertCharSetToSII(arch_charset), &length);
    if (!s) {
		TScriptEngine_SetMemoryError(self);
        return SLIM_E_NOMEM;
    }
	nth = slim_ss_strtoi(s, length, &out_s, slim_nil, 0 /* auto detect */);
	valid_number = (s != out_s && s + length == out_s);

	/* associated member access */
	if (valid_number) {
		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		/* if succes number parsing, number is specified */
		/* obj[num] -> obj.num -> obj.item(num) */
		switch (iftype) {
		case SLIM_DOM1_IF_HTMLOptionsCollection:
#ifdef SLIM_CONFIG_DEBUG
			TDOMObj_GetListNodeObj(engine_class, in_obj, &parent, &method);
			SLIM_ASSERT(method == (TToken*)SLIM_TOKEN_DOM1A_options);
#endif
			TScriptEngine_DetermineInvoker(self, in_obj, &invoker);
			err = TDOMUtil_ReplaceOptionElement(self, in_obj, nth, in_val, &invoker);
			break;
		case SLIM_DOM1_IF_HTMLSelectElement:
			if (!in_val) {
				err = SLIM_E_OK;
				break;
			}
			list = DOMBind_CreateSimpleList(bind_class, self, in_obj,
											 &SLIM_TOKEN_DOM1A_options->fBase, SLIM_TKNAM_HTEL_option,
											 SLIM_DOM_READWRITE, slim_true, SLIM_DOM1_IF_HTMLOptionsCollection, slim_nil);
			if (list) {
				TScriptEngine_DetermineInvoker(self, in_obj, &invoker);
				err = TDOMUtil_ReplaceOptionElement(self, list, nth, in_val, &invoker);
			} else {
				err = SLIM_E_GENERIC;
			}
			break;
#ifdef SLIM_CONFIG_USE_WEBGL
		case SLIM_DOM712_IF_Float64Array:
			{
				if (in_val)
				{
					DOMUtil_SetFloat64Array(self,in_obj,nth,in_val);
				}
			}
			err = SLIM_E_OK;
			break;
		case SLIM_DOM712_IF_Float32Array:
			{
				if (in_val)
				{
					DOMUtil_SetFloat32Array(self,in_obj,nth,in_val);
				}
			}
			err = SLIM_E_OK;
			break;
		case SLIM_DOM712_IF_Uint32Array:
			{
				if (in_val)
				{
					DOMUtil_SetUint32Array(self,in_obj,nth,in_val);
				}
			}
			err = SLIM_E_OK;
			break;
		case SLIM_DOM712_IF_Int32Array:
			{
				if (in_val)
				{
					DOMUtil_SetInt32Array(self,in_obj,nth,in_val);
				}
			}
			err = SLIM_E_OK;
			break;
		case SLIM_DOM712_IF_Uint16Array:
			{
				if (in_val)
				{
					DOMUtil_SetUint16Array(self,in_obj,nth,in_val);
				}
			}
			err = SLIM_E_OK;
			break;
		case SLIM_DOM712_IF_Int16Array:
			{
				if (in_val)
				{
					DOMUtil_SetInt16Array(self,in_obj,nth,in_val);
				}
			}
			err = SLIM_E_OK;
			break;
		case SLIM_DOM712_IF_Uint8Array:
			{
				if (in_val)
				{
					DOMUtil_SetUint8Array(self,in_obj,nth,in_val);
				}
			}
			err = SLIM_E_OK;
			break;
		case SLIM_DOM712_IF_Int8Array:
			{
				if (in_val)
				{
					DOMUtil_SetInt8Array(self,in_obj,nth,in_val);
				}
			}
			err = SLIM_E_OK;
			break;
#endif /*SLIM_CONFIG_USE_WEBGL*/
		default:
			err = SLIM_E_NOTFOUND;
			break;
		}
	} else {
		err = SLIM_E_NOTFOUND;
	}

	if(err == SLIM_E_NOTFOUND && in_set_DC) {
		/* check plug-in */
		if (iftype == SLIM_DOM1_IF_HTMLObjectElement || iftype == SLIM_DOM1_IF_HTMLEmbedElement) {
			prop_arch = FixedString_NewSS(s, length);
			if (!prop_arch) {
				DOMUtil_DeleteArchCharSetSS(s);
				TScriptEngine_SetMemoryError(self);
				return SLIM_E_NOMEM;
			}
			bind = TDOMObj_GetBind(engine_class, in_obj);
			err = DOMBind_SetNDCObject(bind, self, in_obj, prop_arch, in_val, slim_nil);
			if (err != SLIM_E_OK) {
				err = SLIM_E_NOTFOUND;
			}
			TFixedString_Delete(prop_arch);
		}
	}
	DOMUtil_DeleteArchCharSetSS(s);
	return err;
}

slim_int
DOMUtil_SearchNodeList(TScriptEngine in_engine, TDOMObj in_obj,
					   slim_int in_mode, slim_int *inout_nth, slim_char *in_str, TDOMObj *out_result)
{
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMBindEntry *entry;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TDOMObj result = TDOMObj_Nil;
	TScriptEngineClass *engine_class;
	slim_int err, update_nth;
	slim_int items = 0;
	slim_pix item_pix;
	TDOMBindListItem *item;
	slim_pix next;
	slim_bool found = slim_false, forward;
	slim_int off = 0, len = 0;
	slim_int ml_attr_flag;
	slim_char *str;
	slim_pix tree_pix;
	TOutlineItem *tree_item;

	SLIM_DP(("DOMUtil_SearchNodeList"));

	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = TDOMBind_LockEntry(bind, entry_pix);

	/* NodeList is SIMPLE LIST (method, parent, HTML token) or COMPLEX LIST (method, parent, query arg string) */
	SLIM_ASSERT((in_mode == SLIM_DOM_SEARCH_MODE_LENGTH) ||
				(in_mode == SLIM_DOM_SEARCH_MODE_NTH) ||
				(in_mode == SLIM_DOM_SEARCH_MODE_ID) ||
				(in_mode == SLIM_DOM_SEARCH_MODE_NAME) ||
				(in_mode == SLIM_DOM_SEARCH_MODE_OBJ));
	SLIM_ASSERT((TDOMObj_GetInterface(engine_class, in_obj) == SLIM_DOM1_IF_NodeList) || /* for Mozilla compatible */
				(TDOMObj_GetInterface(engine_class, in_obj) == SLIM_DOM1_IF_HTMLCollection) ||
				(TDOMObj_GetInterface(engine_class, in_obj) == SLIM_DOM1_IF_HTMLOptionsCollection));
#ifdef SLIM_CONFIG_DEBUG
	switch (entry->fBase.fType) {
	case SLIM_DOM_BIND_TYPE_SIMPLE_LIST:
		SLIM_ASSERT((entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1M_getElementsByTagName) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_all) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_childNodes) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_images) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_applets) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_links) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_forms) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_anchors) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_areas) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_embeds) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_options) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_tBodies) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_rows) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_cells) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_index) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_rowIndex) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_sectionRowIndex) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_cellIndex));
		break;
	case SLIM_DOM_BIND_TYPE_TAGNAME_LIST:
		SLIM_ASSERT((entry->fTagNameList.fToken == (TToken*)SLIM_TOKEN_DOM1M_getElementsByTagName) ||
			(entry->fTagNameList.fToken == (TToken*)SLIM_TOKEN_DOM1M_getElementsByTagNameNS));
		break;
	case SLIM_DOM_BIND_TYPE_COMPLEX_LIST:
		SLIM_ASSERT((entry->fComplexList.fToken == (TToken*)SLIM_TOKEN_DOM1M_getElementsByName) ||
					(entry->fComplexList.fToken == (TToken*)SLIM_TOKEN_DOM1M_getElementsByClassName) ||
					(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_children) ||
					(entry->fComplexList.fToken == (TToken*)SLIM_TOKEN_DOM1A_elements) ||
					(entry->fComplexList.fToken == (TToken*)SLIM_TOKEN_DOM1A_action) ||
					(entry->fComplexList.fToken == (TToken*)SLIM_TOKEN_DOM1A_document));
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
#endif
	
	if (!TDOMObj_GetNetDoc(engine_class, entry->fSimpleList.fParent, &netdoc)) {
		TDOMBind_UnlockEntry(bind, entry_pix);
		if (out_result) {
			*out_result = TDOMObj_Nil;
		}
		if (in_mode == SLIM_DOM_SEARCH_MODE_LENGTH) {
			*inout_nth = 0;
		}
		return SLIM_E_OK;
	}
	outline = TNetDoc_PageOutline(netdoc);
	
	if (in_mode == SLIM_DOM_SEARCH_MODE_NTH) {
		update_nth = *inout_nth;
	} else {
		update_nth = -1; /* update all node */
	}
	if (!TDOMObj_GCLock(engine_class, in_obj))
		return SLIM_E_NOMEM;
	err = DOMUtil_UpdateNodeList(bind, entry, in_engine, update_nth);
	TDOMObj_GCUnlock(engine_class, in_obj);
	if (err != SLIM_E_OK) {
		TDOMBind_UnlockEntry(bind, entry_pix);
		return err;
	}

	switch (in_mode) {
	case SLIM_DOM_SEARCH_MODE_NTH:
		if (*inout_nth == entry->fSimpleList.fRecentItem.fNth + 1) {
			item_pix = entry->fSimpleList.fRecentItem.fItem;
			items = entry->fSimpleList.fRecentItem.fNth;
			forward = slim_true;
		} else if (*inout_nth == 0) {
			item_pix = entry->fSimpleList.fFirstItem;
			items = 0;
			forward = slim_true;
		} else if (*inout_nth > (entry->fSimpleList.fLength >> 1)) {
			item_pix = entry->fSimpleList.fLastItem;
			items = entry->fSimpleList.fLength - 1;
			forward = slim_false;
		} else {
			item_pix = entry->fSimpleList.fFirstItem;
			items = 0;
			forward = slim_true;
		}

		if (forward) {
			while (item_pix != slim_pix_nil) {
				SLIM_ASSERT(inout_nth);
				if (items == *inout_nth) {
					item = TDOMBind_LocateListItem(bind, item_pix);
					result = item->fObj;
					TDOMBind_UnlocateListItem(bind, item_pix);
					*inout_nth = items;
					entry->fSimpleList.fRecentItem.fItem = item_pix;
					entry->fSimpleList.fRecentItem.fNth = items;
					break;
				}
				item = TDOMBind_LocateListItem(bind, item_pix);
				next = item->fNext;
				TDOMBind_UnlocateListItem(bind, item_pix);
				item_pix = next;
				items++;
			}
		} else {
			while (item_pix != slim_pix_nil) {
				SLIM_ASSERT(inout_nth);
				if (items == *inout_nth) {
					item = TDOMBind_LocateListItem(bind, item_pix);
					result = item->fObj;
					TDOMBind_UnlocateListItem(bind, item_pix);
					*inout_nth = items;
					entry->fSimpleList.fRecentItem.fItem = item_pix;
					entry->fSimpleList.fRecentItem.fNth = items;
					break;
				}
				item = TDOMBind_LocateListItem(bind, item_pix);
				next = item->fPrev;
				TDOMBind_UnlocateListItem(bind, item_pix);
				item_pix = next;
				items--;
			}
		}
		break;
	case SLIM_DOM_SEARCH_MODE_LENGTH:
		SLIM_ASSERT(inout_nth);
		*inout_nth = entry->fSimpleList.fLength;
		break;
	case SLIM_DOM_SEARCH_MODE_OBJ:
		item_pix = entry->fSimpleList.fFirstItem;
		while (item_pix != slim_pix_nil) {
			item = TDOMBind_LocateListItem(bind, item_pix);
			next = item->fNext;
			found = TDOMObj_IsEqual(item->fObj, (TDOMObj)in_str);
			if (found) {
				result = item->fObj;
				TDOMBind_UnlocateListItem(bind, item_pix);
				if (inout_nth) {
					*inout_nth = items;
				}
				break;
			}
			TDOMBind_UnlocateListItem(bind, item_pix);
			item_pix = next;
			items++;
		}
		break;
	case SLIM_DOM_SEARCH_MODE_NAME:
		item_pix = entry->fSimpleList.fFirstItem;
		ml_attr_flag = SLIM_MLAT_FLAG_NAME;
		while (item_pix != slim_pix_nil) {
			off = 0;
			len = 0;
			item = TDOMBind_LocateListItem(bind, item_pix);
			next = item->fNext;
			tree_pix = TDOMObj_GetTreePix(engine_class, item->fObj);
			tree_item = TPageOutline_LocateItem(outline, tree_pix);
			found = slim_false;
			if (TOutlineItem_IsHTMLElement(tree_item) &&
				TPageOutline_FindElemSpecialAttr(outline, tree_pix,
				ml_attr_flag, slim_nil, &off, &len, slim_nil, slim_nil)) {
				str = TPageOutline_LocateContentString(outline, off);
				found = slim_ss_streq_cs(str, len, in_str);
				TPageOutline_UnlocateContentString(outline);
			}
			TPageOutline_UnlocateItem(outline, tree_pix);
			if (found) {
				result = item->fObj;
				TDOMBind_UnlocateListItem(bind, item_pix);
				if (inout_nth) {
					*inout_nth = items;
				}
				break;
			}
			TDOMBind_UnlocateListItem(bind, item_pix);
			item_pix = next;
			items++;
		}
		break;
	case SLIM_DOM_SEARCH_MODE_ID:
		item_pix = entry->fSimpleList.fFirstItem;
		ml_attr_flag = SLIM_MLAT_FLAG_ID;
		while (item_pix != slim_pix_nil) {
			off = 0;
			len = 0;
			item = TDOMBind_LocateListItem(bind, item_pix);
			next = item->fNext;
			tree_pix = TDOMObj_GetTreePix(engine_class, item->fObj);
			tree_item = TPageOutline_LocateItem(outline, tree_pix);
			found = slim_false;
			if (TOutlineItem_IsHTMLElement(tree_item) &&
				TPageOutline_FindElemSpecialAttr(outline, tree_pix,
				ml_attr_flag, slim_nil, &off, &len, slim_nil, slim_nil)) {
				str = TPageOutline_LocateContentString(outline, off);
				found = slim_ss_streq_cs(str, len, in_str);
				TPageOutline_UnlocateContentString(outline);
			}
			TPageOutline_UnlocateItem(outline, tree_pix);
			if (found) {
				result = item->fObj;
				TDOMBind_UnlocateListItem(bind, item_pix);
				if (inout_nth) {
					*inout_nth = items;
				}
				break;
			}
			TDOMBind_UnlocateListItem(bind, item_pix);
			item_pix = next;
			items++;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		TDOMBind_UnlockEntry(bind, entry_pix);
		return SLIM_E_FOUND;
	}
	TDOMBind_UnlockEntry(bind, entry_pix);
	if (out_result) {
		*out_result = result;
	}
	return SLIM_E_OK;
}


slim_int
DOMUtil_SearchNodeFromHere(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_mode,
						   slim_char *in_attr_str, slim_int in_attr_len, slim_char *in_name_str, slim_int in_name_len, TDOMObj *out_obj)
{
	TDOMObj obj = TDOMObj_Nil;
	slim_pix window_pix, tree_pix, start_pix;
	slim_pix stop_pix;
	slim_int stop_dir;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TPageOutlineTraverse trav;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TBrowserPane *pane;

	engine_class = TScriptEngine_Class(in_engine);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &start_pix)) {
		if (out_obj)
			*out_obj = TDOMObj_Nil;
		return SLIM_E_OK;
	}
	if (TNetDoc_IsWaitForMutation(netdoc, start_pix)) {
		TScriptEngine_WouldBlock(in_engine);
		return SLIM_E_WOULDBLOCK;
	}
	if (!(netdoc->fFlag & (SLIM_NETDOC_DONE | SLIM_NETDOC_SCRIPT_RUNNING))) {
		pane = TNetDoc_BrowserPane(netdoc);
		SLIM_ASSERT(pane != slim_nil);
		if (pane == slim_nil) { /* For safety */
			if (out_obj)
				*out_obj = TDOMObj_Nil;
			return SLIM_E_OK;
		}
		if (pane->fPaneFlag & (SLIM_PANE_IFRAMEROOT|SLIM_PANE_FRAMESCHEMA_APPLIED)) {
			TScriptEngine_WouldBlock(in_engine);
			return SLIM_E_WOULDBLOCK;
		}
	}
	outline = TNetDoc_PageOutline(netdoc);
	TPageOutline_Readable(outline, &stop_pix, &stop_dir);
	TPageOutlineTraverse_Initialize(&trav, start_pix, SLIM_DOWN);
	tree_pix = DOMUtil_TraverseTreeFromHere(netdoc, in_engine, in_mode, &trav, slim_nil, start_pix, stop_pix, stop_dir,
											in_attr_str, in_attr_len, in_name_str, in_name_len);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	if (tree_pix)
		obj = DOMBind_CreateNodeObj(bind_class, in_engine, window_pix, tree_pix, SLIM_DOM_READWRITE,
									 -1 /* auto supply */, slim_nil);
	if (out_obj)
		*out_obj = obj;
	return SLIM_E_OK;
}

slim_int
DOMUtil_getElementById(TDOMBindClass *in_bind_class, TScriptEngine in_engine, TDOMObj in_obj,
	slim_char *in_value_str, slim_int in_value_len, TDOMObj *out_obj)
{
	TDOMObj obj;
	slim_pix window_pix, tree_pix, start_pix, list_pix, info_pix;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TScriptEngineClass *engine_class;
	slim_split_ss ss;

	SLIM_DP(("[lx] %03d.DOMUtil_getElementById(%s)", in_obj->fUserData1, in_value_str));

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &start_pix)) {
		return SLIM_E_NOTFOUND;
	}
	if (TNetDoc_IsRequestingReplaceElement(netdoc, (slim_opaque)in_engine)) {
		SLIM_DP(("wouldblock (%x).getElementById(%.*s)", start_pix, in_value_len, in_value_str));
		TScriptEngine_WouldBlock(in_engine);
		return SLIM_E_WOULDBLOCK;
	}
	if (TNetDoc_IsWaitForMutation(netdoc, start_pix)) {
		TScriptEngine_WouldBlock(in_engine);
		return SLIM_E_WOULDBLOCK;
	}
	outline = TNetDoc_PageOutline(netdoc);

	SLIM_SPLIT_SS_SET(ss, in_value_str, in_value_len);
	list_pix = TPageOutline_FindNamedElemCSListBySS(outline, &ss);
	if (list_pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}
	info_pix = slim_pix_nil;
	for (;;) {
		info_pix = TPageOutline_FindGroupedElemInfo(outline, list_pix, slim_true /* case sensitive */,
			info_pix, SLIM_OLGREL_SRC_ID, SLIM_FLAG_NONE, &tree_pix);
		if (info_pix == slim_pix_nil) {
			return SLIM_E_NOTFOUND;
		}
		if (TPageOutline_IsDOMReadableNode(outline, tree_pix)) {
			break;
		}
	}
	SLIM_ASSERT(tree_pix != slim_pix_nil);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	obj = DOMBind_CreateNodeObj(in_bind_class, in_engine, window_pix, tree_pix, SLIM_DOM_READWRITE,
								 -1 /* auto supply */, slim_nil);
	if (TDOMObj_IsNil(obj)) {
		return SLIM_E_NOMEM;
	}
	*out_obj = obj;
	return SLIM_E_OK;
}

TDOMObj
DOMUtil_SearchNodeMap(TScriptEngine in_engine, TDOMObj in_obj,
					  slim_int in_mode, slim_int *inout_nth, slim_char *in_name)
{
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMBindEntry *entry;
	TDOMObj result = TDOMObj_Nil;
	TScriptEngineClass *engine_class;

	SLIM_ASSERT((in_mode == SLIM_DOM_SEARCH_MODE_LENGTH) ||
				(in_mode == SLIM_DOM_SEARCH_MODE_NTH));
	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = TDOMBind_LockEntry(bind, entry_pix);
	/* NamedNodeMap is SIMPLE LIST (method, parent) */
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	SLIM_ASSERT((entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes) ||
				(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_entities) ||
				(entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_notations));
	if (entry->fSimpleList.fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes) {
		/* map of attributes */
		result = DOMUtil_SearchAttrNodeMap(bind, in_engine, &entry->fSimpleList, in_mode,
										   inout_nth, in_name);
	} else {
		/* N/A */
	}
	TDOMBind_UnlockEntry(bind, entry_pix);
	return result;
}


TDOMObj
DOMUtil_GetAttributeNode(TScriptEngine in_engine, TDOMObj in_obj, slim_char *in_name)
{
	TDOMObj obj;
	TDOMObj attr = TDOMObj_Nil;
	slim_int err;

	/* first, create attribute node map */
	obj = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
	if (obj) {
		/* search attribute */
		err = DOMUtil_GetNamedItem(in_engine, obj, in_name, slim_strlen(in_name), &attr);
		if (err != SLIM_E_OK)
			attr = TDOMObj_Nil;
	}
	return attr;
}

TDOMObj
DOMUtil_GetAttributeNodeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMString in_uri, TDOMString in_localname)
{
	TDOMObj obj;
	TDOMObj attr = TDOMObj_Nil;
	slim_int err;

	/* first, create attribute node map */
	obj = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
	if (obj) {
		/* search attribute */
		err = DOMUtil_GetNamedItemNS(in_engine, obj, in_uri, in_localname, &attr);
		if (err != SLIM_E_OK)
			attr = TDOMObj_Nil;
	}
	return attr;
}

TDOMString
DOMUtil_MakeAttributeNameAttrNode(TScriptEngine in_engine, TDOMObj in_obj)
{
	slim_pix entry_pix;
	TDOMBind *bind;
	TDOMBindEntry *entry;
	TFixedString prefix, name;
	TDOMString result;
	TDOMStringFormatCookie cookie;
	TScriptEngineClass *engine_class;
	slim_bool ok;

	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
	prefix = entry->fAttrNode.fPrefix;
	name = entry->fAttrNode.fLocalName;
	TDOMBind_UnlocateEntry(bind, entry_pix);
	if (prefix) {
		result = DOMString_NewSS(slim_nil, 0);
		if (!result) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_nil;
		}
		TJSString_StartFormat(result, &cookie);
		ok = TDOMString_FormatFS(result, &cookie, prefix) &&
			TDOMString_FormatChar(result, &cookie, SLIM_C(':')) &&
			TDOMString_FormatFS(result, &cookie, name);
		TDOMString_EndFormat(result, &cookie);
		if (!ok) {
			TDOMString_Delete(result);
			TScriptEngine_SetMemoryError(in_engine);
			return slim_nil;
		}
	} else {
		result = DOMString_NewFS(name);
		if (!result)
			TScriptEngine_SetMemoryError(in_engine);
	}
	return result;
}

slim_int
DOMUtil_SetAttrNodeValue(TScriptEngine in_engine, TDOMObj in_attr_obj, TDOMString in_value)
{
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMString new_val;
	TDOMBindEntry *entry;

	new_val = DOMString_NewDS(in_value);
	if (!new_val) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_GetBindAndBindPix(engine_class, in_attr_obj, &bind, &entry_pix);
	entry = TDOMBind_LockEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
	SLIM_ASSERT(entry->fAttrNode.fValue);
	TDOMString_Delete(entry->fAttrNode.fValue);
	entry->fAttrNode.fValue = new_val;
	TDOMBind_UnlockEntry(bind, entry_pix);
	return SLIM_E_OK;
}

/* set and get util */
/* REMARK if in_get == slim_true && inout_val == slim_nli, caller should free TDOMString */
TDOMString
DOMUtil_GetSetAttributeStrAttrNode(TScriptEngine in_engine, TDOMObj in_obj,
								   TDOMValue *inout_val, slim_bool in_get, slim_bool in_symbol)
{
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMBindEntry *entry;
	TDOMString result;
	TScriptEngineClass *engine_class;
	slim_char *s;

	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	result = bind->fEmptyDOMString;
	if (in_get) {
		/* find attribute, get value */
		entry = TDOMBind_LockEntry(bind, entry_pix);
		SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
		result = DOMString_NewCS(TDOMString_Lock(entry->fAttrNode.fValue));
		TDOMString_Unlock(entry->fAttrNode.fValue);
		
		TDOMBind_UnlockEntry(bind, entry_pix);

		/* capitalize first letter (if it is alpha) */
		/*
		  http://www.w3.org/TR/1998/REC-DOM-Level-1-19981001/level-one-html.html#ID-642250288,

		  The return value of an attribute that has a data type that is a
		  value list is always capitalized, independent of the case of the
		  value in the source document. For example, if the value of the
		  align attribute on a P element is "left" then it is returned as
		  "Left". For attributes with the CDATA data type, the case of the
		  return value is that given in the source document.
		*/
		if (result) {
			if (in_symbol) {
				s = TDOMString_Locate(result);
				/* Reduce slim_strlen. If the head is not 0, it is judged this character string exists. */
				if (s[0] != 0) {
					s[0] = (slim_char)slim_toupper(s[0]);
				}
				TDOMString_Unlocate(result);
			}
			if (inout_val) {
				if (!TDOMValue_SetNewDOMString(in_engine, inout_val, result)) {
					SLIM_ASSERT(0); /* ugh!; */
					return slim_nil;
				}
			}
		} else {
			TScriptEngine_SetMemoryError(in_engine);
		}
		return result;
	} else {
		TDOMString new_val;
		/*  set value */
		new_val = TDOMValue_MakeDOMString(in_engine, inout_val);
		if (!new_val) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_nil;
		}
		entry = TDOMBind_LockEntry(bind, entry_pix);
		SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
		SLIM_ASSERT(entry->fAttrNode.fValue);
		TDOMString_Delete(entry->fAttrNode.fValue);
		entry->fAttrNode.fValue = new_val;
		TDOMBind_UnlockEntry(bind, entry_pix);
		return slim_nil;
	}
}

TDOMString
DOMUtil_GetSetAttributeStr(TScriptEngine in_engine, TDOMObj in_obj, slim_char *in_name,
						   TDOMValue *inout_val, slim_bool in_get, slim_bool in_symbol)
{
	TDOMObj attr;
	/* first, create attribute node map */
	attr = DOMUtil_GetAttributeNode(in_engine, in_obj, in_name);

	if (in_get) {
		TDOMBind *bind;
		TDOMString result;

		bind = TScriptEngine_GetBind(in_engine);

		if (attr)
			return DOMUtil_GetSetAttributeStrAttrNode(in_engine, attr, inout_val, in_get, in_symbol);
		/* just return handle of attribute value string */
		result = DOMString_NewDS(bind->fEmptyDOMString);
		if (result) {
			if (inout_val)
				if (!TDOMValue_SetNewDOMString(in_engine, inout_val, result)) {
					SLIM_ASSERT(0); /* ugh!; */
					return slim_nil;
				}
		} else {
			if (inout_val) {
				TDOMValue_SetNull(inout_val);
			}
			TScriptEngine_SetMemoryError(in_engine);
		}
		return result;
	} else {
		/* first, create attribute node map */
		if (!attr) {
			/* create new attribute node */
			TDOMObj map;

			/* first, create attribute node map */
			map = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
			if (map) {
				TDOMBind *bind;
				slim_split_ss localname, value;
				slim_pix entry_pix, window_pix;
				TDOMObj parent_obj;
				TDOMBindEntry *entry;
				TScriptEngineClass *engine_class;
				TDOMBindClass *bind_class;

				engine_class = TScriptEngine_Class(in_engine);
				TDOMObj_GetBindAndBindPix(engine_class, map, &bind, &entry_pix);
				entry = TDOMBind_LockEntry(bind, entry_pix);
				parent_obj = entry->fSimpleList.fParent;
				bind_class = TScriptEngineClass_GetBindClass(engine_class);
				window_pix = TDOMObj_GetWindowPix(engine_class, parent_obj);
				SLIM_SPLIT_SS_SET(localname, in_name, slim_strlen(in_name));
				SLIM_SPLIT_SS_SET(value, slim_nil, 0);
				SLIM_ASSERT(parent_obj == in_obj);
				attr = DOMBind_CreateAttrNodeObj(bind_class, in_engine, window_pix, in_obj,
					slim_nil, slim_nil, &localname, &value, SLIM_FLAG_NONE, slim_nil);
				if (attr) {
					DOMUtil_ChainListItem(bind, entry, in_engine, attr);
				} else {
					TScriptEngine_SetMemoryError(in_engine);
				}
				TDOMBind_UnlockEntry(bind, entry_pix);
			}
		}
		if (attr)
			DOMUtil_GetSetAttributeStrAttrNode(in_engine, attr, inout_val, in_get, in_symbol);
		return slim_nil;
	}
}

static slim_int
DOMUtil_MakeAttributeString(TScriptEngine in_engine, TDOMObj in_obj, THTMLAttrInfo *in_token, TDOMString *out_value)
{
	TDOMObj attr;
	TDOMString value_string;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_int off, len;
	slim_char *str;
	slim_pix tree_pix;

	if (DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
		attr = DOMUtil_GetAttributeNode(in_engine, in_obj, HTMLAttrInfo_GetItemName(in_token->fBase.fID));
		if (!attr)
			return SLIM_E_NOTFOUND;
		value_string = DOMUtil_GetSetAttributeStrAttrNode(in_engine, attr, slim_nil, slim_true /* get */, slim_false);
		if (!value_string)
			return SLIM_E_NOMEM;
		*out_value = value_string;
		return SLIM_E_OK;
	} else {
		TDOMObj_GetNetDocPix(TScriptEngine_Class(in_engine), in_obj, &netdoc, &tree_pix);
		outline = TNetDoc_PageOutline(netdoc);
		if (!TPageOutline_FindHTMLElementAttributeByTKID(outline, tree_pix, in_token->fBase.fID, &off, &len))
			return SLIM_E_NOTFOUND;
		str = TPageOutline_LockContentString(outline, off);
		value_string = DOMString_NewSS(str, len);
		TPageOutline_UnlockContentString(outline);
		if (!value_string) {
			TScriptEngine_SetMemoryError(in_engine);
			return SLIM_E_NOMEM;
		}
		*out_value = value_string;
		return SLIM_E_OK;
	}
}

static slim_int
DOMUtil_HasAttribute(TScriptEngine in_engine, TDOMObj in_obj, THTMLAttrInfo *in_token)
{
	TDOMObj attr;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_int off, len;
	slim_pix tree_pix;

	if (DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
		attr = DOMUtil_GetAttributeNode(in_engine, in_obj, HTMLAttrInfo_GetItemName(in_token->fBase.fID));
		if (!attr)
			return SLIM_E_NOTFOUND;
		return SLIM_E_OK;
	} else {
		TDOMObj_GetNetDocPix(TScriptEngine_Class(in_engine), in_obj, &netdoc, &tree_pix);
		outline = TNetDoc_PageOutline(netdoc);
		if (!TPageOutline_FindHTMLElementAttributeByTKID(outline, tree_pix, in_token->fBase.fID, &off, &len))
			return SLIM_E_NOTFOUND;
		return SLIM_E_OK;
	}
}

slim_int
DOMUtil_GetSetAttributeStr2(TScriptEngine in_engine, TDOMObj in_obj, THTMLAttrInfo *in_token,
	TDOMValue *inout_val, slim_bool in_get, slim_bool in_symbol)
{
	slim_int err;
	TDOMString value_string;

	if (in_get) {
		err = DOMUtil_MakeAttributeString(in_engine, in_obj, in_token, &value_string);
		if (err != SLIM_E_OK) {
			TDOMBind *bind = TScriptEngine_GetBind(in_engine);
			if (err == SLIM_E_NOMEM) {
				TDOMValue_SetNull(inout_val);
				return SLIM_E_NOMEM;
			}
			SLIM_ASSERT(err == SLIM_E_NOTFOUND);
			if (!TDOMValue_SetDOMString(in_engine, inout_val, bind->fEmptyDOMString)) {
				SLIM_ASSERT(0); /* ugh!; */
				return SLIM_E_NOMEM;
			}
			return SLIM_E_OK;
		}
		if (!TDOMValue_SetNewDOMString(in_engine, inout_val, value_string)) {
			SLIM_ASSERT(0); /* ugh!; */
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;
	} else {
		err = DOMUtil_SetElementAttribute(in_engine, in_obj, SLIM_xxML_HTML, &in_token->fBase, inout_val);
		if (err != SLIM_E_NOTSUPPORTED && err != SLIM_E_OK)
			return err;
		if (err == SLIM_E_NOTSUPPORTED || DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
			DOMUtil_GetSetAttributeStr(in_engine, in_obj, HTMLAttrInfo_GetItemName(in_token->fBase.fID), inout_val, in_get, in_symbol);
		}
		return err;
	}
}

slim_int
DOMUtil_MakeAbsoluteURLDOMValue(TScriptEngine in_engine, TNetDoc *in_netdoc, slim_char *in_s, slim_int in_len, TDOMValue *out_val, slim_bool in_base)
{
	TDOMString result;
	slim_int err, scheme;
	TURLString base_url, new_url;
	TDOMBind *bind = TScriptEngine_GetBind(in_engine);

	if (in_base)
		base_url = TContent_URL(in_netdoc->fContent);
	else
		base_url = TNetDoc_BaseURL(in_netdoc);
	err = URLString_MakeAbsoluteURL(base_url, in_s, in_len,
		&in_netdoc->fClass->fBrowser->fURLSchemeInfoClass, &new_url, &scheme);
	if (err != SLIM_E_OK) {
		if (err == SLIM_E_NOMEM) {
			TDOMValue_SetNull(out_val);
			TScriptEngine_SetMemoryError(in_engine);
			return SLIM_E_NOMEM;
		} else {
			if (!TDOMValue_SetDOMString(in_engine, out_val, bind->fEmptyDOMString)) {
				SLIM_ASSERT(0); /* ugh!; */
				return SLIM_E_NOMEM;
			}
			return SLIM_E_OK;
		}
	}
	result = DOMString_NewUS(new_url);
	TURLString_Delete(new_url);
	if (!result) {
		TDOMValue_SetNull(out_val);
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	if (!TDOMValue_SetNewDOMString(in_engine, out_val, result)) {
		SLIM_ASSERT(0); /* ugh!; */
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

slim_int
DOMUtil_GetSetAttributeURL2(TScriptEngine in_engine, TDOMObj in_obj, THTMLAttrInfo *in_token,
	TDOMValue *inout_val, slim_bool in_get, slim_bool in_base)
{
	TDOMString value;
	TNetDoc *netdoc;
	slim_int err;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;

	if (in_get) {
		bind = TScriptEngine_GetBind(in_engine);
		err = DOMUtil_MakeAttributeString(in_engine, in_obj, in_token, &value);
		if (err != SLIM_E_OK) {
			if (err == SLIM_E_NOMEM) {
				TDOMValue_SetNull(inout_val);
				return SLIM_E_NOMEM;
			}
			SLIM_ASSERT(err == SLIM_E_NOTFOUND);
			if (!TDOMValue_SetDOMString(in_engine, inout_val, bind->fEmptyDOMString)) {
				SLIM_ASSERT(0); /* ugh!; */
				return SLIM_E_NOMEM;
			}
			return SLIM_E_OK;
		}
		engine_class = TScriptEngine_Class(in_engine);
		TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc);
		err = DOMUtil_MakeAbsoluteURLDOMValue(in_engine, netdoc, TDOMString_Lock(value), TDOMString_Length(value), inout_val, in_base);
		TDOMString_Unlock(value);
		TDOMString_Delete(value);
		return err;
	} else {
		return DOMUtil_GetSetAttributeStr2(in_engine, in_obj, in_token, inout_val, in_get, slim_false);
	}
}

slim_int
DOMUtil_GetSetAttributeInt(TScriptEngine in_engine, TDOMObj in_obj, slim_char *in_name,
						   TDOMValue *inout_val, slim_bool in_get)
{
	TDOMString str;
	/* unspecified attribute value. Mozilla compatible, IE returns 0 */
	slim_int result = -1;

	if (in_get) {
		str = DOMUtil_GetSetAttributeStr(in_engine, in_obj, in_name, slim_nil, in_get, slim_false);
		if (str) {
			slim_char *s;
			s = TDOMString_Locate(str);
			result = slim_ss_atoi(s, TDOMString_Length(str), slim_nil, slim_nil);
			TDOMString_Unlocate(str);
			TDOMString_Delete(str);
		}
		if (!TDOMValue_SetInt(in_engine, inout_val, result)) {
			SLIM_ASSERT(0); /* ugh!; how to handle ? */
		}
	} else {
		DOMUtil_GetSetAttributeStr(in_engine, in_obj, in_name, inout_val, in_get, slim_false);
	}
	return result;
}

slim_int
DOMUtil_GetSetAttributeInt2(TScriptEngine in_engine, TDOMObj in_obj, THTMLAttrInfo *in_token,
	TDOMValue *inout_val, slim_bool in_get)
{
	TDOMString str;
	slim_int err, result, len;
	slim_char *s;

	if (in_get) {
		err = DOMUtil_MakeAttributeString(in_engine, in_obj, in_token, &str);
		if (err != SLIM_E_OK) {
			if (err == SLIM_E_NOMEM)
				goto memory_err;
			SLIM_ASSERT(err == SLIM_E_NOTFOUND);
			if (TDOMValue_SetInt(in_engine, inout_val, 0))
				return SLIM_E_OK;
			else
				goto memory_err;
		}
		s = TDOMString_Locate(str);
		len = TDOMString_Length(str);
		result = slim_ss_atoi(s, len, slim_nil, slim_nil);
		TDOMString_Unlocate(str);
		TDOMString_Delete(str);
		if (TDOMValue_SetInt(in_engine, inout_val, result))
			return SLIM_E_OK;
		else
			goto memory_err;
	} else {
		return DOMUtil_GetSetAttributeStr2(in_engine, in_obj, in_token, inout_val, in_get, slim_false);
	}

memory_err:
	if (inout_val)
		TDOMValue_SetNull(inout_val);
	return SLIM_E_NOMEM;
}

slim_int
DOMUtil_GetSetAttributeExistence2(TScriptEngine in_engine, TDOMObj in_obj, THTMLAttrInfo *in_token,
	TDOMValue *inout_val, slim_bool in_get)
{
	slim_bool exist;
	slim_int err;
	TDOMValue value;
	TDOMObj map;

	if (in_get) {
		err = DOMUtil_HasAttribute(in_engine, in_obj, in_token);
		exist = (err == SLIM_E_OK);
		TDOMValue_SetBool(inout_val, exist);
		return SLIM_E_OK;
	} else {
		exist = TDOMValue_ToBoolean(inout_val);
		if (exist) {
			TDOMBind *bind = TScriptEngine_GetBind(in_engine);
			if (!TDOMValue_SetDOMString(in_engine, &value, bind->fEmptyDOMString)) {
				SLIM_ASSERT(0); /* ugh!; */
				return SLIM_E_NOMEM;
			}
			err = DOMUtil_GetSetAttributeStr2(in_engine, in_obj, in_token, &value, in_get, slim_false);
		} else {
			err = DOMUtil_RemoveElementAttribute(in_engine, in_obj, SLIM_xxML_HTML, &in_token->fBase);
			if (err != SLIM_E_NOTSUPPORTED && err != SLIM_E_OK)
				return err;
			if (err == SLIM_E_NOTSUPPORTED || DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
				map = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
				if (TDOMObj_IsNil(map))
					return SLIM_E_NOMEM;
				err = DOMUtil_RemoveNamedItem(in_engine, map, HTMLAttrInfo_GetItemName(in_token->fBase.fID), 
					HTMLAttrInfo_GetItemNameLen(in_token->fBase.fID), slim_nil);
			}
		}
		return err;
	}
}

slim_int
DOMUtil_GetSetAttributeColor2(TScriptEngine in_engine, TDOMObj in_obj, THTMLAttrInfo *in_token,
	TDOMValue *inout_val, slim_bool in_get)
{
	TDOMString value_string, result;
	TColor color;
	slim_int err, len;
	slim_char *s;
	slim_char buf[7];

	if (in_get) {
		err = DOMUtil_MakeAttributeString(in_engine, in_obj, in_token, &value_string);
		if (err != SLIM_E_OK) {
			if (err == SLIM_E_NOMEM) {
				TDOMValue_SetNull(inout_val);
				return SLIM_E_NOMEM;
			}
			SLIM_ASSERT(err == SLIM_E_NOTFOUND);
			color = SLIM_COLOR_BLACK;
		} else {
			s = TDOMString_Lock(value_string);
			len = TDOMString_Length(value_string);
			color = slim_www_read_html_color(s, len);
			TDOMString_Unlock(value_string);
			TDOMString_Delete(value_string);
			if (color == SLIM_COLOR_TRANSPARENT)
				color = SLIM_COLOR_BLACK;
		}
		buf[0] = SLIM_C('#');
		slim_format_uintX(&buf[1], SLIM_COLOR_PEEK_RED(color), 16, SLIM_C('0'), 2, slim_false);
		slim_format_uintX(&buf[3], SLIM_COLOR_PEEK_GREEN(color), 16, SLIM_C('0'), 2, slim_false);
		slim_format_uintX(&buf[5], SLIM_COLOR_PEEK_BLUE(color), 16, SLIM_C('0'), 2, slim_false);
		result = DOMString_NewSS(&buf[0], 7);
		if (!result) {
			TDOMValue_SetNull(inout_val);
			TScriptEngine_SetMemoryError(in_engine);
			return SLIM_E_NOMEM;
		}
		if (!TDOMValue_SetNewDOMString(in_engine, inout_val, result)) {
			SLIM_ASSERT(0); /* ugh!; */
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;
	} else {
		return DOMUtil_GetSetAttributeStr2(in_engine, in_obj, in_token, inout_val, in_get, slim_false);
	}
}

slim_int
DOMUtil_GetImageWidthHeightAttr(TScriptEngine in_engine, TDOMObj in_obj,
								slim_char *in_name, slim_bool in_width, TDOMValue *out_val)
{
	TDOMString str;
	slim_char *s;
	slim_int val = -1;
	slim_bool percent;

	str = DOMUtil_GetSetAttributeStr(in_engine, in_obj, in_name, slim_nil, slim_true, slim_false);
	if (str) {
		s = TDOMString_Locate(str);
		if (!slim_www_read_width_height(s, TDOMString_Length(str), slim_false, &val, &percent)) {
			val = -1;
		} else if (percent) {
			val = 0;
		}
		TDOMString_Unlocate(str);
		TDOMString_Delete(str);
	}
	if (val < 0) {
		TScriptEngineClass *engine_class;
		TNetDoc *netdoc;
		TPageOutline *outline;
		THTMLBox *box;
		TPageInclusion_Image *incl;
		slim_pix tree_pix, page_image_pix, image_incl_pix;

		engine_class = TScriptEngine_Class(in_engine);
		TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
		outline = TNetDoc_PageOutline(netdoc);
		box = TPageOutline_LocateItem(outline, tree_pix);
		page_image_pix = box->uImageElement.fPageImage;
		TPageOutline_UnlocateItem(outline, tree_pix);
		if (page_image_pix == slim_pix_nil) {
			val = 0;
		} else {
			image_incl_pix = TPageDepot_ParentItem(TNetDoc_PageDepot(netdoc), page_image_pix);
			incl = TPageDepot_LocateItem(TNetDoc_PageDepot(netdoc), image_incl_pix);
			val = in_width ? incl->fLogicalWidth : incl->fLogicalHeight;
			if (val < 0)
				val = 0;
			TPageDepot_UnlocateItem(TNetDoc_PageDepot(netdoc), image_incl_pix);
		}
	}
	if (!TDOMValue_SetInt(in_engine, out_val, val)) {
		SLIM_ASSERT(0); /* ugh!; how to handle it ? */
	}
	return val;
}

TDOMObj
DOMUtil_GetParentTaggedNode(TDOMBindClass *in_bind_class, TScriptEngine in_engine, TDOMObj in_obj,
							THTMLElementInfo *in_info, TDOMValue *out_val)
{
	/* find form node form in_obj upto root */
	slim_pix window_pix, tree_pix, root_pix;
	slim_bool found = slim_false;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TScriptEngineClass *engine_class;
	
	engine_class = TScriptEngine_Class(in_engine);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		if (out_val)
			TDOMValue_SetNull(out_val);
		return TDOMObj_Nil;
	}
	outline = TNetDoc_PageOutline(netdoc);
	root_pix = TPageOutline_Root(outline);
	tree_pix = TPageOutline_ParentItem(outline, tree_pix);
	while (tree_pix && (tree_pix != root_pix)) {
		TOutlineItem *item;
		item = TPageOutline_LocateItem(outline, tree_pix);
		if (TOutlineItem_IsHTMLElement(item)){
			if (TOutlineItem_GetHTMLElementInfo(item) == in_info) {
				found = slim_true;
				TPageOutline_UnlocateItem(outline, tree_pix);
				break;
			}
		}
		TPageOutline_UnlocateItem(outline, tree_pix);
		tree_pix = TPageOutline_ParentItem(outline, tree_pix);
	}
	
	if (out_val)
		TDOMValue_SetNull(out_val);
	if (found)
		return DOMBind_CreateNodeObj(in_bind_class, in_engine, window_pix, tree_pix,
									  SLIM_DOM_READWRITE, -1 /* auto supply */, out_val);
	return TDOMObj_Nil;
}

slim_bool
DOMUtil_GetChildTextNodeText(TScriptEngine in_engine, TDOMObj in_obj, TDOMValue *out_val)
{
	/* the first child of node should be text node */
	slim_pix tree_pix;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		TDOMValue_SetNull(out_val);
		return slim_true;
	}
	outline = TNetDoc_PageOutline(netdoc);
	tree_pix = TPageOutline_FirstChild(outline, tree_pix);
	if (tree_pix) {
		TDOMString str;
		TOutlineItem *item;
		slim_char *s;
		slim_int off, len;
		item = TPageOutline_LocateItem(outline, tree_pix);
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT);
		if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT) {
			off = item->uText.fOffset;
			len = item->uText.fLength;
		} else {
			off = len = 0;
		}
		TPageOutline_UnlocateItem(outline, tree_pix);
		s = TPageOutline_LockContentString(outline, off);
		str = DOMString_NewSS(s, len);
		TPageOutline_UnlockContentString(outline);
		if (str) {
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, str)) {
				SLIM_ASSERT(0); /* ugh! */
				return slim_false;
			}
			return slim_true;
		} else {
			TScriptEngine_SetMemoryError(in_engine);
			TDOMValue_SetUndefined(out_val);
			return slim_false;
		}
	}
	bind = TScriptEngine_GetBind(in_engine);
	if (!TDOMValue_SetDOMString(in_engine, out_val, bind->fEmptyDOMString)) {
		SLIM_ASSERT(0); /* ugh!; */
		return slim_false;
	}
	return slim_true;
}

struct TDepotTreeFrechOptGetSetValArg {
	TPageDepot *fDepot;
	TToken *fInfo;
	slim_bool fOK;
	TPageInputValue *fValue;
	slim_int fIndex;
	slim_bool fFound;
};

static slim_int
DepotTree_ForeachOpt_GetValue(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TPageInput_Option *option = (TPageInput_Option *)in_item;
	struct TDepotTreeFrechOptGetSetValArg *arg = (struct TDepotTreeFrechOptGetSetValArg *)in_arg;

	if(option->fControlType != SLIM_PAGEINPUT_OPTION) {
		return SLIM_FOREACH_E_CONTINUE;
	}

	arg->fOK = TPageDepot_GetInputValue(arg->fDepot, in_pix, arg->fValue);
	if(!arg->fOK) {
		return SLIM_FOREACH_E_BREAK;
	}

	SLIM_ASSERT(arg->fValue->fValueType == SLIM_PAGEINPUT_VALUE_SELECTED);
	if (!arg->fValue->u.fOption.fSelected) {
		return SLIM_FOREACH_E_CONTINUE;
	}
		
	if (arg->fInfo != (TToken*)SLIM_TOKEN_DOM1A_selectedIndex) {
		if (option->fDefaultValue) {
			arg->fValue->u.fText.fText = String_NewTS(option->fDefaultValue);
		} else if (option->fCDATA) {
			arg->fValue->u.fText.fText = String_NewTS(option->fCDATA);
		} else {
			arg->fValue->u.fText.fText = String_NewSS(slim_nil, 0);
		}
		if (arg->fValue->u.fText.fText) {
			arg->fValue->fValueType = SLIM_PAGEINPUT_VALUE_TEXT;
		} else {
			arg->fOK = slim_false;
		}
	}
	return SLIM_FOREACH_E_BREAK;
}

static slim_int
DepotTree_ForeachOpt_SetValue(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TPageInput_Option *option = (TPageInput_Option *)in_item;
	struct TDepotTreeFrechOptGetSetValArg *arg = (struct TDepotTreeFrechOptGetSetValArg *)in_arg;
	TPageInputValue tmpval;

	if(option->fControlType != SLIM_PAGEINPUT_OPTION)
		return SLIM_FOREACH_E_CONTINUE;

	tmpval.fValueType = SLIM_PAGEINPUT_VALUE_SELECTED;
	tmpval.u.fOption.fIndex = arg->fIndex;
	tmpval.u.fOption.fSelected = slim_false;
	arg->fIndex++;

	if (arg->fInfo == (TToken*)SLIM_TOKEN_DOM1A_selectedIndex) {
		SLIM_ASSERT(arg->fValue->fValueType == SLIM_PAGEINPUT_VALUE_SELECTED);
		if (arg->fValue->u.fOption.fIndex == tmpval.u.fOption.fIndex) {
			tmpval.u.fOption.fSelected = slim_true;
		}
	} else {
		SLIM_ASSERT(arg->fValue->fValueType == SLIM_PAGEINPUT_VALUE_TEXT);
		if (option->fDefaultValue &&
			TString_EqualTS(arg->fValue->u.fText.fText, option->fDefaultValue)) {
			tmpval.u.fOption.fSelected = slim_true;
		} else if (!option->fDefaultValue &&
			TString_EqualTS(arg->fValue->u.fText.fText, option->fCDATA)) {
			tmpval.u.fOption.fSelected = slim_true;
		}
	}
	if (arg->fFound) {
		tmpval.u.fOption.fSelected = slim_false;
	} else if (tmpval.u.fOption.fSelected) {
		arg->fFound = slim_true;
	}
	arg->fOK = TPageDepot_SetInputValue(arg->fDepot, in_pix, &tmpval);
	if (!arg->fOK) {
		return SLIM_FOREACH_E_BREAK;
	}
	return SLIM_FOREACH_E_CONTINUE;
}

void
DOMUtil_GetSetSelectValue(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
						 TToken *in_info, TDOMValue *out_val, slim_bool in_get)
{
	TPageDepot *depot;
	slim_pix input_pix, tree_pix, outline_opt_pix, depot_opt_pix;
	TPageInput *input;
	TPageInputValue value;
	slim_int type, err;
	TDOMString str;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	struct TDepotTreeFrechOptGetSetValArg arg;
	TNetDoc *netdoc;
	TPageOutline *outline;
	THTMLBox *box;

	/* access to TPageDepot */
	/* select.value or select.selectedIndex	*/
	engine_class = TScriptEngine_Class(in_engine);
	bind = TScriptEngine_GetBind(in_engine);
	err = TDOMObj_GetDepotInputPix2(engine_class, in_obj, &depot, &input_pix);
	if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
		SLIM_DP(("Depot pix of Document tree input element is nil!"));
		return;
	}

	/* check if <option> of depot is ready */
	TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
	outline = TNetDoc_PageOutline(netdoc);
	if (TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), tree_pix)) {
		outline_opt_pix = TPageOutline_FindPrevHTMLOption(outline, slim_pix_nil, tree_pix);
		if (outline_opt_pix != slim_pix_nil) {
			box = TPageOutline_LocateItem(outline, outline_opt_pix);
			depot_opt_pix = box->uInputElement.fPageInput;
			TPageOutline_UnlocateItem(outline, outline_opt_pix);
			if ((!(box->uElement.fBase.fFlag & SLIM_OUTLINEITEM_BY_SCRIPT)) && (depot_opt_pix == slim_pix_nil)) {
				TScriptEngine_WouldBlock(in_engine);
				return;
			}
		}
	}

	if (input_pix == slim_pix_nil) {
		if (in_get) {
			switch(in_info->fID) {
			case SLIM_TKID_DOM1A_selectedIndex:
				if (!TDOMValue_SetInt(in_engine, out_val, -1)) {
					SLIM_ASSERT(0); /* ugh!; */
					goto error_exit;
				}
				break;
			case SLIM_TKID_DOM1A_value:
				if (!TDOMValue_SetDOMString(in_engine, out_val, bind->fEmptyDOMString)) {
					SLIM_ASSERT(0); /* ugh!; */
					goto error_exit;
				}
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}
		}
		return;
	}

	input = TPageDepot_LocateItem(depot, input_pix);
	type = input->uCommon.fControlType;
	TPageDepot_UnlocateItem(depot, input_pix);
	SLIM_ASSERT(type == SLIM_PAGEINPUT_SELECT);

	TPageInputValue_Tidy(&value, slim_true);
	if (in_get) {
		slim_bool result = slim_false;
		/* The ordinal index of the selected option, starting from 0.
		   The value -1 is returned if no element is selected.
		   If multiple options are selected,
		   the index/value of the first selected option is returned */
		arg.fDepot = depot;
		arg.fOK = slim_true;
		arg.fValue = &value;
		arg.fInfo = in_info;
		arg.fIndex = 0;

		if (TDepotTree_Foreach1(&depot->fTree, input_pix, DepotTree_ForeachOpt_GetValue, (slim_opaque)&arg, slim_nil)) {
			result = arg.fOK;
		} else {
			/* there is no options */
			if (in_info->fID == SLIM_TKID_DOM1A_selectedIndex) {
				if (!TDOMValue_SetInt(in_engine, out_val, -1)) {
					SLIM_ASSERT(0); /* ugh!; */
					goto error_exit;
				}
			} else if (in_info->fID == SLIM_TKID_DOM1A_value) {
				if (!TDOMValue_SetDOMString(in_engine, out_val, bind->fEmptyDOMString)) {
					SLIM_ASSERT(0); /* ugh!; */
					goto error_exit;
				}
			}
			result = slim_false;
		}
		if (result) {
			if (value.fValueType == SLIM_PAGEINPUT_VALUE_SELECTED) {
				if (!TDOMValue_SetInt(in_engine, out_val, value.u.fOption.fIndex)) {
					SLIM_ASSERT(0); /* ugh!; */
					goto error_exit;
				}
			} else {
				str = DOMString_NewTS(value.u.fText.fText);
				if (str) {
					if (!TDOMValue_SetNewDOMString(in_engine, out_val, str)) {
						SLIM_ASSERT(0); /* ugh!; */
						goto error_exit;
					}
				} else {
					TDOMValue_SetUndefined(out_val);
					TScriptEngine_SetMemoryError(in_engine);
				}
			}
		}
	} else {
		/* put */
		if (in_info == (TToken*)SLIM_TOKEN_DOM1A_selectedIndex) {
			value.fValueType = SLIM_PAGEINPUT_VALUE_SELECTED;
			if (!TDOMValue_ToInt32(out_val, in_engine, &value.u.fOption.fIndex)) {
				TScriptEngine_SetMemoryError(in_engine);
				goto error_exit;
			}
			value.u.fOption.fSelected = slim_true;
		} else {
			value.fValueType = SLIM_PAGEINPUT_VALUE_TEXT;
			str = TDOMValue_ToDOMString(in_engine, out_val);
			if (str) {
				TString new_str;
				new_str = String_NewCS(TDOMString_Lock(str));
				TDOMString_Unlock(str);
				TDOMString_Delete(str);
				if (new_str) {
					value.u.fText.fText = new_str;
				} else {
					TScriptEngine_SetMemoryError(in_engine);
					goto error_exit;
				}
			} else {
				TScriptEngine_SetMemoryError(in_engine);
				goto error_exit;
			}
		}
		arg.fDepot = depot;
		arg.fOK = slim_true;
		arg.fValue = &value;
		arg.fInfo = in_info;
		arg.fIndex = 0;
		arg.fFound = slim_false;

		TDepotTree_Foreach1(&depot->fTree, input_pix, DepotTree_ForeachOpt_SetValue,
			(slim_opaque)&arg, slim_nil);
		TPageDepot_RememberInputValue(depot, input_pix);
	}
 error_exit:
	TPageInputValue_Tidy(&value, slim_false);
}

slim_int
DOMUtil_GetSetProgValue(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
						TDOMValue *inout_val, slim_bool in_get)
{
	TDOMString str;
	slim_char *s;
	slim_int err, len;
	slim_double dbl, dbl_max;

	if (in_get) {
		err = DOMUtil_MakeAttributeString(in_engine, in_obj, SLIM_TOKEN_HTAT_value, &str);
		if (err != SLIM_E_OK) {
			if (err == SLIM_E_NOMEM)
				goto memory_err;
			SLIM_ASSERT(err == SLIM_E_NOTFOUND);
			if (TDOMValue_SetDouble(in_engine, inout_val, 1.0))
				return SLIM_E_OK;
			else
				goto memory_err;
		}

		s = TDOMString_Lock(str);
		len = TDOMString_Length(str);
		HTMLPageMaker_GetPROGRESSValueMaxValue(s, len, 0.0, &dbl);
		TDOMString_Unlock(str);
		TDOMString_Delete(str);

		err = DOMUtil_GetSetProgMax(in_engine, in_obj, in_objiftype, inout_val, in_get);
		if (err != SLIM_E_OK)
			goto memory_err;
		dbl_max = TDOMValue_GetDouble(inout_val);
		if (dbl <= dbl_max) {
			if (!TDOMValue_SetDouble(in_engine, inout_val, dbl))
				goto memory_err;
		}
		return SLIM_E_OK;
	} else {
		if (!TDOMValue_ToNumber(inout_val, in_engine, inout_val))
			goto memory_err;
		if (!TDOMValue_IsFinite(inout_val)) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
			return SLIM_E_NOTSUPPORTED;
		}
		dbl = TDOMValue_GetDouble(inout_val);
		if (dbl < 0.0) {
			if (!TDOMValue_SetDouble(in_engine, inout_val, 0.0))
				goto memory_err;
		}
		return DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_value, inout_val, in_get, slim_false);
	}

memory_err:
	if (inout_val)
		TDOMValue_SetNull(inout_val);
	return SLIM_E_NOMEM;
}

slim_int
DOMUtil_GetSetProgMax(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
					  TDOMValue *inout_val, slim_bool in_get)
{
	TDOMString str;
	slim_char *s;
	slim_int err, len;
	slim_double dbl;

	if (in_get) {
		err = DOMUtil_MakeAttributeString(in_engine, in_obj, SLIM_TOKEN_HTAT_max, &str);
		if (err != SLIM_E_OK) {
			if (err == SLIM_E_NOMEM)
				goto memory_err;
			SLIM_ASSERT(err == SLIM_E_NOTFOUND);
			if (TDOMValue_SetDouble(in_engine, inout_val, 1.0))
				return SLIM_E_OK;
			else
				goto memory_err;
		}

		s = TDOMString_Lock(str);
		len = TDOMString_Length(str);
		HTMLPageMaker_GetPROGRESSValueMaxValue(s, len, 1.0, &dbl);
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
		if (!TDOMValue_SetDouble(in_engine, inout_val, dbl))
			goto memory_err;
		return SLIM_E_OK;
	} else {
		if (!TDOMValue_ToNumber(inout_val, in_engine, inout_val))
			goto memory_err;
		if (!TDOMValue_IsFinite(inout_val)) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
			return SLIM_E_NOTSUPPORTED;
		}
		dbl = TDOMValue_GetDouble(inout_val);
		if (dbl <= 0.0) {
			if (!TDOMValue_SetDouble(in_engine, inout_val, 1.0))
				goto memory_err;
		}
		return DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_max, inout_val, in_get, slim_false);
	}

memory_err:
	if (inout_val)
		TDOMValue_SetNull(inout_val);
	return SLIM_E_NOMEM;
}

void
DOMUtil_GetProgPosition(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
						TDOMValue *out_val)
{
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix pix;
	THTMLBox *box;
	TScriptEngineClass *engine_class;
    TPageProg *page_prog;
	TPageDepot *depot;
	slim_double position_value;

	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &pix);
	depot = TNetDoc_PageDepot(netdoc);
	if (DOMUtil_IsWaitForEditor(netdoc, pix)) {
		/* outline tree is ready, but editor tree is not ready yet */
		TScriptEngine_WouldBlock(in_engine);
		return;
	}
	outline = TNetDoc_PageOutline(netdoc);
	box = TPageOutline_LockItem(outline, pix);
	if (TOutlineItem_IsHTMLElement((TOutlineItem *)box)){
		page_prog = TPageDepot_LockItem(depot, box->uProgElement.fPageProg);
		if (page_prog->fValue >= 0) {
			if (page_prog->fMax > 0) {
				position_value = page_prog->fValue / page_prog->fMax;
			} else {
				position_value = 0;
			}
			if (position_value > 1)
				position_value = 1;
		} else {
			/* the progress bar is an indeterminate progress bar */
			position_value = -1;
		}
		TDOMValue_SetDouble(in_engine, out_val, position_value);
		TPageDepot_UnlockItem(depot, box->uProgElement.fPageProg);
	} else {
		TDOMValue_SetDouble(in_engine, out_val, 0);
	}
	TPageOutline_UnlockItem(outline, pix);
}

static slim_pix
TPageOutline_FindNextSelectedOption(TPageOutline *self, slim_pix in_pix, slim_pix in_select_pix)
{
	TOutlineItem *outline_item;
	slim_pix pix;
	slim_int tkid, off, len, dir;
	TPageOutlineTraverse trav;
	slim_pix option_pix = slim_pix_nil;
	slim_bool visited = slim_false;
	THTMLAttrInfo *token = SLIM_TOKEN_HTAT_selected;

	TPageOutlineTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	TPageOutlineTraverse_Next(&trav, self, &pix, &dir);
	while (!visited) {
		for (;;) {
			if (TPageOutlineTraverse_Visited(&trav, in_select_pix, SLIM_UP)) {
				visited = slim_true;
				break;
			}
			TPageOutlineTraverse_Next(&trav, self, &pix, &dir);
			outline_item = TPageOutline_LocateItem(self, pix);
			tkid = TOutlineItem_GetHTMLElementInfo(outline_item)->fBase.fID;
			TPageOutline_UnlocateItem(self, pix);
			if (dir == SLIM_DOWN && pix != in_pix && tkid == SLIM_TKID_HTEL_option) {
				option_pix = pix;
				break;
			}
			if (dir == SLIM_DOWN &&
				!(tkid == SLIM_TKID_HTEL_option || tkid == SLIM_TKID_HTEL_optgroup || tkid == SLIM_TKID_HTEL_select)) {
				trav.fDirection = SLIM_UP;
			}

		}
		if (option_pix != slim_pix_nil &&
			TPageOutline_FindHTMLElementAttributeByTKID(self, option_pix, token->fBase.fID, &off, &len)) {
			return option_pix;
		}
	}
	return slim_pix_nil;
}

static slim_pix
TPageOutline_FindFirstOption(TPageOutline *self, slim_pix in_pix, slim_pix in_select_pix)
{
	TOutlineItem *outline_item;
	slim_pix pix;
	slim_int tkid, off, len, dir;
	TPageOutlineTraverse trav;
	slim_pix option_pix = slim_pix_nil;
	slim_bool visited = slim_false;
	THTMLAttrInfo *token = SLIM_TOKEN_HTAT_selected;

	/* This function means that finding preceded <option> without "selected". */
	TPageOutlineTraverse_Initialize(&trav, in_pix, SLIM_UP);
	TPageOutlineTraverse_Prev(&trav, self, &pix, &dir);
	while (!visited) {
		for (;;) {
			if (TPageOutlineTraverse_Visited(&trav, in_select_pix, SLIM_UP)) {
				visited = slim_true;
				break;
			}
			TPageOutlineTraverse_Prev(&trav, self, &pix, &dir);
			outline_item = TPageOutline_LocateItem(self, pix);
			tkid = TOutlineItem_GetHTMLElementInfo(outline_item)->fBase.fID;
			TPageOutline_UnlocateItem(self, pix);
			if (dir == SLIM_UP && pix != in_pix && tkid == SLIM_TKID_HTEL_option) {
				option_pix = pix;
				break;
			}
			if (dir == SLIM_DOWN &&
				!(tkid == SLIM_TKID_HTEL_option || tkid == SLIM_TKID_HTEL_optgroup || tkid == SLIM_TKID_HTEL_select)) {
				trav.fDirection = SLIM_UP;
			}
		}
		if (option_pix != slim_pix_nil &&
			TPageOutline_FindHTMLElementAttributeByTKID(self, option_pix, token->fBase.fID, &off, &len)) {
			return slim_pix_nil;
		}
	}
	if (option_pix) {
		return option_pix;
	} else {
		return in_pix;
	}
}

static void
DOMUtil_GetSetOptionSelectedException(TScriptEngine in_engine, TDOMObj in_obj, slim_bool in_get, TDOMValue *out_val)
{
	TNetDoc *netdoc;
	TPageOutline *outline;
	TOutlineItem *outline_item;
	slim_pix option_pix, select_pix, pix, found_pix;
	slim_int err, tkid, off, len;
	THTMLAttrInfo *token;

	TDOMValue value;
	TDOMString dom_str;
	slim_char *str;
	slim_split_ss name_ss;
	TInvokerInfo invoker;
	TDOMBind *bind = TScriptEngine_GetBind(in_engine);

	err = DOMUtil_GetSetAttributeExistence2(in_engine, in_obj, SLIM_TOKEN_HTAT_selected, out_val, in_get);
	SLIM_ASSERT(err == SLIM_E_OK);

	TDOMObj_GetNetDocPix(TScriptEngine_Class(in_engine), in_obj, &netdoc, &option_pix);
	outline = TNetDoc_PageOutline(netdoc);
	/* Get the root parent of <option>, <select>. */
	select_pix = slim_pix_nil;
	pix = option_pix;
	while ((pix = TPageOutline_ParentItem(outline, pix)) != slim_pix_nil) {
		outline_item = TPageOutline_LocateItem(outline, pix);
		tkid = TOutlineItem_GetHTMLElementInfo(outline_item)->fBase.fID;
		TPageOutline_UnlocateItem(outline, pix);
		if (tkid == SLIM_TKID_HTEL_select) {
			select_pix = pix;
			break;
		} else if (!(tkid == SLIM_TKID_HTEL_option || tkid == SLIM_TKID_HTEL_optgroup)) {
			break;
		}
	}
	SLIM_ASSERT(pix != option_pix);
	if (!select_pix)
		return;

	/* Check whether <select> has "multiple" as attribute value. */
	token = SLIM_TOKEN_HTAT_multiple;
	if (TPageOutline_FindHTMLElementAttributeByTKID(outline, select_pix, token->fBase.fID, &off, &len)) {
		return;
	}

	/* Prepare for using TNetDoc_SetElementAttributeNS() / TNetDoc_RemoveElemAttrNS(). */
	if (!TDOMValue_SetDOMString(in_engine, &value, bind->fEmptyDOMString)) {
		SLIM_ASSERT_MSG(slim_false, "DOMUtil_GetSetOptionSelectedException() is error");
		return;
	}
	dom_str = TDOMValue_ToDOMString(in_engine, &value);

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
	if(!dom_str) {
		TDOMValue_SetBool(out_val, slim_false);
		return;
	}
#endif

	str = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	token = SLIM_TOKEN_HTAT_selected;
	SLIM_SPLIT_SS_SET(name_ss, HTMLAttrInfo_GetItemName(token->fBase.fID), HTMLAttrInfo_GetItemNameLen(token->fBase.fID));
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);

	/* Find others <option> with "selected". This is named "SelectedOption" tentatively.
	 * Based on Webkit, when <select> has "SelectedOption" elements without "multiple",
	 *               only the last element have "selected" and the others let go of "selected".
	 */
	pix = option_pix;
	for (;;) {
		found_pix = TPageOutline_FindNextSelectedOption(outline, pix, select_pix);
		if (!found_pix)
			break;
		TNetDoc_RemoveElemAttrNS(netdoc, pix, slim_nil, &name_ss, &invoker);
		pix = found_pix;
	}
	if (pix != option_pix) {
		TDOMValue_SetBool(out_val, slim_false);
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
		return;
	}

	found_pix = TPageOutline_FindFirstOption(outline, option_pix, select_pix);
	/* If found_pix is not slim_pix_nil, we must set found_pix that is the first <option> "selected". */
	if (found_pix == option_pix) {
		TDOMValue_SetBool(out_val, slim_true);
		err = DOMUtil_GetSetAttributeExistence2(in_engine, in_obj, SLIM_TOKEN_HTAT_selected, out_val, slim_false);
		SLIM_ASSERT(err == SLIM_E_OK);
	} else if (found_pix != slim_pix_nil) {
		if (TDOMValue_IsFalse(out_val)) {
			TNetDoc_SetElementAttributeNS(netdoc, found_pix, slim_nil, slim_nil, &name_ss, str, len, &invoker);
		}
	}
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
}

void
DOMUtil_GetSetOptionDisabled(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
							 TToken *in_info, TDOMValue *out_val, slim_bool in_get)
{
	TPageDepot *depot;
	slim_pix input_pix;
	slim_int err;
	TScriptEngineClass *engine_class;
	TPageInputValue value;

	engine_class = TScriptEngine_Class(in_engine);
	err = TDOMObj_GetDepotInputPix2(engine_class, in_obj, &depot, &input_pix);
	if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
		SLIM_DP(("Depot pix of Document tree input element is nil!"));
		return;
	}
	if (input_pix == slim_pix_nil) {
		DOMUtil_GetSetAttributeExistence2(in_engine, in_obj, SLIM_TOKEN_HTAT_disabled, out_val, in_get);
		return;
	}

	if (in_get) {
		TPageInputValue_Tidy(&value, slim_true);
		value.fValueType = SLIM_PAGEINPUT_STYLE_OPTION_DISABLED;
		value.u.fOptionDisabled.fIndex = TPageDepot_OptionIndex(depot, input_pix);
		TPageDepot_GetInputStyle(depot, input_pix, &value);
		TDOMValue_SetBool(out_val, value.u.fOptionDisabled.fDisabled);
		TPageInputValue_Tidy(&value, slim_false);
	} else {
		TPageInputValue_Tidy(&value, slim_true);
		value.fValueType = SLIM_PAGEINPUT_STYLE_OPTION_DISABLED;
		value.u.fOptionDisabled.fDisabled = TDOMValue_ToBoolean(out_val);
		value.u.fOptionDisabled.fIndex = TPageDepot_OptionIndex(depot, input_pix);
		TPageDepot_SetInputStyle(depot, input_pix, &value);
		TPageInputValue_Tidy(&value, slim_false);
		TPageDepot_CheckInputValidity(depot, input_pix);
	}
}

void
DOMUtil_GetSetOptionSelected(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
						 TToken *in_info, TDOMValue *out_val, slim_bool in_get)
{
	TPageDepot *depot;
	slim_pix input_pix;
	slim_int err;
	TScriptEngineClass *engine_class;
	slim_bool selected;

	/* access to TPageDepot */
	/* option.selected or option.defaultSelected */
	engine_class = TScriptEngine_Class(in_engine);
	err = TDOMObj_GetDepotInputPix2(engine_class, in_obj, &depot, &input_pix);
	if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
		SLIM_DP(("Depot pix of Document tree input element is nil!"));
		return;
	}
	if (in_info == (TToken*)SLIM_TOKEN_DOM1A_defaultSelected) {
		err = DOMUtil_GetSetAttributeExistence2(in_engine, in_obj, SLIM_TOKEN_HTAT_selected, out_val, in_get);
		return;
	}
	/* not to access TPageDepot */
	if (input_pix == slim_pix_nil) {
		DOMUtil_GetSetOptionSelectedException(in_engine, in_obj, in_get, out_val);
		return;
	}

	if (in_get) {
		err = TPageDepot_GetOptionSelected(depot, input_pix, &selected, SLIM_INPUT_FLAG_VALUE);
		SLIM_ASSERT(err == SLIM_E_OK);
		TDOMValue_SetBool(out_val, selected);
	} else {
		selected = TDOMValue_ToBoolean(out_val);
		TPageDepot_SetOptionSelected(depot, input_pix, selected, SLIM_INPUT_FLAG_VALUE|SLIM_INPUT_FLAG_UPDATE);
	}
}

void
DOMUtil_GetSetInputChecked(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
						 TToken *in_info, TDOMValue *out_val, slim_bool in_get)
{
	TPageDepot *depot;
	slim_pix input_pix;
	TPageInput *input;
	slim_int type, err;
	TScriptEngineClass *engine_class;
	slim_bool checked;

	/* access to TPageDepot */
	/* input.checked or input.defaultChecked */
	engine_class = TScriptEngine_Class(in_engine);
	err = TDOMObj_GetDepotInputPix2(engine_class, in_obj, &depot, &input_pix);
	if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
		SLIM_DP(("Depot pix of Document tree input element is nil!"));
		return;
	}

	if (input_pix == slim_pix_nil || in_info == (TToken*)SLIM_TOKEN_DOM1A_defaultChecked) {
		err = DOMUtil_GetSetAttributeExistence2(in_engine, in_obj, SLIM_TOKEN_HTAT_checked, out_val, in_get);
		return;
	}

	if (in_get) {
		err = TPageDepot_GetInputChecked(depot, input_pix, &checked, SLIM_INPUT_FLAG_VALUE);
		SLIM_ASSERT(err == SLIM_E_OK);
		TDOMValue_SetBool(out_val, checked);
	} else {
		input = TPageDepot_LocateItem(depot, input_pix);
		type = input->uCommon.fControlType;
		TPageDepot_UnlocateItem(depot, input_pix);
		checked = TDOMValue_ToBoolean(out_val);
		if (type == SLIM_PAGEINPUT_RADIO && checked) {
			TPageDepot_SetRadioChecked(depot, input_pix);
		} else {
			TPageDepot_SetInputChecked(depot, input_pix, checked, SLIM_INPUT_FLAG_VALUE|SLIM_INPUT_FLAG_UPDATE);
		}
	}
}

void
DOMUtil_GetSetInputValue(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
						 TToken *in_info, TDOMValue *out_val, slim_bool in_get)
{
	TPageDepot *depot;
	slim_pix input_pix;
	TPageInput *input;
	slim_char *value_str;
	slim_int type, err, flag, value_len;
	TString string;
	TDOMString dom_str;
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TBrowserPane *pane;
	TPageEditor *editor;
	TEditorItem *item;

	/* access to TPageDepot */
	/* value of type DOMString

	   When the type attribute of the element has the value "Text",
	   "File" or "Password", this represents the current contents of
	   the corresponding form control, in an interactive user
	   agent. Changing this attribute changes the contents of the form
	   control, but does not change the value of the HTML value
	   attribute of the element. When the type attribute of the
	   element has the value "Button", "Hidden", "Submit", "Reset",
	   "Image", "Checkbox" or "Radio", this represents the HTML value
	   attribute of the element. See the value attribute definition in
	   HTML 4.0.

	*/
	engine_class = TScriptEngine_Class(in_engine);
	err = TDOMObj_GetDepotInputPix2(engine_class, in_obj, &depot, &input_pix);
	if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
		SLIM_DP(("Depot pix of Document tree input element is nil!"));
		return;
	}
	if (input_pix == slim_pix_nil) {
		if (in_objiftype != SLIM_DOM1_IF_HTMLTextAreaElement) {
			if (in_objiftype == SLIM_DOM1_IF_HTMLOptionElement && in_info == (TToken *)SLIM_TOKEN_DOM1A_label) {
				DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_label, out_val, in_get, slim_false);
			} else {
				DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_value, out_val, in_get, slim_false);
			}
		} else {
			DOMUtil_GetSetAttributeStr(in_engine, in_obj, DOM1AttrInfo_GetAsciiItemName(in_info->fID), out_val, in_get, slim_false);
		}
		return;
	}

	input = TPageDepot_LocateItem(depot, input_pix);
	type = input->uCommon.fControlType;
	TPageDepot_UnlocateItem(depot, input_pix);

	if (in_get) {
		switch(type) {
		case SLIM_PAGEINPUT_TEXT:
#ifdef STB_PATCHES_171a		
		case SLIM_PAGEINPUT_HIDDEN:
#endif /* STB_PATCHES_171a */
		case SLIM_PAGEINPUT_FILE:
		case SLIM_PAGEINPUT_PASSWORD:
		case SLIM_PAGEINPUT_TEXTAREA:
		case SLIM_PAGEINPUT_NUMBER:
		case SLIM_PAGEINPUT_DATETIME:
		case SLIM_PAGEINPUT_DATE:
		case SLIM_PAGEINPUT_MONTH:
		case SLIM_PAGEINPUT_WEEK:
		case SLIM_PAGEINPUT_TIME:
		case SLIM_PAGEINPUT_DATETIME_LOCAL:
			if (in_info == (TToken*)SLIM_TOKEN_DOM1A_value) {
				flag = SLIM_INPUT_FLAG_VALUE;
			} else {
				flag = SLIM_INPUT_FLAG_DEFAULT;
			}
			break;
		case SLIM_PAGEINPUT_OPTION:
			if (in_info == (TToken*)SLIM_TOKEN_DOM1A_value) {
				flag = SLIM_INPUT_FLAG_VALUE;
			} else if (in_info == (TToken*)SLIM_TOKEN_DOM1A_label) {
				flag = SLIM_INPUT_FLAG_LABEL;
			} else {
				flag = SLIM_INPUT_FLAG_DEFAULT;
			}
			break;
		default:
			flag = SLIM_INPUT_FLAG_DEFAULT;
			break;
		}
		err = TPageDepot_GetInputNativeValue(depot, input_pix, flag, &string);
		if (err == SLIM_E_NOMEM) {
			dom_str = slim_nil;
		} else if (err != SLIM_E_OK) {
			dom_str = DOMString_NewSS(slim_nil, 0);
		} else {
			dom_str = DOMString_NewTS(string);
			TString_Delete(string);
		}
		if (dom_str) {
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, dom_str)) {
				SLIM_ASSERT(0); /* ugh!; */
			}
		} else {
			TDOMValue_SetNull(out_val);
			TScriptEngine_SetMemoryError(in_engine);
		}
	} else {
		/* put */
		switch(type) {
		case SLIM_PAGEINPUT_TEXTAREA:
			if (in_info == (TToken*)SLIM_TOKEN_DOM1A_value) {
				flag = SLIM_INPUT_FLAG_VALUE|SLIM_INPUT_FLAG_UPDATE;
			} else {
				flag = SLIM_INPUT_FLAG_DEFAULT;
			}
			break;
		case SLIM_PAGEINPUT_TEXT:
		case SLIM_PAGEINPUT_PASSWORD:
		case SLIM_PAGEINPUT_FILE:
		case SLIM_PAGEINPUT_NUMBER:
		case SLIM_PAGEINPUT_DATETIME:
		case SLIM_PAGEINPUT_DATE:
		case SLIM_PAGEINPUT_MONTH:
		case SLIM_PAGEINPUT_WEEK:
		case SLIM_PAGEINPUT_TIME:
		case SLIM_PAGEINPUT_DATETIME_LOCAL:
			SLIM_ASSERT(in_info == (TToken*)SLIM_TOKEN_DOM1A_value);
			flag = SLIM_INPUT_FLAG_VALUE|SLIM_INPUT_FLAG_UPDATE;
			if (type == SLIM_PAGEINPUT_FILE && depot->fClass->fCheckSpecialFileControlValueCallBack)
				flag |= SLIM_INPUT_FLAG_ACCESS_FILE;
			break;
		case SLIM_PAGEINPUT_SUBMIT:
		case SLIM_PAGEINPUT_RESET:
		case SLIM_PAGEINPUT_BUTTON:
			SLIM_ASSERT(in_info == (TToken*)SLIM_TOKEN_DOM1A_value);
			flag = SLIM_INPUT_FLAG_VALUE|SLIM_INPUT_FLAG_UPDATE|SLIM_INPUT_FLAG_DEFAULT;
			break;
		case SLIM_PAGEINPUT_OPTION:
			if (in_info == (TToken*)SLIM_TOKEN_DOM1A_value) {
				DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_value, out_val, in_get, slim_false);
				flag = SLIM_INPUT_FLAG_VALUE|SLIM_INPUT_FLAG_UPDATE;
				break;
			} else if (in_info == (TToken *)SLIM_TOKEN_DOM1A_label) {
				DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_label, out_val, in_get, slim_false);
				flag = SLIM_INPUT_FLAG_LABEL|SLIM_INPUT_FLAG_UPDATE;
				break;
			}
			/* or else, fall through */
		default:
			SLIM_ASSERT(in_info == (TToken*)SLIM_TOKEN_DOM1A_value);
			DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_value, out_val, in_get, slim_false);
			return;
		}
		dom_str = TDOMValue_ToDOMString(in_engine, out_val);
		if (!dom_str) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		value_str = TDOMString_Lock(dom_str);
		value_len = TDOMString_Length(dom_str);
		err = TPageDepot_SetInputNativeValue(depot, input_pix, value_str, value_len, flag); 
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);

		/*set flag to SLIM_EDITORCTX_NEEDREFORMAT for refreshing button size*/
		switch(type) {
		case SLIM_PAGEINPUT_SUBMIT:
		case SLIM_PAGEINPUT_RESET:
		case SLIM_PAGEINPUT_BUTTON:
			if (TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
				pane = TNetDoc_BrowserPane(netdoc);
				editor = TBrowserPane_PageEditor(pane);
				if (editor->fContextRoot != slim_pix_nil) {
					item = TPageEditor_LocateItem(editor, editor->fContextRoot);
					if (!(item->uContext.fFormatCtx.fFormatFlag & SLIM_EDITORCTX_NEEDREFORMAT)) {
						item->uContext.fFormatCtx.fFormatFlag |= SLIM_EDITORCTX_NEEDREFORMAT;
					}
					TPageEditor_UnlocateItem(editor, editor->fContextRoot);
				}
			}
		}

		if (err == SLIM_E_NOMEM) {
			TScriptEngine_SetMemoryError(in_engine);
		}
	}
}

void
DOMUtil_SetOutputUpdated(TScriptEngine in_engine, TDOMObj in_obj)
{
	TPageDepot *depot;
	TPageOutput *page_output;
	slim_pix output_pix;
	
	output_pix = TDOMObj_GetDepotOutputPix(in_engine, in_obj, &depot);
	if (output_pix != slim_pix_nil) {
		page_output = TPageDepot_LocateItem(depot, output_pix);
		page_output->uCommon.fControlFlag |= SLIM_OUTPUT_FLAG_UPDATED;
		TPageDepot_UnlocateItem(depot, output_pix);
	}
}

slim_int
DOMUtil_GetSetOutputValue(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
						 TToken *in_info, TDOMValue *out_val, slim_bool in_get)
{
	TPageDepot *depot;
	slim_pix output_pix;
	slim_char *value_str;
	slim_int err, flag, value_len;
	TString string = slim_nil;
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TDOMString dom_str;
	TScriptEngineClass *engine_class;
	TInvokerInfo invoker;
	TPageOutput *page_output;

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		if (in_get) {
			TDOMValue_SetNull(out_val);
			return SLIM_E_OK;
		} else {
			return SLIM_E_GENERIC;
		}
	}

	err = TDOMObj_GetDepotOutputPix2(engine_class, in_obj, &depot, &output_pix);
	if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("Depot pix of Document tree output element is nil!"));
		return err;
	}
	if (output_pix == slim_pix_nil) {
		return SLIM_E_GENERIC;
	}

	if (in_info == (TToken*)SLIM_TOKEN_DOM1A_value) {
		flag = SLIM_OUTPUT_FLAG_VALUE;
	} else {
		flag = SLIM_OUTPUT_FLAG_DEFAULT;
	}

	if (in_get) {
		page_output = TPageDepot_LockItem(depot, output_pix);
		if (((page_output->uCommon.fControlFlag & SLIM_OUTPUT_FLAG_DEFAULT) && (flag & SLIM_OUTPUT_FLAG_DEFAULT)) || 
			(flag & SLIM_OUTPUT_FLAG_VALUE)) {
			if (!(page_output->uCommon.fControlFlag & SLIM_OUTPUT_FLAG_UPDATED) && (flag & SLIM_OUTPUT_FLAG_DEFAULT)) {
				string = String_NewCS(SLIM_T(""));
			} else {
				if (TNetDoc_IsWaitForMutation(netdoc, tree_pix)) {
					TPageDepot_UnlockItem(depot, output_pix);
					TDOMValue_SetNull(out_val);
					return SLIM_E_WOULDBLOCK;
				}
				err = TPageOutline_MakeSerializedXMLString(TNetDoc_PageOutline(netdoc), tree_pix, tree_pix,
					SLIM_OUTLINE_SERIALIZE_TEXTONLY|SLIM_OUTLINE_SERIALIZE_TEXTASIS|SLIM_OUTLINE_SERIALIZE_NO_CDATADELIMITER,
					&string);
				if (err != SLIM_E_OK) {
					TPageDepot_UnlockItem(depot, output_pix);
					TDOMValue_SetNull(out_val);
					return err;
				}
			}
		} else {
			err = TPageDepot_GetOutputDefaultValue(depot, output_pix, flag, &string);
		}
		TPageDepot_UnlockItem(depot, output_pix);
		if (err == SLIM_E_NOMEM) {
			dom_str = slim_nil;
		} else if (err != SLIM_E_OK) {
			dom_str = DOMString_NewSS(slim_nil, 0);
		} else {
			dom_str = DOMString_NewTS(string);
			TString_Delete(string);
		}
		if (dom_str) {
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, dom_str)) {
				SLIM_ASSERT(0); /* ugh!; */
			}
		} else {
			TDOMValue_SetNull(out_val);
			return SLIM_E_NOMEM;
		}
	} else {
		page_output = TPageDepot_LockItem(depot, output_pix);
		if ((page_output->uCommon.fControlFlag & SLIM_OUTPUT_FLAG_DEFAULT) && (flag & SLIM_OUTPUT_FLAG_VALUE)) {
			TString backup_string;
			if (TNetDoc_IsWaitForMutation(netdoc, tree_pix)) {
				TPageDepot_UnlockItem(depot, output_pix);
				return SLIM_E_WOULDBLOCK;
			}
			err = TPageOutline_MakeSerializedXMLString(TNetDoc_PageOutline(netdoc), tree_pix, tree_pix,
				SLIM_OUTLINE_SERIALIZE_TEXTONLY|SLIM_OUTLINE_SERIALIZE_TEXTASIS|SLIM_OUTLINE_SERIALIZE_NO_CDATADELIMITER,
				&backup_string);
			if (err != SLIM_E_OK) {
				TPageDepot_UnlockItem(depot, output_pix);
				return SLIM_E_NOMEM;
			}
			page_output->uCommon.fControlFlag = SLIM_OUTPUT_FLAG_VALUE;
			err = TPageDepot_SetOutputDefaultValue(depot, output_pix, TString_Lock(backup_string), TString_Length(backup_string), flag);
			TString_Unlock(backup_string);
			TString_Delete(backup_string);
			if (err != SLIM_E_OK) {
				TPageDepot_UnlockItem(depot, output_pix);
				return err;
			}
		}

		dom_str = TDOMValue_ToDOMString(in_engine, out_val);
		if (!dom_str) {
			return SLIM_E_NOMEM;
		}
		value_str = TDOMString_Lock(dom_str);
		value_len = TDOMString_Length(dom_str);
		if ((page_output->uCommon.fControlFlag & SLIM_OUTPUT_FLAG_DEFAULT) || (flag & SLIM_OUTPUT_FLAG_VALUE)) {
			TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
			err = TNetDoc_ReplaceElement(netdoc, tree_pix, value_str, value_len, SLIM_NETDOC_REPLACE_WHERE_INNER, slim_true, (slim_opaque)in_engine, &invoker);
			if (err != SLIM_E_OK) {
				TDOMString_Unlock(dom_str);
				TDOMString_Delete(dom_str);
				TPageDepot_UnlockItem(depot, output_pix);
				return err;
			}
			page_output->uCommon.fControlFlag |= SLIM_OUTPUT_FLAG_UPDATED;
		}

		if ((page_output->uCommon.fControlFlag & SLIM_OUTPUT_FLAG_VALUE) && (flag & SLIM_OUTPUT_FLAG_DEFAULT)) {
			err = TPageDepot_SetOutputDefaultValue(depot, output_pix, value_str, value_len, flag);
			if (err != SLIM_E_OK) {
				TDOMString_Unlock(dom_str);
				TDOMString_Delete(dom_str);
				TPageDepot_UnlockItem(depot, output_pix);
				return err;
			}
		}
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
		TPageDepot_UnlockItem(depot, output_pix);
	}
	return err;
}

slim_int
DOMUtil_GetInputMaxLength(TScriptEngine in_engine, TDOMObj in_obj, TDOMValue *out_val)
{
	TPageDepot *depot;
	slim_pix input_pix;
	TPageInputValue value;
	slim_int err;
	TScriptEngineClass *engine_class;
	slim_bool result;

	engine_class = TScriptEngine_Class(in_engine);
	err = TDOMObj_GetDepotInputPix2(engine_class, in_obj, &depot, &input_pix);
	if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
		SLIM_DP(("Depot pix of Document tree input element is nil!"));
		return err;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	if (input_pix == slim_pix_nil) {
		if (TDOMValue_SetInt(in_engine, out_val, -1))
			return SLIM_E_OK;
		else
			return SLIM_E_NOMEM;
	}
	TPageInputValue_Tidy(&value, slim_true);
	value.fValueType = SLIM_PAGEINPUT_STYLE_MAXLENGTH;
	result = TPageDepot_GetInputStyle(depot, input_pix, &value);
	SLIM_ASSERT(result);
	result = TDOMValue_SetInt(in_engine, out_val, value.u.fMaxLength);
	TPageInputValue_Tidy(&value, slim_false);
	return (result ? SLIM_E_OK : SLIM_E_NOMEM);
}

slim_int
DOMUtil_SelectInput(TScriptEngine in_engine, TDOMObj in_obj)
{
	TPageDepot *depot;
	slim_pix input_pix;
	TPageInputValue value;
	slim_int err;
	TScriptEngineClass *engine_class;
		
	/* access to TPageDepot */

	engine_class = TScriptEngine_Class(in_engine);
	err = TDOMObj_GetDepotInputPix2(engine_class, in_obj, &depot, &input_pix);
	if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
		SLIM_DP(("Depot pix of Document tree input element is nil!"));
		return err;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	if (input_pix == slim_pix_nil) {
		return SLIM_E_OK;
	}

	TPageInputValue_Tidy(&value, slim_true);
	value.fValueType = SLIM_PAGEINPUT_STYLE_SELECT;
	TPageDepot_SetInputStyle(depot, input_pix, &value);
	TPageInputValue_Tidy(&value, slim_false);
	return SLIM_E_OK;
}

slim_bool
DOMUtil_SetLocation(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, TDOMValue* out_val)
{
	/* set location with specified value */
	TScriptEngineClass *engine_class;
	TDOMString str;
	TBrowserPane *pane;
	TDOMBind *dom_bind;

	dom_bind = TScriptEngine_GetBind(in_engine);
	SLIM_ASSERT(dom_bind);
	engine_class = TDOMBind_ScriptEngineClass(dom_bind);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		if(out_val) {
			TDOMValue_SetNull(out_val);
		}
		return slim_true;
	}
	if (pane->fPaneFlag & (SLIM_PANE_UNLOAD_FIRED|SLIM_PANE_UNLOAD_DONE)) {
		TDOMValue_SetUndefined(out_val);
		return slim_true;
	}
	str = TDOMValue_ToDOMString(in_engine, out_val);
	if (str) {
		if (TDOMString_Length(str) > 0) {
			/* Do not specify url of root pane of in_obj.
			   specify url of root pane of in_bind */
			TURLString base_url;
			slim_int err;
			SLIM_ASSERT(dom_bind->fSelfPane);
			/* use binding url as base url */
			if (dom_bind->fSelfPane->fContent){
				base_url = TContent_URL(dom_bind->fSelfPane->fContent);
				if(TURLString_IsAboutBlank(base_url)){
					TBrowserPane *parent = in_bind->fSelfPane->fParent;
					while (parent) {
						if ((parent->fPaneFlag & (SLIM_PANE_FRAMESET_ROOT|SLIM_PANE_IFRAME_PARENT))){
							break;
						}
						parent = parent->fParent;
					}
					if(parent && parent->fContent){
						base_url = TContent_URL(parent->fContent);
					}else{
						base_url = slim_nil;
					}
				}
			}else{
				base_url = slim_nil;
			}
			err = TScriptEngine_ChangeContent(in_engine, in_obj, pane, dom_bind->fSelfPane, base_url, SLIM_CONTENT_CACHE_USEDEFAULT,
										TDOMString_Lock(str), TDOMString_Length(str));
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOMEM || err == SLIM_E_INVAL);
			TDOMString_Unlock(str);
			TDOMString_Delete(str);
			return (err != SLIM_E_NOMEM);
		}
		TDOMString_Delete(str);
		return slim_true;
	}
	TScriptEngine_SetMemoryError(in_engine);
	if(out_val)  {
		TDOMValue_SetUndefined(out_val);
	}
	return slim_false;
}

slim_int
DOMUtil_CreateTextNode(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	slim_char *in_data_s, slim_int in_data_len, slim_pix *out_outline_pix, TDOMObj *out_obj)
{
	TNetDoc *target_netdoc;
	slim_pix new_outline_pix;
	TDOMObj obj;

	target_netdoc = DOMBind_WindowValidNetDoc(in_bind_class, in_window_pix);
	if (!target_netdoc) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_INVAL;
	}
	new_outline_pix = TNetDoc_CreateTextNode(target_netdoc,
		in_data_s, in_data_len, SLIM_OUTLINE_TEXTFLAG_NONE /* Ugh!: nbsp, shy */);
	if (!new_outline_pix) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	obj = DOMBind_CreateNodeObj(in_bind_class, in_engine, in_window_pix,
								 new_outline_pix, SLIM_DOM_READWRITE, -1 /* auto supply */, slim_nil);
	if (obj) {
		*out_obj = obj;
		if (out_outline_pix)
			*out_outline_pix = new_outline_pix;
		return SLIM_E_OK;
	}
	return SLIM_E_NOMEM;
}

slim_int
DOMUtil_CreateComment(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	slim_char *in_data_s, slim_int in_data_len, TDOMObj *out_obj)
{
	slim_pix new_outline_pix;
	TDOMObj obj;
	TNetDoc *netdoc;

	netdoc = DOMBind_WindowValidNetDoc(in_bind_class, in_window_pix);
	if (!netdoc) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_INVAL;
	}
	new_outline_pix = TNetDoc_CreateComment(netdoc, in_data_s, in_data_len);
	if (!new_outline_pix) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	obj = DOMBind_CreateNodeObj(in_bind_class, in_engine, in_window_pix,
								 new_outline_pix, SLIM_DOM_READWRITE, -1 /* auto supply */, slim_nil);
	if (obj) {
		*out_obj = obj;
		return SLIM_E_OK;
	}
	return SLIM_E_NOMEM;
}

slim_int
DOMUtil_CreateCDATASection(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	slim_char *in_data_s, slim_int in_data_len, TDOMObj *out_obj)
{
	slim_pix new_outline_pix;
	TDOMObj obj;
	TNetDoc *netdoc;

	netdoc = DOMBind_WindowValidNetDoc(in_bind_class, in_window_pix);
	if (!netdoc) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_INVAL;
	}
	new_outline_pix = TNetDoc_CreateCDATASection(netdoc, in_data_s, in_data_len);
	if (!new_outline_pix) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	obj = DOMBind_CreateNodeObj(in_bind_class, in_engine, in_window_pix,
								 new_outline_pix, SLIM_DOM_READWRITE, -1 /* auto supply */, slim_nil);
	if (obj) {
		*out_obj = obj;
		return SLIM_E_OK;
	}
	return SLIM_E_NOMEM;
}

slim_int
DOMUtil_CreateProcessingInstruction(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	slim_char *in_target_s, slim_int in_target_len, slim_char *in_data_s, slim_int in_data_len, TDOMObj *out_obj)
{
	slim_pix new_outline_pix;
	TDOMObj obj;
	TNetDoc *netdoc;
	slim_int err;

	netdoc = DOMBind_WindowValidNetDoc(in_bind_class, in_window_pix);
	if (!netdoc) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_INVAL;
	}
	err = TNetDoc_CreateProcessingInstruction(netdoc, in_target_s, in_target_len, in_data_s, in_data_len, &new_outline_pix);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	} else if (err == SLIM_E_NOTSUPPORTED) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
		return SLIM_E_NOTSUPPORTED;
	}
	obj = DOMBind_CreateNodeObj(in_bind_class, in_engine, in_window_pix,
								 new_outline_pix, SLIM_DOM_READWRITE, -1 /* auto supply */, slim_nil);
	if (obj) {
		*out_obj = obj;
		return SLIM_E_OK;
	}
	return SLIM_E_NOMEM;
}

#ifdef SLIM_CONFIG_USE_HBBTV

slim_int
DOMUtil_CreateElementCommon(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
							slim_char *in_name_s, slim_int in_name_len, slim_int in_iftype, 
							slim_pix *out_outline_pix, TDOMObj *out_obj)
{
	TNetDoc *target_netdoc;
	slim_pix new_outline_pix, element_pix;
	TDOMObj obj;
	slim_int err;
	TOutlineItem_Element *outline_item;
	TPageOutline *outline;
	TPageEditor *editor;
	TBrowserPane *target_pane;
	
	target_netdoc = DOMBind_WindowValidNetDoc(in_bind_class, in_window_pix);
	if (!target_netdoc) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_INVAL;
	}
	err = TNetDoc_CreateElement(target_netdoc,
								in_name_s, in_name_len, SLIM_CHARSET_US_ASCII, &new_outline_pix);
	if (err != SLIM_E_OK) {
		if (err == SLIM_E_NOMEM) {
			TScriptEngine_SetMemoryError(in_engine);
		} else if (err == SLIM_E_INVAL) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR);
		}
		return err;
	}
	target_pane = TNetDoc_BrowserPane(target_netdoc);
	if (target_pane) {
		editor = TBrowserPane_PageEditor(target_pane);
		element_pix = TPageEditor_NewElement(editor, slim_nil, slim_nil);
		if (element_pix == slim_pix_nil) {
			TScriptEngine_SetMemoryError(in_engine);
			return SLIM_E_NOMEM;
		}
		outline = TNetDoc_PageOutline(target_netdoc);
		outline_item = TPageOutline_LocateItem(outline, new_outline_pix);
		SLIM_ASSERT(outline_item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
		outline_item->fEditorElement = element_pix;
		TPageOutline_UnlocateItem(outline, new_outline_pix);
		/* Ugh!: should create depot pix? */
	}
	
	obj = DOMBind_CreateNodeObj(in_bind_class, in_engine, in_window_pix,
		new_outline_pix, SLIM_DOM_READWRITE, in_iftype, slim_nil);
	if (obj) {
		*out_obj = obj;
		if (out_outline_pix) {
			*out_outline_pix = new_outline_pix;
		}
		return SLIM_E_OK;
	}
	return SLIM_E_NOMEM;
}

slim_int
DOMUtil_CreateElement(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
					  slim_char *in_name_s, slim_int in_name_len, slim_pix *out_outline_pix, TDOMObj *out_obj)
{
	return DOMUtil_CreateElementCommon(in_bind_class, in_engine, in_window_pix, 
		in_name_s, in_name_len, -1 /* auto supply */, out_outline_pix, out_obj);
}

slim_int
DOMUtil_CreateHbbTvElement(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
						   slim_int in_iftype, slim_pix *out_outline_pix, TDOMObj *out_obj)
{
	return DOMUtil_CreateElementCommon(in_bind_class, in_engine, in_window_pix, 
		SLIM_T("object"), 6, in_iftype, out_outline_pix, out_obj);
}
#else /* SLIM_CONFIG_USE_HBBTV */
slim_int
DOMUtil_CreateElement(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	slim_char *in_name_s, slim_int in_name_len, slim_pix *out_outline_pix, TDOMObj *out_obj)
{
	TNetDoc *target_netdoc;
	slim_pix new_outline_pix, element_pix;
	TDOMObj obj;
	slim_int err;
	TOutlineItem_Element *outline_item;
	TPageOutline *outline;
	TPageEditor *editor;
	TBrowserPane *target_pane;

	target_netdoc = DOMBind_WindowValidNetDoc(in_bind_class, in_window_pix);
	if (!target_netdoc) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_INVAL;
	}
	err = TNetDoc_CreateElement(target_netdoc,
								in_name_s, in_name_len, SLIM_CHARSET_US_ASCII, &new_outline_pix);
	if (err != SLIM_E_OK) {
		if (err == SLIM_E_NOMEM) {
			TScriptEngine_SetMemoryError(in_engine);
		} else if (err == SLIM_E_INVAL) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR);
		}
		return err;
	}
	target_pane = TNetDoc_BrowserPane(target_netdoc);
	if (target_pane) {
		editor = TBrowserPane_PageEditor(target_pane);
		element_pix = TPageEditor_NewElement(editor, slim_nil, slim_nil);
		if (element_pix == slim_pix_nil) {
			TScriptEngine_SetMemoryError(in_engine);
			return SLIM_E_NOMEM;
		}
		outline = TNetDoc_PageOutline(target_netdoc);
		outline_item = TPageOutline_LockItem(outline, new_outline_pix);
		SLIM_ASSERT(outline_item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
		outline_item->fEditorElement = element_pix;
		TPageOutline_UnlockItem(outline, new_outline_pix);
		/* Ugh!: should create depot pix? */
	}

	obj = DOMBind_CreateNodeObj(in_bind_class, in_engine, in_window_pix,
								 new_outline_pix, SLIM_DOM_READWRITE, -1 /* auto supply */, slim_nil);
	if (obj) {
		*out_obj = obj;
		if (out_outline_pix) {
			*out_outline_pix = new_outline_pix;
		}
		return SLIM_E_OK;
	}
	return SLIM_E_NOMEM;
}

#endif /* SLIM_CONFIG_USE_HBBTV */

slim_int
DOMUtil_CreateElementNS(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	slim_split_ss *in_uri, slim_split_ss *in_prefix, slim_split_ss *in_localname, slim_pix *out_outline_pix, TDOMObj *out_obj)
{
	TNetDoc *target_netdoc;
	slim_pix new_outline_pix, element_pix;
	TDOMObj obj;
	slim_int err;
	TOutlineItem_Element *outline_item;
	TPageOutline *outline;
	TPageEditor *editor;
	TBrowserPane *target_pane;

	if (in_localname->len == 0) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR);
		return SLIM_E_INVAL;
	}

	target_netdoc = DOMBind_WindowValidNetDoc(in_bind_class, in_window_pix);
	if (!target_netdoc) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_INVAL;
	}

	err = TNetDoc_CreateElementNS(target_netdoc, in_uri, in_prefix, in_localname, SLIM_CHARSET_US_ASCII, &new_outline_pix);
	if (err != SLIM_E_OK) {
		if (err == SLIM_E_NOMEM) {
			TScriptEngine_SetMemoryError(in_engine);
		} else if (err == SLIM_E_INVAL) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR);
		}
		return err;
	}
	target_pane = TNetDoc_BrowserPane(target_netdoc);
	if (target_pane) {
		editor = TBrowserPane_PageEditor(target_pane);
		element_pix = TPageEditor_NewElement(editor, slim_nil, slim_nil);
		if (element_pix == slim_pix_nil) {
			TScriptEngine_SetMemoryError(in_engine);
			return SLIM_E_NOMEM;
		}
		outline = TNetDoc_PageOutline(target_netdoc);
		outline_item = TPageOutline_LocateItem(outline, new_outline_pix);
		SLIM_ASSERT(outline_item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
		outline_item->fEditorElement = element_pix;
		outline_item->fFlag |= SLIM_OUTLINEITEM_BY_CREATELEMENTNS;
		TPageOutline_UnlocateItem(outline, new_outline_pix);
		/* Ugh!: should create depot pix? */
	}

	obj = DOMBind_CreateNodeObj(in_bind_class, in_engine, in_window_pix,
								 new_outline_pix, SLIM_DOM_READWRITE, -1 /* auto supply */, slim_nil);
	if (obj) {
		*out_obj = obj;
		if (out_outline_pix) {
			*out_outline_pix = new_outline_pix;
		}
		return SLIM_E_OK;
	}
	return SLIM_E_NOMEM;
}

void
DOMUtil_Method_NewImage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TBrowserPane *pane;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info;
	TOutlineNameID nameid;
	TOutlineItem_Element *outline_item;
	slim_pix new_outline_pix, element_pix, attr_pix;
	slim_int err, len;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TDOMBind *bind;
	TDOMValue value;
	TDOMObj obj;
	slim_int width, height, items;
	slim_bool set_width, set_height;
	slim_char buf[11];
	TOutlineAttributesWriter writer;

	SLIM_INT_UNINITIALIZE(width);
	SLIM_INT_UNINITIALIZE(height);

	set_width = set_height = slim_false;
	if (TDOMArgs_Length(in_argv) > 0) {
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &width)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
		set_width = slim_true;
	}
	if (TDOMArgs_Length(in_argv) > 1) {
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &height)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
		set_height = slim_true;
	}
	
	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	bind = TScriptEngine_GetBind(in_engine);
	pane = bind->fSelfPane;
	netdoc = TBrowserPane_NetDoc(pane);
	/* Verify if DOM attribute/method are supported */
	if (!(netdoc->fFlag & SLIM_NETDOC_DOMHTML_SUPPORTED)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
		return;
	}
	err = TNetDoc_CreateElement(netdoc,
								SLIM_T("img"), 3, SLIM_CHARSET_US_ASCII, &new_outline_pix);
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOMEM);
	if (err == SLIM_E_OK) {
		outline = TBrowserPane_PageOutline(pane);
		items = 0;
		if (set_height)
			items++;
		if (set_width)
			items++;
		if (items > 0) {
			if (!TOutlineAttributesWriter_Start(&writer, outline))
				goto memory_error;
			schema_store = &TBrowserPane_Browser(pane)->fSchemaStore;
			info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_HTML);
			if (set_width) {
				TOutlineNameID_TK_Init(&nameid, info, &SLIM_TOKEN_HTAT_width->fBase);
				len = slim_format_int(&buf[0], width);
				if (!TOutlineAttributesWriter_AppendItem(&writer, &nameid, &buf[0], len, SLIM_FLAG_NONE)) {
					TOutlineAttributesWriter_End(&writer, slim_nil);
					goto memory_error;
				}
			}
			if (set_height) {
				TOutlineNameID_TK_Init(&nameid, info, &SLIM_TOKEN_HTAT_height->fBase);
				len = slim_format_int(&buf[0], height);
				if (!TOutlineAttributesWriter_AppendItem(&writer, &nameid, &buf[0], len, SLIM_FLAG_NONE)) {
					TOutlineAttributesWriter_End(&writer, slim_nil);
					goto memory_error;
				}
			}
			TOutlineAttributesWriter_End(&writer, &attr_pix);
			outline_item = TPageOutline_LocateItem(outline, new_outline_pix);
			outline_item->fAttrPix = attr_pix;
			TPageOutline_UnlocateItem(outline, new_outline_pix);
		}
		element_pix = TPageEditor_NewElement(TBrowserPane_PageEditor(pane), slim_nil, slim_nil);
		if (element_pix == slim_pix_nil)
			goto memory_error;
		outline_item = TPageOutline_LocateItem(outline, new_outline_pix);
		SLIM_ASSERT(outline_item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
		outline_item->fEditorElement = element_pix;
		TPageOutline_UnlocateItem(outline, new_outline_pix);

		if (TDOMBind_CreateWindowObj(bind, in_engine, TDOMObj_Nil, &value, pane,
									 slim_false /* not the first self window object */)) {
			obj = DOMBind_CreateNodeObj(bind_class, in_engine, TDOMObj_GetWindowPix(engine_class, TDOMValue_GetObj(&value)),
										 new_outline_pix, SLIM_DOM_READWRITE, -1 /* auto supply */, slim_nil);
			if (!TDOMObj_IsNil(obj)) {
				TScriptEngine_SetReturn_obj(in_engine, obj);
				return;
			}
		}
	}
memory_error:
	TScriptEngine_SetMemoryError(in_engine);
}

void
DOMUtil_Method_NewOption(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	/* new Option("text", "value", isDefaultSelectedFlag, isSelectedFlag) */
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TDOMBind *bind;
	TDOMValue domvalue;
	TDOMString text, value;
	TString cdata_value;
	TDOMObj obj;
	slim_pix outline_pix, pix, window_pix, text_pix;
	slim_int err;
	TPageInputInfo info;
	TPageInput *page_input;
	THTMLBox *box;
	TPageDepot *depot;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TBrowserPane *pane;
	slim_bool default_selected, selected;

	cdata_value = slim_nil;
	text = TDOMArgs_ToStringDefaultSS(in_engine, in_argv, 0, slim_nil, 0);
	if (!text)
		return;
	if (TDOMArgs_Length(in_argv) >= 2) {
		value = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!value) {
			TDOMString_Delete(text);
			return;
		}
	} else {
		value = slim_nil;
	}
	default_selected = TDOMArgs_ToBoolean(in_engine, in_argv, 2);
	selected = TDOMArgs_ToBoolean(in_engine, in_argv, 3);

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	bind = TScriptEngine_GetBind(in_engine);
	netdoc = TBrowserPane_NetDoc(bind->fSelfPane);
	/* Verify if DOM attribute/method are supported */
	if (!(netdoc->fFlag & SLIM_NETDOC_DOMHTML_SUPPORTED)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
		goto failed;
	}
	/* Ugh!: which pane? */
	pane = TNetDoc_BrowserPane(netdoc);
	if (!TDOMBind_CreateWindowObj(bind, in_engine, TDOMObj_Nil, &domvalue, pane, slim_false /* not the first self window object */))
		goto failed;
	window_pix = TDOMObj_GetWindowPix(engine_class, TDOMValue_GetObj(&domvalue));
	err = DOMUtil_CreateElement(bind_class, in_engine, window_pix, SLIM_T("option"), 6, &outline_pix, &obj);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOMEM);
		goto failed;
	}

	outline = TNetDoc_PageOutline(netdoc);
	depot = TNetDoc_PageDepot(netdoc);

	TPageInputInfo_Initialize(&info, outline_pix, TPageOutline_ContentStringCharSet(outline));
	info.fInputType = SLIM_PAGEINPUT_OPTION;
	if (value) {
		cdata_value = slim_www_make_html_cdata_string(TDOMString_Lock(value), TDOMString_Length(value), pane, info.fCharset, info.fCharset, SLIM_CDATAFMT_CASE_INPUTVALUE);
		TDOMString_Unlock(value);
		if (!cdata_value) {
			TScriptEngine_SetMemoryError(in_engine);
			goto failed;
		}
		info.fDefaultValue.s = TString_Lock(cdata_value);
		info.fDefaultValue.len = TString_Length(cdata_value);
	}
	info.fCDATA.s = TDOMString_Lock(text);
	info.fCDATA.len = TDOMString_Length(text);
	info.fDefaultSelected = default_selected;
	/* Ugh!: other params */
	pix = TPageDepot_NewPageOption(depot, &info);
	TDOMString_Unlock(text);
	if (cdata_value) {
		TString_Unlock(cdata_value);
		TString_Delete(cdata_value);
	}
	if (!pix) {
		TScriptEngine_SetMemoryError(in_engine);
		goto failed;
	}
	page_input = TPageDepot_LocateItem(depot, pix);
	if (selected)
		page_input->uOption.fControlFlag |= SLIM_PAGEINPUT_FLAG_CURRENT_SELECTED;
	else
		page_input->uOption.fControlFlag &= ~SLIM_PAGEINPUT_FLAG_CURRENT_SELECTED;
	TPageDepot_UnlocateItem(depot, pix);

	TPageDepot_ChainChildLast(depot, TPageDepot_FirstChild(depot, depot->fPageFormList), pix);
	box = TPageOutline_LocateItem(outline, outline_pix);
	box->uInputElement.fPageInput = pix;
	TPageOutline_UnlocateItem(outline, outline_pix);

	text_pix = TNetDoc_CreateTextNode(netdoc, TDOMString_Lock(text), TDOMString_Length(text), SLIM_OUTLINE_TEXTFLAG_NONE);
	TDOMString_Unlock(text);
	if (!text_pix) {
		TScriptEngine_SetMemoryError(in_engine);
		goto failed;
	}
	TPageOutline_ChainChildLast(outline, outline_pix, text_pix);

	TScriptEngine_SetReturn_obj(in_engine, obj);
	/* fall through */

failed:
	TDOMString_Delete(text);
	if (value != slim_nil)
		TDOMString_Delete(value);
}

static slim_int
DOMUtil_CreateElementForCloneNode(TScriptEngine in_engine, TNetDoc *in_netdoc, slim_pix in_outline_pix, slim_bool in_deep)
{
	slim_pix child_pix, element_pix;
	slim_int dir;
	TOutlineItem_Element *outline_item;
	TPageOutline *outline;
	TPageEditor *editor;
	TBrowserPane *pane;
	TPageOutlineTraverse trav;

	pane = TNetDoc_BrowserPane(in_netdoc);
	if (pane == slim_nil) {
		return SLIM_E_OK;
	}
	editor = TBrowserPane_PageEditor(pane);

	outline = TNetDoc_PageOutline(in_netdoc);
	outline_item = TPageOutline_LockItem(outline, in_outline_pix);
	if (outline_item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) {
		if (outline_item->fEditorElement == slim_pix_nil) {
			element_pix = TPageEditor_NewElement(editor, slim_nil, slim_nil);
			if (element_pix == slim_pix_nil) {
				TPageOutline_UnlockItem(outline, in_outline_pix);
				TScriptEngine_SetMemoryError(in_engine);
				return SLIM_E_NOMEM;
			}
			outline_item->fEditorElement = element_pix;
		}
	} else {
		/* as it is not ELEMENT, it is not need to create element for its children */
		TPageOutline_UnlockItem(outline, in_outline_pix);
		return SLIM_E_OK;
	}
	TPageOutline_UnlockItem(outline, in_outline_pix);

	if (!in_deep) {
		return SLIM_E_OK;
	}

	TPageOutlineTraverse_Initialize(&trav, in_outline_pix, SLIM_DOWN);
	TPageOutlineTraverse_Next(&trav, outline, &child_pix, &dir);
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_outline_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, outline, &child_pix, &dir);
		if (dir == SLIM_DOWN) {
			outline_item = TPageOutline_LockItem(outline, child_pix);
			if (outline_item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) {
				if (outline_item->fEditorElement == slim_pix_nil) {
					element_pix = TPageEditor_NewElement(editor, slim_nil, slim_nil);
					if (element_pix == slim_pix_nil) {
						TPageOutline_UnlockItem(outline, child_pix);
						TScriptEngine_SetMemoryError(in_engine);
						return SLIM_E_NOMEM;
					}
					outline_item->fEditorElement = element_pix;
				}
			}
			TPageOutline_UnlockItem(outline, child_pix);
		}
	}

	return SLIM_E_OK;
}

slim_int
DOMUtil_ClonePix(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	TNetDoc *in_target_netdoc, slim_pix in_tree_pix, slim_bool in_deep, slim_pix *out_pix)
{
	slim_pix new_outline_pix;
	slim_int err;

	err = TNetDoc_ImportNodeX(in_target_netdoc, in_target_netdoc, in_tree_pix, in_deep, &new_outline_pix, slim_www_register_script_listener);
	if (err == SLIM_E_NOTSUPPORTED) {
		return err;
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
		return err;
	}

	err = DOMUtil_CreateElementForCloneNode(in_engine, in_target_netdoc, new_outline_pix, in_deep);
	if (err != SLIM_E_OK) {
		return err;
	}

	*out_pix = new_outline_pix;

	return SLIM_E_OK;
}

slim_int
DOMUtil_CloneNode(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	TNetDoc *in_target_netdoc, slim_pix in_tree_pix, slim_bool in_deep, TDOMObj *out_obj)
{
	slim_int err;
	slim_pix new_outline_pix;
	TDOMObj obj;

	err = DOMUtil_ClonePix(in_bind_class, in_engine, in_window_pix, in_target_netdoc, in_tree_pix,
							in_deep, &new_outline_pix);
	if (err != SLIM_E_OK) {
		return err;
	}
	obj = DOMBind_CreateNodeObj(in_bind_class, in_engine, in_window_pix,
		new_outline_pix, SLIM_DOM_READWRITE, -1 /* auto supply */, slim_nil);
	if (obj) {
		*out_obj = obj;
		return SLIM_E_OK;
	}
	return SLIM_E_NOMEM;
}

slim_int
DOMUtil_ImportNode(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	TNetDoc *in_target_netdoc, TNetDoc *in_src_netdoc, slim_pix in_src_tree_pix, slim_bool in_deep, TDOMObj *out_obj)
{
	slim_pix new_outline_pix, element_pix;
	TDOMObj obj;
	slim_int err;
	TOutlineItem_Element *outline_item;
	TPageOutline *outline;
	TPageEditor *editor;
	TBrowserPane *target_pane;

	err = TNetDoc_ImportNodeX(in_target_netdoc, in_src_netdoc, in_src_tree_pix, in_deep, &new_outline_pix, slim_www_register_script_listener);
	if (err == SLIM_E_NOTSUPPORTED) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
		return err;
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
		return err;
	}

	outline = TNetDoc_PageOutline(in_target_netdoc);
	outline_item = TPageOutline_LockItem(outline, new_outline_pix);
	if (outline_item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) {
		if (outline_item->fEditorElement == slim_pix_nil) {
			target_pane = TNetDoc_BrowserPane(in_target_netdoc);
			if (target_pane) {
				editor = TBrowserPane_PageEditor(target_pane);
				element_pix = TPageEditor_NewElement(editor, slim_nil, slim_nil);
				if (element_pix == slim_pix_nil) {
					TPageOutline_UnlockItem(outline, new_outline_pix);
					TPageOutline_DeleteNode(outline, new_outline_pix);
					TScriptEngine_SetMemoryError(in_engine);
					return SLIM_E_NOMEM;
				}
				outline_item->fEditorElement = element_pix;
			}
		}
		/* Ugh!: should create depot pix? */
	}
	TPageOutline_UnlockItem(outline, new_outline_pix);

	obj = DOMBind_CreateNodeObj(in_bind_class, in_engine, in_window_pix,
		new_outline_pix, SLIM_DOM_READWRITE, -1 /* auto supply */, slim_nil);
	if (obj) {
		*out_obj = obj;
		return SLIM_E_OK;
	}
	TPageOutline_DeleteNode(outline, new_outline_pix);
	/* Ugh!: should delete editor element before leaving the function */
	return SLIM_E_NOMEM;
}

slim_bool
DOMUtil_IsWaitForEditor(TNetDoc *in_netdoc, slim_pix in_outline_pix)
{
	if (TNetDoc_IsWaitForFormat(in_netdoc, in_outline_pix))
		return slim_true;
	return slim_false;
}

slim_int
DOMUtil_FindEventType(slim_char **inout_str, slim_int *inout_len, slim_bool in_remove_prefix)
{
	TDOMEventInfo *domev_info;
	slim_char *str;
	slim_int len, type;

	str = *inout_str;
	len = *inout_len;

	if (in_remove_prefix) {
		/* check event name prefix 'on' */
		if (len < 2 || str[0] != SLIM_C('o') || str[1] != SLIM_C('n'))
			return SLIM_PAGEEVENT_TYPEID_NONE;
		SLIM_SS_FORWARD(str, len, 2);
	}

	domev_info = DOMEventInfo_CaseFindSS(str, len);
	if (domev_info == slim_nil) {
		type = SLIM_PAGEEVENT_TYPEID_USER;
	} else {
		type = domev_info->fBase.fID;	/* SLIM_TKID_DOMEV_xxx is equal to SLIM_PAGEEVENT_TYPEID_xxx */
		if (PageEventTypeID_Module(type) == SLIM_DOMEVENT_MODULE_NONE)
			type = SLIM_PAGEEVENT_TYPEID_USER;
	}
	*inout_str = str;
	*inout_len = len;
	return type;
}

slim_int
DOM822Util_FindEventType(sii_wchar **inout_str, slim_int *inout_len)
{
	TDOMEventInfo *domev_info;
	sii_wchar *str;
	slim_int len, type;

	str = *inout_str;
	len = *inout_len;


#ifndef STB_PATCHES_ST20
	domev_info = DOM822AttrInfo_CaseFindSS(str, len);
#else
	domev_info = (TDOMEventInfo *) DOM822AttrInfo_CaseFindSS(str, len);
#endif
	if (domev_info == slim_nil)
	{
		type = SLIM_PAGEEVENT_TYPEID_USER;
	} else {
#ifdef SLIM_CONFIG_USE_HBBTV
		type = DOM822EventInfo_EventType(domev_info->fBase.fID); 	/* SLIM_TKID_DOMEV_xxx is equal to SLIM_PAGEEVENT_TYPEID_xxx */
		if (PageEventTypeID_Module(type) == SLIM_DOMEVENT_MODULE_NONE)
			type = SLIM_PAGEEVENT_TYPEID_USER;
#endif
	}
	*inout_str = str;
	*inout_len = len;
	return type;
}

static slim_int
TDOMObj_GetEventTargetPix(TScriptEngine in_engine, TDOMObj in_obj, slim_bool in_get,
	TPageDepot **out_depot, slim_pix *out_event_target_pix, TNetDoc **out_netdoc, slim_pix *out_tree_pix)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class;
	TNetDoc *netdoc;
	TBrowserPane *pane;
	slim_pix tree_pix;
	slim_int iftype;

	*out_depot = slim_nil;
	*out_event_target_pix = slim_pix_nil;
	if (out_netdoc) {
		*out_netdoc = slim_nil;
	}
	if (out_tree_pix) {
		*out_tree_pix = slim_pix_nil;
	}
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	if (iftype == SLIM_DOM0_IF_Window) {
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane) || !TBrowserPane_IsStarted(pane)) {
			return SLIM_E_OK;
		}
		netdoc = TBrowserPane_NetDoc(pane);
		if (!(netdoc->fFlag & SLIM_NETDOC_DOMHTML_SUPPORTED)) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
			return SLIM_E_NOTFOUND;
		}
		tree_pix = TPageOutline_Root(TNetDoc_PageOutline(netdoc));
	} else if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Document, iftype)) {
		if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix))
			return SLIM_E_OK;
	} else if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype)) {
		if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
			return SLIM_E_OK;
		}
	} else {
		return SLIM_E_OK;
	}

	if (!in_get) {
		if (!(TNetDoc_OutlineEventTarget(netdoc, tree_pix, out_depot, out_event_target_pix))) {
			TScriptEngine_SetMemoryError(in_engine);
			return SLIM_E_NOMEM;
		}
	} else {
		TNetDoc_FindOutlineEventTarget(netdoc, tree_pix, out_depot, out_event_target_pix);
	}
	if (out_netdoc) {
		*out_netdoc = netdoc;
	}
	if (out_tree_pix) {
		*out_tree_pix = tree_pix;
	}
	return SLIM_E_OK;
}

void
DOMUtil_GCUnlockEventListenerObj(TBrowser *in_browser, TPageEventListener_Script *in_listener)
{
	TScriptEngineClass *engine_class;
	TDOMObj obj;

	SLIM_ASSERT((in_listener->fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT) ||
		(in_listener->fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_DOM));
	SLIM_ASSERT(in_listener->fFunction);

	obj = (TDOMObj)in_listener->fFunction;
	if (obj != slim_nil) {
		engine_class = &in_browser->fJavaScriptCoreClass;
		TDOMObj_GCUnlock(engine_class, obj);
	}
}

slim_bool
DOMUtil_AddEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_listener_obj,
	slim_int in_event_type, slim_char *in_event_name_s, slim_int in_event_name_len, slim_int in_flag)
{
	slim_int err;
	slim_pix event_target_pix, listener_pix;
	TPageDepot *depot;
	TPageEventTarget *event_target;

	err = TDOMObj_GetEventTargetPix(in_engine, in_obj, slim_false /* set */, &depot, &event_target_pix, slim_nil, slim_nil);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOMEM || err == SLIM_E_NOTSUPPORTED);
		return slim_false;
	}
	if (depot == slim_nil) {
		return slim_true;
	}
	SLIM_ASSERT(event_target_pix != slim_pix_nil);
	/* discard identical EventListener */
	listener_pix = TPageDepot_FindDOMListener(depot, event_target_pix,
		in_event_type, in_event_name_s, in_event_name_len, (slim_opaque)in_listener_obj, in_flag);
	if (listener_pix != slim_pix_nil)
		return slim_true;

	/* [loom]: lock in_listener_obj in GC root set */
	if (!TDOMObj_GCLock(TScriptEngine_Class(in_engine), in_listener_obj)) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}

	/* find removed DOMListener and reuse it */
	listener_pix = TPageDepot_FindDOMListener(depot, event_target_pix,
		in_event_type, in_event_name_s, in_event_name_len, (slim_opaque)slim_nil, in_flag);
	if (listener_pix != slim_pix_nil) {
		TPageDepot_OverrideScriptListener(depot, listener_pix, (slim_opaque)in_listener_obj);
		return slim_true;
	}

	listener_pix = TPageDepot_NewDOMListener(depot,
		in_event_type, in_event_name_s, in_event_name_len, (slim_opaque)in_listener_obj, in_flag);
	if (listener_pix == slim_pix_nil) {
		TDOMObj_GCUnlock(TScriptEngine_Class(in_engine), in_listener_obj);
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}
	TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);
	event_target = TPageDepot_LocateItem(depot, event_target_pix);
	event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_SCRIPT_APPENDED;
	TPageDepot_UnlocateItem(depot, event_target_pix);
	return slim_true;
}

slim_int
DOMUtil_RemoveEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_listener_obj,
	slim_int in_event_type, slim_char *in_event_name_s, slim_int in_event_name_len, slim_int in_flag)
{
	slim_int err;
	slim_pix event_target_pix, listener_pix;
	TPageDepot *depot;

	err = TDOMObj_GetEventTargetPix(in_engine, in_obj, slim_true /* get */, &depot, &event_target_pix, slim_nil, slim_nil);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOMEM || err == SLIM_E_NOTSUPPORTED);
		return err;
	}
	if ((depot == slim_nil) || (event_target_pix == slim_pix_nil)) {
		return SLIM_E_OK;
	}
	listener_pix = TPageDepot_FindDOMListener(depot, event_target_pix,
		in_event_type, in_event_name_s, in_event_name_len, (slim_opaque)in_listener_obj, in_flag);
	if (listener_pix == slim_pix_nil)
		return SLIM_E_OK;
	TPageDepot_OverrideScriptListener(depot, listener_pix, slim_nil);
	return SLIM_E_OK;
}

slim_bool
DOMUtil_GetSetEventListener(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
	slim_int in_event_type, TDOMValue *out_val, slim_bool in_get)
{
	slim_pix root_pix, tree_pix, body_pix, event_target_pix, listener_pix, window_pix;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TPageDepot *depot;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TDOMObj fobj, global_obj;
	TPageEventListener *listener;
	TPageDepotScriptEngine *page_depot_script_engine;
	slim_char *s;
	slim_int err;
	slim_bool global_scope, is_func;

	if (in_event_type == -1)
		return slim_false;

	engine_class = TScriptEngine_Class(in_engine);
	if ((in_objiftype == SLIM_DOM1_IF_HTMLBodyElement) &&
		(in_event_type == SLIM_PAGEEVENT_TYPEID_LOAD || in_event_type == SLIM_PAGEEVENT_TYPEID_UNLOAD)) {
		if (TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
			tree_pix = TPageOutline_Root(TNetDoc_PageOutline(netdoc));
			if (!in_get) {
				if (!(TNetDoc_OutlineEventTarget(netdoc, tree_pix, &depot, &event_target_pix))) {
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
			} else {
				TNetDoc_FindOutlineEventTarget(netdoc, tree_pix, &depot, &event_target_pix);
			}
		} else {
			netdoc = slim_nil; tree_pix = slim_pix_nil;
			depot = slim_nil; event_target_pix = slim_pix_nil;
		}
		err = SLIM_E_OK;
	} else {
		err = TDOMObj_GetEventTargetPix(in_engine, in_obj, in_get, &depot, &event_target_pix, &netdoc, &tree_pix);
	}
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOMEM || err == SLIM_E_NOTSUPPORTED);
		return slim_false;
	}
	if (in_get) {
		if ((depot == slim_nil) || (event_target_pix == slim_pix_nil)) {
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		/* Ugh!: capturing... */
		listener_pix = TPageDepot_FindEventListenerEvenIfDisabled(depot, event_target_pix,
			SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT, in_event_type);
		/* Ugh!: script type? */
		TDOMValue_SetNull(out_val);
		if (listener_pix) {
			listener = TPageDepot_LockItem(depot, listener_pix);
			if (!(listener->uScript.fListenerFlag & SLIM_PAGELISTENER_FLAG_SCRIPT_FUNCTION)
				&& listener->uScript.fScript) {
				page_depot_script_engine = TPageDepot_FindScriptEngine(depot, SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
				if (!page_depot_script_engine || !page_depot_script_engine->fContext) {
					TPageDepot_UnlockItem(depot, listener_pix);
					goto memory_error;
				}
				outline = TNetDoc_PageOutline(netdoc);
				root_pix = TPageOutline_Root(outline);
				if (TScriptEngine_CheckSupportESMP(in_engine) && in_objiftype == SLIM_DOM0_IF_Window) {
					body_pix = TPageOutline_FindHTMLBodyElement(outline);
					if (body_pix)
						tree_pix = body_pix;
				}
				bind_class = TScriptEngineClass_GetBindClass(engine_class);
				global_obj = TJSContext_GObj((TJSContext)page_depot_script_engine->fContext);
				window_pix = TDOMObj_GetWindowPix(engine_class, global_obj);
				if (tree_pix != root_pix) {
					global_scope = slim_false;
				} else if (in_objiftype == SLIM_DOM0_IF_Window) {
					global_scope = slim_true;
				} else {
					global_scope = slim_false;
				}
				s = TString_Lock(listener->uScript.fScript);
				fobj = DOMBind_CreateEventListenerObj(bind_class, in_engine,
					global_scope, global_obj, window_pix, tree_pix, s, slim_strlen(s), 1);	/* Ugh!: */
				TString_Unlock(listener->uScript.fScript);
				if (fobj == slim_nil) {
					TPageDepot_UnlockItem(depot, listener_pix);
					goto memory_error;
				}
				TPageDepot_OverrideScriptListener(depot, listener_pix, (slim_opaque)fobj);
			}
			if ((listener->uScript.fListenerFlag & SLIM_PAGELISTENER_FLAG_SCRIPT_FUNCTION)
				&& listener->uScript.fFunction) {
				TDOMValue_SetObj(out_val, engine_class, (TDOMObj)listener->uScript.fFunction);
			}
			TPageDepot_UnlockItem(depot, listener_pix);
		}
		return slim_true;
	} else {
		if (depot == slim_nil) {
			return slim_true;
		}
		SLIM_ASSERT(event_target_pix != slim_pix_nil);
		if (TDOMValue_IsObj(out_val)) {
			fobj = TDOMValue_GetObj(out_val);
		} else {
			fobj = slim_nil;
		}
		if (fobj != slim_nil) {
			/* Set script object in GC root */
			if (!TDOMObj_GCLock(TScriptEngine_Class(in_engine), fobj))
				goto memory_error;
		}
		is_func = TDOMValue_IsFObj(out_val);
		if (TPageDepot_ReplaceScriptListenerX(depot, event_target_pix, in_event_type, (slim_opaque)fobj, is_func, slim_nil, 0) == slim_pix_nil) {
			if (fobj != slim_nil)
				TDOMObj_GCUnlock(TScriptEngine_Class(in_engine), fobj);
			goto memory_error;
		}
		return slim_true;
	}

memory_error:
	TScriptEngine_SetMemoryError(in_engine);
	return slim_false;
}

slim_int
DOMUtil_AppendTextData(TNetDoc *in_netdoc, slim_pix in_pix, slim_char *in_data, slim_int in_data_len, TInvokerInfo *in_invoker)
{
	TStringFormatCookie cookie;
	slim_char *str;
	slim_int off, len, err;
	TPageOutline *outline;
	TOutlineItem *item;
	TString data;
	slim_bool ok;

	outline = TNetDoc_PageOutline(in_netdoc);

	item = TPageOutline_LocateItem(outline, in_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT ||
		item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_COMMENT ||
		item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_CDATASECTION);
	off = item->uCharacterData.fOffset;
	len = item->uCharacterData.fLength;
	TPageOutline_UnlocateItem(outline, in_pix);

	str = TPageOutline_LockContentString(outline, off);
	data = String_NewSS(str, len);
	TPageOutline_UnlockContentString(outline);
	if (!data)
		return SLIM_E_NOMEM;

	TString_ContinueFormat(data, &cookie, len);
	ok = TString_FormatSS(data, &cookie, in_data, in_data_len);
	len = TString_EndFormat(data, &cookie);
	if (!ok) {
		TString_Delete(data);
		return SLIM_E_NOMEM;
	}

	str = TString_Lock(data);
	err = TNetDoc_ModifyTextData(in_netdoc, in_pix, str, len, in_invoker);
	TString_Unlock(data);
	TString_Delete(data);

	return err;
}

slim_int
DOMUtil_ReplaceTextData(TDOMBind *in_bind, TNetDoc *in_netdoc, slim_pix in_pix, slim_int in_offset, slim_int in_count,
	slim_char *in_data, slim_int in_data_len, TInvokerInfo *in_invoker)
{
	TPageOutline *outline = TNetDoc_PageOutline(in_netdoc);
	slim_int off, len, err;
	slim_int offset_bytes, count_bytes;
	slim_char *str;
	TOutlineItem *item;
	TString data;

	err = TNetDoc_CalcOffsetBytesCountBytes(
		in_netdoc, in_pix, in_offset, in_count, &offset_bytes, &count_bytes);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_INVAL);
		return err;
	}

	SLIM_ASSERT(offset_bytes >= 0);
	SLIM_ASSERT(count_bytes >= 0);

	item = TPageOutline_LocateItem(outline, in_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT ||
		item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_COMMENT ||
		item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_CDATASECTION);
	off = item->uCharacterData.fOffset;
	len = item->uCharacterData.fLength;
	TPageOutline_UnlocateItem(outline, in_pix);

	str = TPageOutline_LockContentString(outline, off);
	data = String_NewSS(str, len);
	TPageOutline_UnlockContentString(outline);
	if (!data)
		return SLIM_E_NOMEM;
	TString_SpliceX(data, offset_bytes, count_bytes, &len);
	if (!TString_InsertSS(data, offset_bytes, in_data, in_data_len)) {
		TString_Delete(data);
		return SLIM_E_NOMEM;
	}
	str = TString_Lock(data);
	len += in_data_len;
	err = TNetDoc_ModifyTextData(in_netdoc, in_pix, str, len, in_invoker);
	TString_Unlock(data);
	TString_Delete(data);

	if (err == SLIM_E_OK) {
		TDOMBind_NotifyReplaceTextData(in_bind, in_netdoc, in_pix, offset_bytes, count_bytes, in_data_len);
	}
	return err;
}

slim_int
DOMUtil_MakeTextDataSS(TNetDoc *in_netdoc, slim_pix in_pix, slim_int in_offset, slim_int in_count, TDOMString *out_ss)
{
	TPageOutline *outline = TNetDoc_PageOutline(in_netdoc);
	slim_int off, err;
	slim_int offset_bytes, count_bytes;
	slim_char *str;
	TOutlineItem *item;
	TDOMString ss;

	err = TNetDoc_CalcOffsetBytesCountBytes(
		in_netdoc, in_pix, in_offset, in_count, &offset_bytes, &count_bytes);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_INVAL);
		return err;
	}

	SLIM_ASSERT(offset_bytes >= 0);
	SLIM_ASSERT(count_bytes >= 0);

	item = TPageOutline_LocateItem(outline, in_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT ||
		item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_COMMENT ||
		item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_CDATASECTION);
	off = item->uCharacterData.fOffset;
	TPageOutline_UnlocateItem(outline, in_pix);

	str = TPageOutline_LockContentString(outline, off + offset_bytes);
	ss = DOMString_NewSS(str, count_bytes);
	TPageOutline_UnlockContentString(outline);
	if (!ss)
		return SLIM_E_NOMEM;

	*out_ss = ss;
	return err;
}

slim_int
DOMUtil_SplitText(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_offset, TDOMObj *out_obj)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	slim_pix outline_pix;
	slim_int err;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	slim_pix new_outline_pix;
	TDOMObj new_obj;
	TInvokerInfo invoker;

	SLIM_ASSERT(in_offset >= 0);

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &outline_pix)) {
		return SLIM_E_GENERIC;
	}

	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_SplitText(netdoc, outline_pix, in_offset, &new_outline_pix, &invoker);
	if (SLIM_E_OK != err) {
		if (SLIM_E_WOULDBLOCK == err) {
			TScriptEngine_WouldBlock(in_engine);
		} else if (SLIM_E_INVAL == err) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		} else {
			SLIM_ASSERT(SLIM_E_NOMEM == err);
			TScriptEngine_SetMemoryError(in_engine);
		}
		return err;
	}

	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	new_obj = DOMBind_CreateNodeObj(bind_class, in_engine, window_pix, new_outline_pix, SLIM_DOM_READWRITE, -1 /* auto supply */, slim_nil);
	if (!new_obj) {
		return SLIM_E_NOMEM;
	}

	*out_obj = new_obj;

	return SLIM_E_OK;
}

slim_int
DOMUtil_SetElementAttributeSS(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_ml, TToken *in_token,
	slim_char *in_value, slim_int in_value_len)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	slim_pix tree_pix;
	slim_int err;
	slim_split_ss name_ss;
	TInvokerInfo invoker;

	SLIM_ASSERT(in_ml == SLIM_xxML_HTML);
	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		return SLIM_E_OK; /* do nothing */
	}
	SLIM_SPLIT_SS_SET(name_ss, HTMLAttrInfo_GetItemName(in_token->fID), HTMLAttrInfo_GetItemNameLen(in_token->fID));
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_SetElementAttributeNS(netdoc, tree_pix, slim_nil, slim_nil, &name_ss, in_value, in_value_len, &invoker);
	if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
		return err;
	} else if (err != SLIM_E_OK && err != SLIM_E_NOTSUPPORTED) {
		TScriptEngine_SetMemoryError(in_engine);
		return err;
	}
	return err;
}

slim_int
DOMUtil_SetElementAttribute(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_ml, TToken *in_token, TDOMValue *in_val)
{
	TDOMString dom_str;
	slim_char *str;
	slim_int len, err;

	dom_str = TDOMValue_ToDOMString(in_engine, in_val);
	if (!dom_str) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	str = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	err = DOMUtil_SetElementAttributeSS(in_engine, in_obj, in_ml, in_token, str, len);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	return err;
}

slim_int
DOMUtil_RemoveElementAttribute(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_ml, TToken *in_token)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	slim_pix tree_pix;
	slim_int err;
	slim_split_ss name_ss;
	TInvokerInfo invoker;

	SLIM_ASSERT(in_ml == SLIM_xxML_HTML);
	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		return SLIM_E_OK; /* do nothing */
	}
	SLIM_SPLIT_SS_SET(name_ss, HTMLAttrInfo_GetItemName(in_token->fID), HTMLAttrInfo_GetItemNameLen(in_token->fID));
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_RemoveElemAttrNS(netdoc, tree_pix, slim_nil, &name_ss, &invoker);
	if (err != SLIM_E_OK && err != SLIM_E_NOTSUPPORTED) {
		TScriptEngine_SetMemoryError(in_engine);
		return err;
	}
	return err;
}

slim_int
DOMUtil_GetSetTitleStr(TDOMBind *in_bind, TScriptEngine in_engine, TBrowserPane *in_pane,
	TDOMValue *out_val, slim_bool in_get)
{
	TString title;
	slim_int charset;
	TDOMString str;

	if (in_get) {
		if (in_pane->fTitle)
			str = DOMString_NewTS(in_pane->fTitle);
		else
			str = DOMString_NewSS(slim_nil, 0);
		if (str) {
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, str)) {
				return SLIM_E_NOMEM;
			}
			return SLIM_E_OK;
		} else {
			TDOMValue_SetNull(out_val);
			TScriptEngine_SetMemoryError(in_engine);
			return SLIM_E_NOMEM;
		}
	} else {
		title = slim_nil;
		str = TDOMValue_ToDOMString(in_engine, out_val);
		if (str) {
			title = String_NewSS(TDOMString_Lock(str), TDOMString_Length(str));
			TDOMString_Unlock(str);
			TDOMString_Delete(str);
		}
		if (title) {
			charset = TBrowserPane_InternalCharSet(in_bind->fSelfPane);
			TBrowserPane_SetTitle(in_pane, title, charset);
			TString_Delete(title);
			return SLIM_E_OK;
		} else {
			TScriptEngine_SetMemoryError(in_engine);
			return SLIM_E_NOMEM;
		}
	}
}

slim_int
TScriptEngine_MakeAnchorHrefURL(TScriptEngine in_engine, TDOMObj in_obj, TURLString *out_url)
{
	TPageDepot *depot;
	slim_pix element_pix, target_pix, listener_pix, tree_pix;
	TPageEventListener *listener;
	TPageEditor *editor;
	TEditorItem_Element *element;
	TURLString url;
	slim_int err, href_off, href_len;
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	TPageOutline *outline;
	THTMLBox *box;
	slim_char *s;
	TContentParser *parser = slim_nil;
	slim_int len;
	slim_char *cdata;
	
	err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &element_pix);
	if (err != SLIM_E_OK)
		return err;
	if (element_pix != slim_pix_nil) {
		element = TPageEditor_LocateItem(editor, element_pix);
		target_pix = element->fEventTarget;
		TPageEditor_UnlocateItem(editor, element_pix);
		if (target_pix != slim_pix_nil) {
			depot = TPageEditor_PageDepot(editor);
			listener_pix = TPageDepot_FindEventListenerByType(depot, target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR);
			if (listener_pix != slim_pix_nil) {
				listener = TPageDepot_LocateItem(depot, listener_pix);
				url = listener->uSrcAnchor.fURL;
				TPageDepot_UnlocateItem(depot, listener_pix);
				if (url) {
					*out_url = URLString_NewUS(url);
				} else {
					*out_url = slim_nil;
				}
				return SLIM_E_OK;
			}
		}
	}
	
	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
	outline = TNetDoc_PageOutline(netdoc);
	parser = &netdoc->fContentParserStore.uContentParser;
	
	box = TPageOutline_LockItem(outline, tree_pix);
	if (TPageOutline_FindHTMLAttributeByTKID(outline, box->uElement.fBase.fAttrPix, SLIM_TKID_HTAT_href, &href_off, &href_len) &&
		href_off >= 0){
		slim_char *url_s;
		slim_int url_len;
		
		s = TPageOutline_LockContentString(outline, href_off);
		url_s = s;
		url_len = href_len;
		cdata = slim_nil;
		err = SLIM_E_OK;
		len = TContentParser_FormatCDATA(parser, slim_nil, s, href_len, TPageOutline_OriginalCharSet(outline), TPageOutline_OriginalCharSet(outline), SLIM_CDATAFMT_CASE_URL);
		if (len > 0) {
			cdata = slim_memory_alloc(len + 1);
			if (!cdata) {
				err = SLIM_E_NOMEM;
			} else {
				len = TContentParser_FormatCDATA(parser, cdata, s, href_len, TPageOutline_OriginalCharSet(outline), TPageOutline_OriginalCharSet(outline), SLIM_CDATAFMT_CASE_URL);
				if (len > 0) {
					url_s = cdata;
					url_len = len;
				}
			}
		}
		if (err == SLIM_E_OK) {
			err = slim_www_make_html_url_nocdata(TNetDoc_BaseURL(netdoc), url_s, url_len,
				TPageOutline_ContentStringCharSet(outline), TPageOutline_OriginalCharSet(outline),
				&netdoc->fClass->fBrowser->fURLSchemeInfoClass, out_url, slim_nil);
		}
		if (!cdata) {
			slim_memory_free(cdata);
		}
		TPageOutline_UnlockContentString(outline);
		if (err == SLIM_E_NOMEM) {
			TScriptEngine_SetMemoryError(in_engine);
			TPageOutline_UnlockItem(outline, tree_pix);
			return SLIM_E_NOMEM;
		}
	}else{
		err = SLIM_E_INVAL;
	}
	TPageOutline_UnlockItem(outline, tree_pix);
	if (err != SLIM_E_OK) {
		*out_url = URLString_NewSS(slim_nil, 0);
		if (*out_url == slim_nil) {
			TScriptEngine_SetMemoryError(in_engine);
			return SLIM_E_NOMEM;
		}
	}
	return SLIM_E_OK;
}

slim_int
TScriptEngine_setAttribute(TScriptEngine in_engine, TDOMObj in_obj, slim_char *in_name_s, slim_int in_name_len, TDOMString in_value)
{
	slim_char *value_s;
	slim_int value_len, err;
	slim_pix tree_pix;
	TNetDoc *netdoc;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_split_ss name_ss;
	TInvokerInfo invoker;

	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		return SLIM_E_GENERIC;
	}

	value_s = TDOMString_Lock(in_value);
	value_len = TDOMString_Length(in_value);
	SLIM_SPLIT_SS_SET(name_ss, in_name_s, in_name_len);
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_SetElementAttributeNS(netdoc, tree_pix, slim_nil, slim_nil, &name_ss, value_s, value_len, &invoker);
	TDOMString_Unlock(in_value);
	if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
		return err;
	}
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED || err == SLIM_E_NOMEM);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
	}
	return err;
}

slim_int
TScriptEngine_setAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, slim_split_ss *in_uri, slim_split_ss *in_prefix, slim_split_ss *in_localname,
	TDOMString in_value)
{
	slim_char *value_s;
	slim_int value_len, err;
	slim_pix tree_pix;
	TNetDoc *netdoc;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TInvokerInfo invoker;

	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		return SLIM_E_GENERIC;
	}

	value_s = TDOMString_Lock(in_value);
	value_len = TDOMString_Length(in_value);
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_SetElementAttributeNS(netdoc, tree_pix, in_uri, in_prefix, in_localname, value_s, value_len, &invoker);
	TDOMString_Unlock(in_value);
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED || err == SLIM_E_NOMEM || err == SLIM_E_WOULDBLOCK);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
	} else if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
	}
	return err;
}

void
TScriptEngine_setAttributeNodeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMArgs *in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class;
	TNetDoc *netdoc, *attr_netdoc;
	slim_int err, iftype;
	TDOMObj attr_obj, old_attr_obj, nodemap_obj, elem_obj;
	slim_pix tree_pix;
	TFixedString uri, prefix, localname;
	TDOMString value;
	slim_split_ss uri_ss, prefix_ss, localname_ss;

	err = TDOMArgs_GetDOMObj(in_argv, 0, &attr_obj);
	if (err != SLIM_E_OK || !attr_obj) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if (!TDOMObj_GetNodePix(engine_class, attr_obj, &attr_netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	TDOMObj_GetAttrNameValue(engine_class, attr_obj, &elem_obj, &uri, &prefix, &localname, &value);
	if (!TDOMObj_IsNil(elem_obj) && !TDOMObj_IsEqual(in_obj, elem_obj)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INUSE_ATTRIBUTE_ERR);
		return;
	}
	if (netdoc != attr_netdoc) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		return;
	}
	nodemap_obj = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
	if (!nodemap_obj)
		return;
	err = DOMUtil_SetAttrNodeMapNode(in_engine, nodemap_obj, attr_obj, &old_attr_obj);
	if (err == SLIM_E_NOMEM)
		return;

	if (uri) {
		SLIM_SPLIT_SS_SET(uri_ss, TFixedString_Lock(uri), TFixedString_Length(uri));
	} else {
		SLIM_SPLIT_SS_SET(uri_ss, slim_nil, 0);
	}
	if (prefix) {
		SLIM_SPLIT_SS_SET(prefix_ss, TFixedString_Lock(prefix), TFixedString_Length(prefix));
	} else {
 		SLIM_SPLIT_SS_SET(prefix_ss, slim_nil, 0);
	}
	SLIM_SPLIT_SS_SET(localname_ss, TFixedString_Lock(localname), TFixedString_Length(localname));
	
	err = TScriptEngine_setAttributeNS(in_engine, in_obj, &uri_ss, &prefix_ss, &localname_ss, value);
	if (uri)
		TFixedString_Unlock(uri);
	if (prefix)
		TFixedString_Unlock(prefix);
	TFixedString_Unlock(localname);

	if (err == SLIM_E_NOMEM) {
		if (old_attr_obj)
			TDOMObj_GCUnlock(engine_class, old_attr_obj);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED || err == SLIM_E_GENERIC);
	if (old_attr_obj) {
		TScriptEngine_SetReturn_obj(in_engine, old_attr_obj);
		TDOMObj_GCUnlock(engine_class, old_attr_obj);
	} else {
		TScriptEngine_SetReturn_null(in_engine);
	}
}

slim_int
TScriptEngine_UpdateAttrNodeValue(TScriptEngine in_engine, TDOMObj in_obj)
{
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMBindEntry *entry;
	TScriptEngineClass *engine_class;
	TDOMObj obj;
	slim_split_ss uri_ss, prefix_ss, localname_ss;
	slim_int err;

	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	
	/* Handling side effect of setting Attr::value/Node::nodeValue */
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
	obj = entry->fAttrNode.fNodeObj;
	TDOMBind_UnlocateEntry(bind, entry_pix);
	if (TDOMObj_IsNil(obj))
		return SLIM_E_OK;

	entry = TDOMBind_LockEntry(bind, entry_pix);
	
	if (entry->fAttrNode.fURI) {
		SLIM_SPLIT_SS_SET(uri_ss, TFixedString_Lock(entry->fAttrNode.fURI), TFixedString_Length(entry->fAttrNode.fURI));
	} else {
		SLIM_SPLIT_SS_SET(uri_ss, slim_nil, 0);
	}
	if (entry->fAttrNode.fPrefix) {
		SLIM_SPLIT_SS_SET(prefix_ss, TFixedString_Lock(entry->fAttrNode.fPrefix), TFixedString_Length(entry->fAttrNode.fPrefix));
	} else {
		SLIM_SPLIT_SS_SET(prefix_ss, slim_nil, 0);
	}
	SLIM_SPLIT_SS_SET(localname_ss, TFixedString_Lock(entry->fAttrNode.fLocalName), TFixedString_Length(entry->fAttrNode.fLocalName));
	err = TScriptEngine_setAttributeNS(in_engine, obj, &uri_ss, &prefix_ss, &localname_ss, entry->fAttrNode.fValue);
	TFixedString_Unlock(entry->fAttrNode.fLocalName);
	if (entry->fAttrNode.fPrefix)
		TFixedString_Unlock(entry->fAttrNode.fPrefix);
	if (entry->fAttrNode.fURI)
		TFixedString_Unlock(entry->fAttrNode.fURI);

	TDOMBind_UnlockEntry(bind, entry_pix);

	return err;
}

slim_bool
DOMUtil_IsValidQualifiedName(slim_split_ss *in_uri, slim_split_ss *in_qname, slim_split_ss *out_prefix, slim_split_ss *out_localname)
{
	slim_split_ss ss[2], tmp[2];

	SLIM_SPLIT_SS_SET(ss[0], in_qname->s, in_qname->len);

	if (!slim_splboth_char(&ss[0], SLIM_C(':'))) {
		SLIM_SPLIT_SS_SET(ss[0], ss[1].s, ss[1].len);
		SLIM_SPLIT_SS_SET(ss[1], slim_nil, 0);
	} else {
		if (ss[0].len == 0 || ss[1].len == 0) {
			return slim_false;
		}
		SLIM_SPLIT_SS_SET(tmp[0], ss[0].s, ss[0].len);
		if (slim_splboth_char(&tmp[0], SLIM_C(':'))) {
			return slim_false;
		}
	}

	/* ss[1] is prefix and ss[0] is localname */
	if (in_uri) {
		if (!in_uri->s && ss[1].len > 0) {
			return slim_false;
		}
		if (slim_ss_streq_ss(ss[1].s, ss[1].len, SLIM_T("xml"), 3)) {
			if (ss[0].len > 0 && !slim_ss_streq_ss(in_uri->s, in_uri->len, SLIM_T("http://www.w3.org/XML/1998/namespace"), 36)) {
				return slim_false;
			}
		}
		if (ss[1].len > 0 && slim_ss_streq_ss(ss[1].s, ss[1].len, SLIM_T("xmlns"), 5)
			|| ss[1].len == 0 && slim_ss_streq_ss(ss[0].s, ss[0].len, SLIM_T("xmlns"), 5)) {
			if (!slim_ss_streq_ss(in_uri->s, in_uri->len, SLIM_T("http://www.w3.org/2000/xmlns/"), 29)) {
				return slim_false;
			}
		} else if (slim_ss_streq_ss(in_uri->s, in_uri->len, SLIM_T("http://www.w3.org/2000/xmlns/"), 29)) {
			return slim_false;
		}
	}

	if (out_prefix) {
		SLIM_SPLIT_SS_SET(*out_prefix, ss[1].s, ss[1].len);
	}
	if (out_localname) {
		SLIM_SPLIT_SS_SET(*out_localname, ss[0].s, ss[0].len);
	}

	return slim_true;
}

slim_int TPageOutline_MakeSerializedXMLDOMString(TPageOutline *self, slim_pix in_start_pix, slim_pix in_end_pix, slim_int in_flag, TDOMString *out_string); /* in slim_dom1_attr.c */

slim_int
DOMUtil_SerializeToString(TScriptEngine in_engine, TDOMArgs* in_argv, TDOMString *out_string)
{
	slim_int err;
	TDOMObj node_obj;
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TDOMBindClass *bind_class;
	slim_int iftype;
	TString string;
	TDOMString domstring;
	TScriptEngineClass *engine_class;
	
	err = TDOMArgs_GetDOMObj(in_argv, 0, &node_obj);
	if (err != SLIM_E_OK || TDOMObj_IsNil(node_obj)) {
		return SLIM_E_GENERIC;
	}
	if (!TScriptEngine_CheckSameOriginPolicy(in_engine, node_obj, slim_nil, SLIM_DOM_SOP_TYPE_METHOD)) {
		return SLIM_E_EXCEPTION;
	}
	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodePix(engine_class, node_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		return SLIM_E_GENERIC;
	}
	if (TNetDoc_IsWaitForMutation(netdoc, tree_pix)) {
		return SLIM_E_WOULDBLOCK;
	}
	err = TPageOutline_MakeSerializedXMLString(TNetDoc_PageOutline(netdoc), tree_pix, tree_pix, SLIM_OUTLINE_SERIALIZE_INCLUDESELF, &string);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOMEM);
		return SLIM_E_NOMEM;
	}
	domstring = DOMString_NewTS(string);
	TString_Delete(string);
	if (!domstring) {
		return SLIM_E_NOMEM;
	}
	*out_string = domstring;
	return SLIM_E_OK;
}


/* [Loom] common implementation for progressive attribute/method */
void
DOMUtil_SilkwormToLoom(jsFState *in_js, TScriptEngine *out_engine, TDOMObj *out_this, TDOMObj *out_func)
{
	jsFExecContext *ctx;

	*out_engine = (TScriptEngine)jsbFThread_PeekUserData((jsbFThread*)in_js);
	if (jsFValue_IsVoid(*jsFState_PThis(in_js))) {
		/* Ugh!: [loom] special case for progressive constructor */
		*out_this = (TDOMObj)in_js->fGlobalObject;
	} else {
		*out_this = (TDOMObj)jsFValue_GetObject(*jsFState_PThis(in_js));
	}
	ctx = jsFState_CurrentContext(in_js);
	*out_func = (TDOMObj)ctx->fFunction; /* Ugh!: [loom] need macro */
}

static TDOMMethodProcInfo*
#ifdef SLIM_CONFIG_LOOM_DEBUG
DOMUtil_FindProcInfoX(TScriptEngine in_engine, TDOMObj in_obj, TDOMMethodInfo *in_method, slim_char *in_purpose)
#else
DOMUtil_FindProcInfoX(TScriptEngine in_engine, TDOMObj in_obj, TDOMMethodInfo *in_method)
#endif
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_int iftype, module;

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	module = DOMIF_GetModuleNum(iftype);

#ifdef SLIM_CONFIG_LOOM_DEBUG
	{
		sii_uc_split_ss name;
		slim_split_ss ss;

		(*bind_class->fModules.fEntry[module].fMethodFind)(&bind_class->fModules.fEntry[module], slim_nil, in_method->fBase.fID, slim_nil, &name);
		ss.s = DOMUtil_NewArchCharSetSSFromUTF16SS(name.s, name.chars, FCodec_CHARSET_ASCII, &ss.len);
		if (ss.s != slim_nil) {
			SLIM_DP(("%s method: %s", in_purpose, ss.s));
			DOMUtil_DeleteArchCharSetSS(ss.s);
		} else {
			SLIM_DP(("%s method", in_purpose));
		}
	}
#endif
	return &(bind_class->fModules.fEntry[module].fMethodProcTable[in_method->fBase.fID]); /* ugh!; range check */
}

#ifdef SLIM_CONFIG_LOOM_DEBUG
#define DOMUtil_FindProcInfo(e,o,m,p) DOMUtil_FindProcInfoX((e),(o),(m),(p))
#else
#define DOMUtil_FindProcInfo(e,o,m,p) DOMUtil_FindProcInfoX((e),(o),(m))
#endif


TDOMAttrProc
#ifdef SLIM_CONFIG_LOOM_DEBUG
DOMUtil_FindAttrProcX(TScriptEngine in_engine, TDOMObj in_obj, TDOMAttrInfo *in_attr, slim_char *in_purpose)
#else
DOMUtil_FindAttrProcX(TScriptEngine in_engine, TDOMObj in_obj, TDOMAttrInfo *in_attr)
#endif
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_int iftype, module;

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	module = DOMIF_GetModuleNum(iftype);

#ifdef SLIM_CONFIG_LOOM_DEBUG
	{
		sii_uc_split_ss name;
		slim_split_ss ss;

		(*bind_class->fModules.fEntry[module].fAttrFind)(&bind_class->fModules.fEntry[module], slim_nil, in_attr->fBase.fID, slim_nil, slim_nil, &name);
		ss.s = DOMUtil_NewArchCharSetSSFromUTF16SS(name.s, name.chars, FCodec_CHARSET_ASCII, &ss.len);
		if (ss.s != slim_nil) {
			SLIM_DP(("%s attr: %s", in_purpose, ss.s));
			DOMUtil_DeleteArchCharSetSS(ss.s);
		} else {
			SLIM_DP(("%s attr", in_purpose));
		}
	}
#endif
	return bind_class->fModules.fEntry[module].fAttrProcTable[in_attr->fBase.fID]; /* ugh!; range check */
}

static void
DOMUtil_MethodPreCheck(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs *in_args, slim_int in_module)
{
	TDOMMethodInfo *method_info;
	TDOMMethodProcInfo *info;
	slim_int iftype, module;

	iftype = TDOMObj_GetInterface(TScriptEngine_Class(in_engine), in_obj);
	module = DOMIF_GetModuleNum(iftype);
	if (module != in_module) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	method_info = (TDOMMethodInfo*)jsFCellFunctionProgressiveFX_UserData(iTJSObject_CellObject(in_func));
	SLIM_ASSERT(method_info != slim_nil);
	if (!TDOMObj_IsDOMObj(TScriptEngine_Class(in_engine), in_obj)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	info = DOMUtil_FindProcInfo(in_engine, in_obj, method_info, SLIM_T("PreCheck"));
	if (info != slim_nil && info->fPreCheckProc != slim_nil)
		(*info->fPreCheckProc)(in_engine, in_obj, in_func, in_args, (slim_opaque)method_info);
	else
		TScriptEngine_SetError(in_engine);
}

#ifdef SLIM_CONFIG_USE_HBBTV
slim_int
DOM822Util_DelayCall(TScriptEngine in_engine, TDOMObj in_obj) 
{
	slim_int ifTypeId = 0;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
#if 0
	return SLIM_E_OK;
#else
	if (slim_true == DOMExtUtil_IsObjectHbbtvPlugin(in_engine, in_obj)) {
		
		TNSPluginInfo info;
		TNSPlugin *plugin;
		slim_int err;
		slim_pix plugin_instance_pix;
		TNSPlugin_Instance* instance;

		ifTypeId = TDOMObj_GetInterface(engine_class, in_obj);
		
		err = TDOMObj_GetPluginInstance(in_engine, in_obj, &plugin, &plugin_instance_pix);
		if (err == SLIM_E_WOULDBLOCK) {
			SLIM_DP(("DOM822Util_DelayCall, [%d] delaying call to member of 0x%08x because TDOMObj_GetPluginInstance returned SLIM_E_WOULDBLOCK.", ifTypeId, in_obj));
			goto wouldblock; /* TDOMObj_GetPluginInstance() has set
			engine to correct state calling TScriptEngine_WouldBlock() */
		} /* if err != SLIM_E_WOULDBLOCK it's SLIM_E_OK; */
		
		if (slim_nil == plugin) {
			SLIM_DP(("DOM822Util_DelayCall, [%d] delaying call to member of 0x%08x because plugin-data could not be retrieved.", ifTypeId, in_obj));
			goto wouldblock; /* get out and let the JS engine try again */
		}
		
		TNSPlugin_LockInfo(plugin, plugin_instance_pix, slim_nil, &info);
		instance = info.fInstance;
		
		if (slim_nil == instance || (instance && !(instance->fFlag & SLIM_NSPLUGIN_FLAG_STARTED))) {
			SLIM_DP(("DOM822Util_DelayCall, [%d] delaying call to member of 0x%08x because OIPFInstanceID was not ready.", ifTypeId, in_obj));
			TNSPlugin_UnlockInfo(plugin, plugin_instance_pix, slim_nil, &info);
			goto wouldblock; /* get out and let the JS engine try again */
		}
		TNSPlugin_UnlockInfo(plugin, plugin_instance_pix, slim_nil, &info);
	}
	
	return SLIM_E_OK;
	
wouldblock:
	{
		slim_handle handleJSData = slim_nil;
		THbbTvGenericObjectValue * pluginJSData = slim_nil;
		slim_bool needToWait = slim_true;
		handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
		pluginJSData = (THbbTvGenericObjectValue*)slim_handle_lock(handleJSData);
		if(slim_nil == pluginJSData) {
			needToWait = slim_true;
		}
		else if (!pluginJSData->fIsAppendedToDOM) {
			needToWait = slim_false;
			SLIM_DP(("DOM822Util_DelayCall, [%d] no use to delay call to 0x%08x, because it was never appended to DOM.", ifTypeId, in_obj));
		}
		slim_handle_unlock(handleJSData);
		if (needToWait) {
			SLIM_DP(("DOM822Util_DelayCall, [%d] delaying call to 0x%08x now.", ifTypeId, in_obj));
			TScriptEngine_WouldBlock(in_engine);
			return SLIM_E_WOULDBLOCK;
		}
		return SLIM_E_OK;
	}
#endif
}
#endif /*SLIM_CONFIG_USE_HBBTV*/

static void
DOMUtil_MethodCall(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs *in_args)
{
	TDOMMethodInfo *method_info;
	TDOMMethodProcInfo *info;

#ifdef SLIM_CONFIG_USE_HBBTV
	if (SLIM_E_OK != DOM822Util_DelayCall(in_engine, in_obj)) {
		return;
	}
#endif /*SLIM_CONFIG_USE_HBBTV*/

	method_info = (TDOMMethodInfo*)jsFCellFunctionProgressiveFX_UserData(iTJSObject_CellObject(in_func));
	SLIM_ASSERT(method_info != slim_nil);
	info = DOMUtil_FindProcInfo(in_engine, in_obj, method_info, SLIM_T("Call"));
	if (info != slim_nil && info->fCCodeProc != slim_nil)
		(*info->fCCodeProc)(in_engine, in_obj, in_func, in_args);
}

static void
DOMUtil_CCodeCall(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs *in_args)
{
	TDOMMethodProcInfo *info;

	info = in_func->fValue.uCCode.fCCodeInfo;
	SLIM_ASSERT(info != slim_nil);
	if (info != slim_nil && info->fCCodeProc != slim_nil)
		(*info->fCCodeProc)(in_engine, in_obj, in_func, in_args);
}

void TScriptEngine_QuickObjectCheck(TScriptEngine self, TDOMObj in_obj, slim_bool *out_is_domobj, slim_bool *out_sop_is_checked); /* in loom_dom.c */

sii_bool
DOMUtil_AttrPreCheck(TScriptEngine in_engine, TDOMObj in_obj, TDOMAttrInfo *info, slim_int in_type)
{
	slim_bool is_domobj, is_same_document;
	slim_bool ret = sii_true;

	/* do some checks (SameOriginPolicy check, etc), and return sii_false if forbid */
	TScriptEngine_QuickObjectCheck(in_engine, in_obj, &is_domobj, &is_same_document);
	if (!is_domobj) {
		ret = sii_false;
		goto check_result;
	}
#ifdef STB_PATCHES_IGNORE_SOP
	if ( slim_true == TScriptEngine_Class(in_engine)->fIgnoreSameOriginPolicy ) {
		goto check_result;
	}	
#endif
	if (!is_same_document) {
		if (!TScriptEngine_CheckSameOriginPolicy(in_engine, in_obj, &info->fBase, in_type)
			/* && TScriptEngine_DefaultHasProperty(self, in_obj, in_prop, JS_HASPROP_NONE) */) {
			TScriptEngine_ThrowSOPSecurityException(in_engine);
			ret = sii_false;
			goto check_result;
		}
	}

check_result:
#ifdef SLIM_CONFIG_LOOM_DEBUG
	{
		TScriptEngineClass *engine_class;
		TDOMBindClass *bind_class;
		slim_int iftype, module;
		sii_uc_split_ss name;
		slim_split_ss ss;
		
		engine_class = TScriptEngine_Class(in_engine);
		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		iftype = TDOMObj_GetInterface(engine_class, in_obj);
		module = DOMIF_GetModuleNum(iftype);
		
		SII_UC_SPLIT_SS_SET(name, sii_nil, 0);
		(*bind_class->fModules.fEntry[module].fAttrFind)(&bind_class->fModules.fEntry[module], slim_nil, info->fBase.fID, slim_nil, slim_nil, &name);
		ss.s = DOMUtil_NewArchCharSetSSFromUTF16SS(name.s, name.chars, FCodec_CHARSET_ASCII, &ss.len);
		if (ss.s != slim_nil) {
			SLIM_DP(("PreCheck attr: %s, is_domobj: %s, is_same_document: %s", ss.s, is_domobj?"true":"false", is_same_document?"true":"false"));
			DOMUtil_DeleteArchCharSetSS(ss.s);
		} else {
			SLIM_DP(("PreCheck attr, is_domobj: %s, is_same_document: %s", ss.s,  is_domobj?"true":"false", is_same_document?"true":"false"));
		}
	}
#endif
	return ret;
}

static sii_bool
DOMUtil_AttrSpecialPreCheck(TScriptEngine in_engine, TDOMObj in_obj, jsbFString *in_attr_name)
{
	slim_bool is_domobj, is_same_document;
	slim_bool ret = sii_true;

	/* do some checks (SameOriginPolicy check, etc), and return sii_false if forbid */
	TScriptEngine_QuickObjectCheck(in_engine, in_obj, &is_domobj, &is_same_document);
	if (!is_domobj) {
		ret = sii_false;
		goto check_result;
	}
	if (!is_same_document) {
		if (!TScriptEngine_CheckSameOriginPolicy(in_engine, in_obj, slim_nil, SLIM_DOM_SOP_TYPE_GET)
			/* && TScriptEngine_DefaultHasProperty(self, in_obj, in_prop, JS_HASPROP_NONE) */) {
			TScriptEngine_ThrowSOPSecurityException(in_engine);
			ret = sii_false;
			goto check_result;
		}
	}

check_result:
#ifdef SLIM_CONFIG_LOOM_DEBUG
	{
		sii_uc_split_ss name;
		slim_split_ss ss;

		name.s = jsbFString_GetBuffer(in_attr_name);
		name.chars = jsbFString_Length(in_attr_name);
		
		ss.s = DOMUtil_NewArchCharSetSSFromUTF16SS(name.s, name.chars, FCodec_CHARSET_ASCII, &ss.len);
		if (ss.s != slim_nil) {
			SLIM_DP(("PreCheck attr: %s, is_domobj: %s, is_same_document: %s", ss.s, is_domobj?"true":"false", is_same_document?"true":"false"));
			DOMUtil_DeleteArchCharSetSS(ss.s);
		} else {
			SLIM_DP(("PreCheck attr, is_domobj: %s, is_same_document: %s", ss.s,  is_domobj?"true":"false", is_same_document?"true":"false"));
		}
	}
#endif
	return ret;
}

static void
DOMUtil_AttrGet(TScriptEngine in_engine, TDOMObj in_obj, TDOMAttrInfo *in_info, jsFValue *out_v)
{
	TDOMAttrProc proc;
	TDOMBind *bind;
	slim_int iftype;

#ifdef SLIM_CONFIG_USE_HBBTV
	if (SLIM_E_OK != DOM822Util_DelayCall(in_engine, in_obj)) {
		return;
	}
#endif /*SLIM_CONFIG_USE_HBBTV*/

	proc = DOMUtil_FindAttrProc(in_engine, in_obj, in_info, SLIM_T("Get"));
	if (proc == slim_nil) { /* error */
		SLIM_ASSERT(0);
	}
	TDOMObj_GetBindAndInterface(TScriptEngine_Class(in_engine), in_obj, &bind, &iftype);
	if (!(*proc)(in_engine, bind, in_obj, iftype, in_info, out_v, slim_true)){
		TScriptEngine_WouldBlock(in_engine);
	}
}

static void
DOMUtil_AttrPut(TScriptEngine in_engine, TDOMObj in_obj, TDOMAttrInfo *in_info, jsFValue in_v)
{
	TDOMAttrProc proc;
	TDOMBind *bind;
	slim_int iftype;

#ifdef SLIM_CONFIG_USE_HBBTV
	if (SLIM_E_OK != DOM822Util_DelayCall(in_engine, in_obj)) {
		return;
	}
#endif /*SLIM_CONFIG_USE_HBBTV*/

	proc = DOMUtil_FindAttrProc(in_engine, in_obj, in_info, SLIM_T("Put"));
	if (proc == slim_nil) { /* error */
		SLIM_ASSERT(0);
	}
	TDOMObj_GetBindAndInterface(TScriptEngine_Class(in_engine), in_obj, &bind, &iftype);
	if (!(*proc)(in_engine, bind, in_obj, iftype, in_info, &in_v, slim_false)) {
		TScriptEngine_WouldBlock(in_engine);
	}
}

sii_bool
jsbFBindObject_DOMMethodCommon_PrepareFrameData(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	/* Placeholder for FrameUserData/FrameUserState		*/
	jsFState_PushNumberInteger(in_js, JS_FRAME_USERSTATE_INIT);
	jsFState_PushUndefined(in_js);
	return sii_true;
}

sii_bool
jsbFBindObject_DOMMethodCommon_Call(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TDOMObj this_obj, func_obj;
	sii_bool ret;

	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	if (jsFCellObject_BelongsToCCodeObjectClass(&func_obj->u.CellObject)) {
		/* use fPreCheckProc in CCodeXXX */
		DOMUtil_CCodeCall(engine, this_obj, func_obj, in_js);
	} else {
		/* use fPreCheckProc in TDOMMethodProcInfo */
		DOMUtil_MethodCall(engine, this_obj, func_obj, in_js);
	}
	/* error/exception check */
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("Call method: ret=%s", ret?"true":"false"));
#endif 
	if(!ret) {
		return sii_false;
	}
	if (TScriptEngine_CheckBreakProgress(engine)) {
		SLIM_DP(("jsbFBindObject_DOMMethodCommon_Call retry jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
	}
	return sii_true;
}

sii_bool
jsbFBindObject_DOMMethodCommon_DOM0_Call(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TDOMObj this_obj, func_obj;
	sii_bool ret;

	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	/* use fPreCheckProc in TDOMMethodProcInfo (DOM0) */
	DOMUtil_MethodPreCheck(engine, this_obj, func_obj, in_js, 0);
	/* error/exception check */
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("PreCheck method: ret=%s", ret?"true":"false"));
#endif
	if (!ret)
		return sii_false;
	if (jsFCellObject_BelongsToCCodeObjectClass(&func_obj->u.CellObject)) {
		/* use fPreCheckProc in CCodeXXX */
		DOMUtil_CCodeCall(engine, this_obj, func_obj, in_js);
	} else {
		/* use fPreCheckProc in TDOMMethodProcInfo */
		DOMUtil_MethodCall(engine, this_obj, func_obj, in_js);
	}
	/* error/exception check */
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("Call method: ret=%s", ret?"true":"false"));
#endif 
	if(!ret) {
		return sii_false;
	}
	if (TScriptEngine_CheckBreakProgress(engine)) {
		SLIM_DP(("jsbFBindObject_DOMMethodCommon_DOM0_Call retry jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
	}
	return sii_true;
}

sii_bool
jsbFBindObject_DOMMethodCommon_DOM1_Call(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TDOMObj this_obj, func_obj;
	sii_bool ret;

	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	/* use fPreCheckProc in TDOMMethodProcInfo (DOM1) */
	DOMUtil_MethodPreCheck(engine, this_obj, func_obj, in_js, 1);
	/* error/exception check */
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("PreCheck method: ret=%s", ret?"true":"false"));
#endif
	if (!ret)
		return sii_false;
	if (jsFCellObject_BelongsToCCodeObjectClass(&func_obj->u.CellObject)) {
		/* use fPreCheckProc in CCodeXXX */
		DOMUtil_CCodeCall(engine, this_obj, func_obj, in_js);
	} else {
		/* use fPreCheckProc in TDOMMethodProcInfo */
		DOMUtil_MethodCall(engine, this_obj, func_obj, in_js);
	}
	/* error/exception check */
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("Call method: ret=%s", ret?"true":"false"));
#endif 
	if(!ret) {
		return sii_false;
	}
	if (TScriptEngine_CheckRestartProgress(engine)) {
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return sii_true;
	}
	if (TScriptEngine_CheckBreakProgress(engine)) {
		SLIM_DP(("jsbFBindObject_DOMMethodCommon_DOM1_Call retry jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
	}
	return sii_true;
}

sii_bool
jsbFBindObject_DOMMethodCommon_DOM2_Call(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TDOMObj this_obj, func_obj;
	sii_bool ret;

	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	/* use fPreCheckProc in TDOMMethodProcInfo (DOM2) */
	DOMUtil_MethodPreCheck(engine, this_obj, func_obj, in_js, 2);
	/* error/exception check */
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("PreCheck method: ret=%s", ret?"true":"false"));
#endif
	if (!ret)
		return sii_false;
	if (jsFCellObject_BelongsToCCodeObjectClass(&func_obj->u.CellObject)) {
		/* use fPreCheckProc in CCodeXXX */
		DOMUtil_CCodeCall(engine, this_obj, func_obj, in_js);
	} else {
		/* use fPreCheckProc in TDOMMethodProcInfo */
		DOMUtil_MethodCall(engine, this_obj, func_obj, in_js);
	}
	/* error/exception check */
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("Call method: ret=%s", ret?"true":"false"));
#endif 
	if(!ret) {
		return sii_false;
	}
	if (TScriptEngine_CheckBreakProgress(engine)) {
		SLIM_DP(("jsbFBindObject_DOMMethodCommon_DOM2_Call retry jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
	}
	return sii_true;
}
#ifdef SLIM_CONFIG_USE_WEBGL
sii_bool
jsbFBindObject_DOMMethodCommon_DOM712_Call(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TDOMObj this_obj, func_obj;
	sii_bool ret;
	
	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	/* use fPreCheckProc in TDOMMethodProcInfo (DOM1) */
	DOMUtil_MethodPreCheck(engine, this_obj, func_obj, in_js, 4);
	/* error/exception check */
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("PreCheck method: ret=%s", ret?"true":"false"));
#endif
	if (!ret)
		return sii_false;
	if (jsFCellObject_BelongsToCCodeObjectClass(&func_obj->u.CellObject)) {
		/* use fPreCheckProc in CCodeXXX */
		DOMUtil_CCodeCall(engine, this_obj, func_obj, in_js);
	} else {
		/* use fPreCheckProc in TDOMMethodProcInfo */
		DOMUtil_MethodCall(engine, this_obj, func_obj, in_js);
	}
	/* error/exception check */
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("Call method: ret=%s", ret?"true":"false"));
#endif 
	if(!ret) {
		return sii_false;
	}
	if (TScriptEngine_CheckRestartProgress(engine)) {
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return sii_true;
	}
	if (TScriptEngine_CheckBreakProgress(engine)) {
		SLIM_DP(("jsbFBindObject_DOMMethodCommon_DOM822_Call retry jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
	}
	return sii_true;
}
#endif
sii_bool
jsbFBindObject_DOMMethodCommon_DOM822_Call(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TDOMObj this_obj, func_obj;
	sii_bool ret;
	
	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	/* use fPreCheckProc in TDOMMethodProcInfo (DOM822) */
	DOMUtil_MethodPreCheck(engine, this_obj, func_obj, in_js, 3);
	/* error/exception check */
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("PreCheck method: ret=%s", ret?"true":"false"));
#endif
	if (!ret)
		return sii_false;
	if (jsFCellObject_BelongsToCCodeObjectClass(&func_obj->u.CellObject)) {
		/* use fPreCheckProc in CCodeXXX */
		DOMUtil_CCodeCall(engine, this_obj, func_obj, in_js);
	} else {
		/* use fPreCheckProc in TDOMMethodProcInfo */
		DOMUtil_MethodCall(engine, this_obj, func_obj, in_js);
	}
	/* error/exception check */
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("Call method: ret=%s", ret?"true":"false"));
#endif 
	if(!ret) {
		return sii_false;
	}
	if (TScriptEngine_CheckBreakProgress(engine)) {
		SLIM_DP(("jsbFBindObject_DOMMethodCommon_DOM712_Call retry jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
	}
	return sii_true;
}

sii_bool
jsbFBindObject_DOMAttrCommon_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TDOMObj this_obj, func_obj;
	TDOMAttrInfo *info;
	jsFValue v;
	sii_bool ret;

	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	/* Condition Check (SOP, etc...) */
	info = (TDOMAttrInfo*)jsFCellFunctionProgressiveFX_UserData(iTJSObject_CellObject(func_obj));
	SLIM_ASSERT(info != slim_nil);
	if (!DOMUtil_AttrPreCheck(engine, this_obj, info, SLIM_DOM_SOP_TYPE_GET)) {
		SLIM_ASSERT(0);
		TScriptEngine_ErrorCheck(engine);
		return sii_false;
	}
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("PreCheck attr: ret=%s", ret?"true":"false"));
#endif
	if (!ret)
		return sii_false;
	DOMUtil_AttrGet(engine, this_obj, info, &v);

	/* error/exception check */
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("Get attr: ret=%s", ret?"true":"false"));
#endif
	if(!ret) {
		return sii_false;
	}
	if (TScriptEngine_CheckBreakProgress(engine)) {
		SLIM_DP(("jsbFBindObject_DOMAttrCommon_Get retry jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return sii_true;
	}
	return jsFState_DoReturn(in_js, v);
}

sii_bool
jsbFBindObject_DOMAttrCommon_Put(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TDOMObj this_obj, func_obj;
	TDOMAttrInfo *info;
	jsFValue v;
	sii_bool ret;

	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	/* Condition Check (SOP, etc...) */
	info = (TDOMAttrInfo*)jsFCellFunctionProgressiveFX_UserData(iTJSObject_CellObject(func_obj));
	SLIM_ASSERT(info != slim_nil);
	if (!DOMUtil_AttrPreCheck(engine, this_obj, info, SLIM_DOM_SOP_TYPE_PUT)) {
		SLIM_ASSERT(0);
		TScriptEngine_ErrorCheck(engine);
		return sii_false;
	}
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("PreCheck attr: ret=%s", ret?"true":"false"));
#endif
	if (!ret)
		return sii_false;
	/* NOTE: [loom] this code depends on the stack layout of silkworm. */
	TDOMArgs_GetItem((TDOMArgs *)in_js, 0, &v);
	DOMUtil_AttrPut(engine, this_obj, info, v);
	/* error/exception check */
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("Put attr: ret=%s", ret?"true":"false"));
#endif
	if(!ret) {
		return sii_false;
	}
	if (TScriptEngine_CheckRestartProgress(engine)) {
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
	}
	if (TScriptEngine_CheckBreakProgress(engine)) {
		SLIM_DP(("jsbFBindObject_DOMAttrCommon_Put retry jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return sii_true;
	}
	return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}

sii_bool
jsbFBindObject_DOMSpecialAttr_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TDOMObj this_obj, func_obj;
	jsbFString *key_string;
	jsFValue attr_value;
	slim_int ret, iftype;
	jsFPropertyRef propref;
	jsFOwnPropertyRef ownpropref;
	jsFCellFunction *getter;
	slim_bool ok;

	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	/* Check Conditions (SOP, etc...) */
	key_string = jsFCellFunctionProgressiveFX_AttrName(iTJSObject_CellObject(func_obj));
	if (!DOMUtil_AttrSpecialPreCheck(engine, this_obj, key_string)) {
		SLIM_ASSERT(0);
		TScriptEngine_ErrorCheck(engine);
		return sii_false;
	}
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("PreCheck attr: ret=%s", ret?"true":"false"));
#endif
	if (!ret)
		return sii_false;

	ret = DOMUtil_GetSpecialCase(engine, this_obj, key_string, &attr_value);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("Get attr: ret=%s", slimGetErrorName(ret)));
#endif
	
	ok = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("SpecialAttr Get method: ret=%s", ret?"true":"false"));
#endif
	if(!ok) {
		return sii_false;
	}

	if (TScriptEngine_CheckBreakProgress(engine)) {
		SLIM_DP(("jsbFBindObject_DOMSpecialAttr_Get retry jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return sii_true;
	}

	switch (ret) {
	case SLIM_E_OK:
		return jsFState_DoReturn(in_js, attr_value);
	case SLIM_E_NOTFOUND:
		iftype = TDOMObj_GetInterface(TScriptEngine_Class(engine), this_obj);
		if (iftype == SLIM_DOM0_IF_Window) {
			/* Setter/Getter of window object is set on window.prototype.
			   Other objects are set on their own object. */
			ret = jsFCellObject_GetOwnRef(iTJSObject_CellObject(this_obj)->fPrototype, in_js, jsFValue_ValueOfString(key_string), &ownpropref);
		} else {
			ret = jsFCellObject_GetOwnRef(iTJSObject_CellObject(this_obj), in_js, jsFValue_ValueOfString(key_string), &ownpropref);
		}
		SLIM_ASSERT(ret != jsFPropertyRef_E_NOTFOUND);
		if (ret != jsFPropertyRef_E_FOUND) {
			/* for safety */
			SLIM_ASSERT(ret == jsFPropertyRef_E_FATAL);
			TScriptEngine_SetMemoryError(engine);
			return sii_false;
		}
		ok = ownpropref.v->delete_(&ownpropref, in_js, ownpropref.fPropertyOwner);
		if (!ok) {
			/* for safety */
			SLIM_ASSERT(slim_false);
			return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
		}
		ret = jsFCellObject_GetRef(iTJSObject_CellObject(this_obj)->fPrototype, in_js, jsFValue_ValueOfString(key_string), &propref);
		if (ret == jsFPropertyRef_E_FOUND) {
			if (jsFPropertyRef_IsGetterSetter(&propref)) {
				getter = jsFPropertyRef_GetGetter(&propref);
				if (getter != slim_nil) {
					jsFState_PushObject(in_js, &getter->b);
					jsFState_PushValue(in_js, jsFValue_ValueOfObject(iTJSObject_CellObject(this_obj))); /* this */
					return jsFState_DoCall(in_js, 0);
				} else {
					return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
				}
			} else {
				attr_value = jsFPropertyRef_Get(&propref, in_js);
				SII_ASSERT(jsFValue_IsValidJSValue(attr_value));
				if (jsFValue_Failed(attr_value)) {
					/* for safety */
					TScriptEngine_SetMemoryError(engine);
					return sii_false;
				}
				return jsFState_DoReturn(in_js, attr_value);
			}
		} else if (ret == jsFPropertyRef_E_NOTFOUND) {
			return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
		} else {
			SLIM_ASSERT(ret == jsFPropertyRef_E_FATAL);
			TScriptEngine_SetMemoryError(engine);
			return sii_false;
		}
	/* for safety.
	    Because TScriptEngine_ErrorCheck and TScriptEngine_CheckBreakProgress can handle all erros.  */
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_IOSLEEP:
		SLIM_DP(("jsbFBindObject_DOMSpecialAttr_Get Jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return sii_true;
	default:
		TScriptEngine_SetMemoryError(engine);
		return sii_false;
	}
}

sii_bool
jsbFBindObject_DOMSpecialAttr_GetterReturn(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;

	v = jsFState_StackGetAt(in_js, -1);

	return jsFState_DoReturn(in_js, v);
}

sii_bool
jsbFBindObject_DOMSpecialAttr_Put(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TDOMObj this_obj, func_obj;
    jsbFString *key_string;
	slim_int err;
	slim_bool ret;
	jsFValue v;

	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	/* Check Conditions (SOP, etc...) */
	key_string = jsFCellFunctionProgressiveFX_AttrName(iTJSObject_CellObject(func_obj));
	if (!DOMUtil_AttrSpecialPreCheck(engine, this_obj, key_string)) {
		SLIM_ASSERT(0);
		TScriptEngine_ErrorCheck(engine);
		return sii_false;
	}
	err = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("PreCheck attr: ret=%s", err?"true":"false"));
#endif
	if (!err)
		return sii_false;

	v = jsFState_GetArgument(in_js, 0);

	err = DOMUtil_SetSpecialCaseX(engine, this_obj, key_string, &v, slim_true);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("Put attr: ret=%s", slimGetErrorName(err)));
#endif
	
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("SpecialAttr Put method: ret=%s", ret?"true":"false"));
#endif 
	if(!ret) {
		return sii_false;
	}
	if (TScriptEngine_CheckBreakProgress(engine)) {
		SLIM_DP(("jsbFBindObject_DOMSpecialAttr_Put retry jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return sii_true;
	}

	if (err != SLIM_E_NOTFOUND)
		return jsFState_DoReturn(in_js, jsFValue_ValueOfVoid());

	SLIM_ASSERT(err == SLIM_E_NOTFOUND);
	return slim_true;
}

sii_bool
jsbFBindObject_DOMSpecialAttr_PutIfNodeDeleted(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TDOMObj this_obj, func_obj;
	jsbFString *key_string;
	slim_int ret;
	jsFPropertyRef propref;
	jsFOwnPropertyRef ownpropref;
	jsFCellFunction *setter;
	jsFValue v;
	slim_bool ok;

	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	/* Check Conditions (SOP, etc...) */
	key_string = jsFCellFunctionProgressiveFX_AttrName(iTJSObject_CellObject(func_obj));
	if (!DOMUtil_AttrSpecialPreCheck(engine, this_obj, key_string)) {
		SLIM_ASSERT(0);
		TScriptEngine_ErrorCheck(engine);
		return sii_false;
	}
	ret = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("PreCheck attr: ret=%s", ret?"true":"false"));
#endif
	if (!ret)
		return sii_false;

	ret = DOMUtil_GetSpecialCase(engine, this_obj, key_string, slim_nil);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("Get attr: ret=%s", slimGetErrorName(ret)));
#endif
	
	ok = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("SpecialAttr Get method: ret=%s", ret?"true":"false"));
#endif
	if(!ok) {
		return sii_false;
	}

	if (TScriptEngine_CheckBreakProgress(engine)) {
		SLIM_DP(("jsbFBindObject_DOMSpecialAttr_PutIfNodeDeleted retry jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return sii_true;
	}

	switch (ret) {
	case SLIM_E_OK:
		return jsFState_DoReturn(in_js, jsFValue_ValueOfVoid());
	case SLIM_E_NOTFOUND:
		ret = jsFCellObject_GetOwnRef(iTJSObject_CellObject(this_obj), in_js, jsFValue_ValueOfString(key_string), &ownpropref);
		SLIM_ASSERT(ret != jsFPropertyRef_E_NOTFOUND);
		if (ret != jsFPropertyRef_E_FOUND) {
			/* for safety */
			SLIM_ASSERT(ret == jsFPropertyRef_E_FATAL);
			TScriptEngine_SetMemoryError(engine);
			return sii_false;
		}
		ok = ownpropref.v->delete_(&ownpropref, in_js, ownpropref.fPropertyOwner);
		if (!ok) {
			/* for safety */
			SLIM_ASSERT(slim_false);
			return jsFState_DoReturn(in_js, jsFValue_ValueOfVoid());
		}
		ret = jsFCellObject_GetRef(iTJSObject_CellObject(this_obj), in_js, jsFValue_ValueOfString(key_string), &propref);
		v = jsFState_GetArgument(in_js, 0);
		switch (ret) {
		case jsFPropertyRef_E_FOUND:
			if (jsFPropertyRef_IsGetterSetter(&propref)) {
				setter = jsFPropertyRef_GetSetter(&propref);
				if (setter != slim_nil) {
					jsFState_PushObject(in_js, &setter->b);
					jsFState_PushValue(in_js, jsFValue_ValueOfObject(iTJSObject_CellObject(this_obj))); /* this */
					jsFState_PushValue(in_js, v);
					return jsFState_DoCall(in_js, 1);
				} else {
					return jsFState_DoReturn(in_js, jsFValue_ValueOfVoid());
				}
			}
			/* fall through */
		case jsFPropertyRef_E_NOTFOUND:
			if (!jsFPropertyRef_Put(&propref, in_js, v)) {
				/* for safety */
				TScriptEngine_SetMemoryError(engine);
				return sii_false;
			}
			return jsFState_DoReturn(in_js, jsFValue_ValueOfVoid());
		default:
			SLIM_ASSERT(ret == jsFPropertyRef_E_FATAL);
			TScriptEngine_SetMemoryError(engine);
			return sii_false;
		}
	/* for safety.
	    Because TScriptEngine_ErrorCheck and TScriptEngine_CheckBreakProgress can handle all erros.  */
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_IOSLEEP:
		SLIM_DP(("jsbFBindObject_DOMSpecialAttr_PutIfNodeDeleted retry jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return sii_true;
	default:
		TScriptEngine_SetMemoryError(engine);
		return sii_false;
	}
}

#ifndef STB_PATCHES_246 /* code moved from loom_dom_util.c to slim_nsplugin_dom.c */
sii_bool
jsbFBindObject_DOMNDCAttr_Put(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngineClass *engine_class;
	TScriptEngine engine;
	TDOMArgs *argv;
	TDOMBind *bind;
	TDOMObj this_obj, func_obj;
	jsbFString *key_string;
	slim_int err, length, charset, s_wchar_len;
	slim_char *s;
	sii_wchar *s_wchar;
	jsFValue v;
	TFixedString prop_arch;
#ifdef SLIM_CONFIG_DEBUG
	slim_int iftype;
#endif

	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	engine_class = TScriptEngine_Class(engine);
	bind = TDOMObj_GetBind(engine_class, this_obj);
	argv = sii_reint_cast(TDOMArgs *, in_js);
#ifdef SLIM_CONFIG_DEBUG
	iftype = TDOMObj_GetInterface(engine_class, this_obj);
	SLIM_ASSERT(iftype == SLIM_DOM1_IF_HTMLObjectElement || iftype == SLIM_DOM1_IF_HTMLEmbedElement);
#endif
	/* Check Conditions (SOP, etc...) */
	key_string = jsFCellFunctionProgressiveFX_AttrName(iTJSObject_CellObject(func_obj));
	if (!DOMUtil_AttrSpecialPreCheck(engine, this_obj, key_string)) {
		SLIM_ASSERT(0);
		TScriptEngine_ErrorCheck(engine);
		return sii_false;
	}
	err = TScriptEngine_ErrorCheck(engine);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("PreCheck attr: ret=%s", err?"true":"false"));
#endif
	if (!err)
		return sii_false;

	charset = TScriptEngine_SIICharSet(engine);
	s_wchar = jsbFString_GetBuffer(key_string);
	s_wchar_len = jsbFString_Length(key_string);
	s = DOMUtil_NewArchCharSetSSFromUTF16SS(s_wchar, s_wchar_len, charset, &length);
	if (!s) {
		TScriptEngine_SetMemoryError(engine);
		return sii_false;
	}
	prop_arch = FixedString_NewSS(s, length);
	DOMUtil_DeleteArchCharSetSS(s);
	if (!prop_arch) {
		TScriptEngine_SetMemoryError(engine);
		return slim_false;
	}

	SLIM_ASSERT(TDOMArgs_Length(argv) >= 1);
	TDOMArgs_GetItem(argv, 0, &v);
	SLIM_ASSERT(jsFValue_IsString(v));
	/* for safety */
	if (!jsFValue_IsString(v)) {
		TScriptEngine_SetMemoryError(engine);
		TFixedString_Delete(prop_arch);
		return sii_false;
	}

	err = DOMBind_SetNDCObject(bind, engine, this_obj, prop_arch, &v, slim_nil);

#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("Put attr: ret=%s", slimGetErrorName(err)));
#endif
	
	TFixedString_Delete(prop_arch);

	if (TScriptEngine_CheckBreakProgress(engine) || err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP) {
		SLIM_DP(("jsbFBindObject_DOMNDCAttr_Put retry jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return sii_true;
	}

	if (err == SLIM_E_OK)
		return jsFState_DoReturn(in_js, jsFValue_ValueOfVoid());

	TScriptEngine_SetMemoryError(engine);
	return slim_false;
}
#endif /* STB_PATCHES_246 */

/* [loom] call getter/setter in stack mode. */
sii_bool
DOMUtil_DoCallGetterProgressive(jsFState *self, jsFCellObject *in_func, jsFValue in_obj)
{
    jsFState_PushObject(self, in_func); /* func */
    jsFState_PushValue(self, in_obj); /* this */
    return jsFState_DoCall(self, 0);
}

sii_bool
DOMUtil_DoCallSetterProgressive(jsFState *self, jsFCellObject *in_func, jsFValue in_obj, jsFValue in_value)
{
    jsFState_PushObject(self, in_func); /* func */
    jsFState_PushValue(self, in_obj); /* this */
    jsFState_PushValue(self, in_value);
    return jsFState_DoCall(self, 1);
}

/* [loom] progressive method for loom */

sii_bool
DOMUtil_ToStringProgressiveNth(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_index)
{
	jsFValue v;

	if (in_nargs < in_index + 1) {
		v = jsFValue_ValueOfUndefined();
	} else {
		v = jsFState_GetArgument(in_js, in_index);
	}
    if (jsFValue_IsPrimitive(v)) {
		if (!jsFValue_IsString(v)) {
			if(!jsFValue_IsNull(v)) {
				v = jsFValue_PrimitiveToString(v, in_js);
				if (jsFValue_Failed(v))
					return sii_false;
			}
        }
        jsFState_PushValue(in_js, v);
        return sii_true;
    }
	jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
	jsFState_PushValue(in_js, v);
	return jsFState_DoCall(in_js, 0);
}
#ifdef SLIM_CONFIG_USE_WEBGL
sii_bool
DOMUtil_PushArgumentsForAttachShader(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue programValue;
	jsFValue shaderValue;
	sii_int buf=0;
	
	if (in_nargs < 2) {
		programValue = jsFValue_ValueOfUndefined();
		shaderValue = jsFValue_ValueOfUndefined();
	} else {
		programValue = jsFState_GetArgument(in_js, 0);
		shaderValue = jsFState_GetArgument(in_js, 1);
	}
 
	jsFState_PushValue(in_js, programValue);
	jsFState_PushValue(in_js, programValue);
    jsFState_PushValue(in_js, shaderValue);
	jsFState_PushValue(in_js, shaderValue);
	return sii_true;
}
sii_bool
DOMUtil_ToStringAndObjProgressiveNth(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_index,sii_int in_objindex)
{
	jsFValue v;
	sii_int buf=in_objindex;
	
	if (in_nargs < in_index + 1) {
		v = jsFValue_ValueOfUndefined();
	} else {
		v = jsFState_GetArgument(in_js, in_index);
	}
    if (jsFValue_IsPrimitive(v)) {
		if (!jsFValue_IsString(v)) {
			if(!jsFValue_IsNull(v)) {
				v = jsFValue_PrimitiveToString(v, in_js);
				if (jsFValue_Failed(v))
					return sii_false;
			}
        }
        jsFState_PushValue(in_js, v);
        return sii_true;
    }
	jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
	while(in_objindex>=0)
	{
		jsFState_PushValue(in_js, v);
		in_objindex--;
	}
	return jsFState_DoCall(in_js, buf);
}
sii_bool
DOMUtil_ToStringAndObjProgressive0_2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringAndObjProgressiveNth(in_js, in_this, in_nargs, 0,2);
}

sii_bool
DOMUtil_ToStringAndObjProgressive0_1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringAndObjProgressiveNth(in_js, in_this, in_nargs, 0,1);
}

sii_bool
DOMUtil_ToStringAndObjProgressive0_3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringAndObjProgressiveNth(in_js, in_this, in_nargs, 0,3);
}

sii_bool
DOMUtil_ToStringAndObjProgressive1_2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringAndObjProgressiveNth(in_js, in_this, in_nargs, 1,2);
}

sii_bool
DOMUtil_ToStringAndObjProgressive1_3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringAndObjProgressiveNth(in_js, in_this, in_nargs, 1,3);
}

sii_bool
DOMUtil_ToStringAndObjProgressive2_3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringAndObjProgressiveNth(in_js, in_this, in_nargs, 2,3);
}

sii_bool
DOMUtil_ToStringAndObjProgressive3_4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringAndObjProgressiveNth(in_js, in_this, in_nargs, 3,4);
}

sii_bool
DOMUtil_ToStringAndObjProgressive3_5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringAndObjProgressiveNth(in_js, in_this, in_nargs, 3,5);
}
#endif
sii_bool
DOMUtil_ToStringProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringProgressiveNth(in_js, in_this, in_nargs, 0);
}

sii_bool
DOMUtil_ToStringProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringProgressiveNth(in_js, in_this, in_nargs, 1);
}

sii_bool
DOMUtil_ToStringProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringProgressiveNth(in_js, in_this, in_nargs, 2);
}

sii_bool
DOMUtil_ToStringProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringProgressiveNth(in_js, in_this, in_nargs, 3);
}

sii_bool
DOMUtil_ToStringProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringProgressiveNth(in_js, in_this, in_nargs, 4);
}

sii_bool
DOMUtil_ToStringProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringProgressiveNth(in_js, in_this, in_nargs, 5);
}

sii_bool
DOMUtil_ToStringProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringProgressiveNth(in_js, in_this, in_nargs, 6);
}

sii_bool
DOMUtil_ToStringProgressive7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToStringProgressiveNth(in_js, in_this, in_nargs, 7);
}

sii_bool
DOMUtil_ToStringProgressiveX(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFExecContext *ctx;
	sii_int num_conv;
	jsFValue v;

	/* NOTE: [loom] this code depends on the stack layout of silkworm. */
	ctx = jsFState_CurrentContext(in_js);
	num_conv = in_js->fStack.fCurrentLength - ctx->fStackBase - 2; /* [loom] shift 2 for FrameUserData/FrameUserData */
	while (num_conv < ctx->fNArgs) {
		v = jsFState_GetArgument(in_js, num_conv);
		if (jsFValue_IsPrimitive(v)) {
			if (!jsFValue_IsString(v)) {
				v = jsFValue_PrimitiveToString(v, in_js);
				if (jsFValue_Failed(v))
					return sii_false;
			}
			jsFState_PushValue(in_js, v);
			++num_conv;
		} else {
			jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
			jsFState_PushValue(in_js, v);
			return jsFState_DoCall(in_js, 0);
		}
	}
	return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
DOMUtil_ToNumberProgressiveNth(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_index)
{
	jsFValue v;
	if (in_nargs < in_index + 1) {
		v = jsFValue_ValueOfUndefined();
	} else {
		v = jsFState_GetArgument(in_js, in_index);
	}
	jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
	jsFState_PushValue(in_js, v);
	return jsFState_DoCall(in_js, 0);
}

sii_bool
DOMUtil_ToNumberProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToNumberProgressiveNth(in_js, in_this, in_nargs, 0);
}

sii_bool
DOMUtil_ToNumberProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToNumberProgressiveNth(in_js, in_this, in_nargs, 1);
}

sii_bool
DOMUtil_ToNumberProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToNumberProgressiveNth(in_js, in_this, in_nargs, 2);
}

sii_bool
DOMUtil_ToNumberProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToNumberProgressiveNth(in_js, in_this, in_nargs, 3);
}

sii_bool
DOMUtil_ToNumberProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToNumberProgressiveNth(in_js, in_this, in_nargs, 4);
}

sii_bool
DOMUtil_ToNumberProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToNumberProgressiveNth(in_js, in_this, in_nargs, 5);
}

sii_bool
DOMUtil_ToNumberProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToNumberProgressiveNth(in_js, in_this, in_nargs, 6);
}

sii_bool
DOMUtil_ToNumberProgressive7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToNumberProgressiveNth(in_js, in_this, in_nargs, 7);
}

sii_bool
DOMUtil_ToNumberProgressive8(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToNumberProgressiveNth(in_js, in_this, in_nargs, 8);
}

sii_bool
DOMUtil_ToNumberProgressive13(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_ToNumberProgressiveNth(in_js, in_this, in_nargs, 13);
}

static sii_bool
DOMUtil_JustPushProgressiveNth(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_index)
{
	if (in_nargs < in_index + 1) {
		jsFState_PushUndefined(in_js);
		return sii_true;
	}
	/* Ugh!: only push value on stack */
	jsFState_PushValue(in_js, jsFState_GetArgument(in_js, in_index));
	return sii_true;
}

sii_bool
DOMUtil_JustPushProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 0);
}

sii_bool
DOMUtil_JustPushProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 1);
}

sii_bool
DOMUtil_JustPushProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 2);
}

sii_bool
DOMUtil_JustPushProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 3);
}

sii_bool
DOMUtil_JustPushProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 4);
}

sii_bool
DOMUtil_JustPushProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 5);
}

sii_bool
DOMUtil_JustPushProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 6);
}

sii_bool
DOMUtil_JustPushProgressive7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 7);
}

sii_bool
DOMUtil_JustPushProgressive8(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 8);
}

sii_bool
DOMUtil_JustPushProgressive9(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 9);
}

sii_bool
DOMUtil_JustPushProgressive14(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 14);
}

sii_bool
DOMUtil_JustPushProgressiveX(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFExecContext *ctx;
	sii_int i, num_conv;

	/* NOTE: [loom] this code depends on the stack layout of silkworm. */
	ctx = jsFState_CurrentContext(in_js);
	num_conv = in_js->fStack.fCurrentLength - ctx->fStackBase - 2; /* [loom] shift 2 for FrameUserData/FrameUserData */
	for (i = num_conv; i < ctx->fNArgs; i++) {
		jsFState_PushValue(in_js, jsFState_GetArgument(in_js, i));
	}
	return sii_true;
}

sii_bool
DOMUtil_ToBooleanProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 0);
}

sii_bool
DOMUtil_ToBooleanProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 1);
}

sii_bool
DOMUtil_ToBooleanProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 2);
}

sii_bool
DOMUtil_ToBooleanProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 3);
}

sii_bool
DOMUtil_ToBooleanProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 4);
}

sii_bool
DOMUtil_ToBooleanProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 5);
}

sii_bool
DOMUtil_ToBooleanProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 6);
}

sii_bool
DOMUtil_ToBooleanProgressive9(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 9);
}

sii_bool
DOMUtil_ToBooleanProgressive10(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 10);
}

sii_bool
DOMUtil_ToBooleanProgressive11(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 11);
}

sii_bool
DOMUtil_ToBooleanProgressive12(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return DOMUtil_JustPushProgressiveNth(in_js, in_this, in_nargs, 12);
}

sii_bool
jsbFBindObject_CCodeProcCommon_Call(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TDOMObj this_obj, func_obj;
	TJSCCodeInfo *ccode_info;

	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	/* use fCCodeProc in TJSCCodeInfo */
	ccode_info = func_obj->fValue.uCCode.fCCodeInfo;
	(ccode_info->fCCodeProc)(engine, this_obj, func_obj, in_js);
	/* error/exception check */
	if (!TScriptEngine_ErrorCheck(engine)) {
		return sii_false;
	}
	if (TScriptEngine_CheckBreakProgress(engine)) {
		SLIM_DP(("jsbFBindObject_CCodeProcCommon_Call jump"));
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
	}
	return sii_true;
}

sii_bool
DOMUtil_Common_DOMMethodRetry(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	SLIM_DP(("DOMUtil_Common_DOMMethodRetry jump"));
	return jsFState_DoJumpRel(in_js, -1);
}

static slim_int
DOMUtil_Format_Location(TScriptEngine in_engine, TDOMObj in_obj, slim_char *out_s)
{
	TURLString url;
	TString fragment;
	slim_int len;

	url = TDOMObj_GetLocation(in_engine->fClass, in_obj);
	fragment = url ? TDOMObj_GetFragment(in_engine->fClass, in_obj) : slim_nil;
	len = 0;
	if (url) {
		len += slim_format_ss(out_s, TURLString_Locate(url), TURLString_Length(url));
		TURLString_Unlocate(url);
		/* no need to delete retrived URL */
	}
	if (fragment) {
		len += slim_format_cs(out_s, TString_Locate(fragment));
		TString_Unlocate(fragment);
		/* no need to delete retrived fragment string */
	}
	return len;
}

static slim_int
DOMUtil_Format_anchorURL(TScriptEngine in_engine, TDOMObj in_obj, slim_char *out_s)
{
	slim_int err;
	TURLString url;

	err = TScriptEngine_MakeAnchorHrefURL(in_engine, in_obj, &url);
	if (err != SLIM_E_OK)
		return 0;
	err = slim_format_ss(out_s, TURLString_Locate(url), TURLString_Length(url));
	TURLString_Unlocate(url);
	TURLString_Delete(url);
	return err;
}

slim_int
DOMUtil_FormatDOMObject(TScriptEngine in_engine, TDOMObj in_obj, slim_char *out_s)
{
	slim_char *s, *p;
	slim_int len, module, iftype;

	iftype = TDOMObj_GetInterface(in_engine->fClass, in_obj);
	module = DOMIF_GetModuleNum(iftype);
	switch (module) {
	case 0:
		if (iftype == SLIM_DOM0_IF_Location) {
			return DOMUtil_Format_Location(in_engine, in_obj, out_s);
		}
		break;
	case 1:
		if (iftype == SLIM_DOM1_IF_HTMLAnchorElement || iftype == SLIM_DOM1_IF_HTMLAreaElement) {
			return DOMUtil_Format_anchorURL(in_engine, in_obj, out_s);
		}
		break;
	}
	/* default */
	p = out_s; len = 0;
	len += slim_format_cs(p, SLIM_T("[object"));
	if (out_s != slim_nil)
		p += len;
	if (in_obj->fClass->fNameProc != slim_nil) {
		s = in_obj->fClass->fNameProc(in_engine->fClass, in_obj);
		if (s != slim_nil) {
			len = slim_format_char(p, SLIM_C(' '));
			if (out_s != slim_nil)
				p += len;
			len = slim_format_cs(p, s);
			if (out_s != slim_nil)
				p += len;
		}
	}
	len = slim_format_char(p, SLIM_C(']'));
	if (out_s != slim_nil)
		p += len;
	return p - out_s;
}

slim_bool
DOMUtil_PropDomAttr(jsFPropertyRef *in_propref)
{
	slim_bool dom_attr;
    jsFCellFunction *getter, *setter;

	dom_attr = slim_false;
	if (jsFPropertyRef_IsGetterSetter(in_propref)) {
		getter = jsFPropertyRef_GetGetter(in_propref);
		if (getter)
			dom_attr |= jsFCellObject_BelongsToFunctionProgressiveFXClass(&getter->b);
		setter = jsFPropertyRef_GetSetter(in_propref);
		if (setter)
			dom_attr |= jsFCellObject_BelongsToFunctionProgressiveFXClass(&setter->b);
	}
	return dom_attr;
}

slim_bool
DOMUtil_PropDomMethod(jsFState *self, jsFPropertyRef *in_propref)
{
	slim_bool dom_method;
	jsFValue v;
	jsbFObject *o;

	dom_method = slim_false;
	if (!jsFPropertyRef_IsGetterSetter(in_propref)) {
		v = jsFPropertyRef_Get(in_propref, self);
		if (jsFValue_IsObject(v)) {
			o = jsFValue_GetObject(v);
			dom_method = jsFCellObject_BelongsToFunctionProgressiveFXClass(o);
		}
	}
	return dom_method;
}

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
slim_bool
DOMUtil_GetSetObjectDataAttr(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, TDOMValue *inout_val, slim_bool in_get)
{
	TFixedString name;
	slim_bool result;
	slim_int err;
	
	name = FixedString_NewSS(SLIM_T("data"), 4);
	if (name == slim_nil) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}

	if (in_get) {
		err = DOMBind_SearchNDCObject(in_bind, in_engine, in_obj, name, inout_val);
		switch (err) {
		case SLIM_E_OK:
		case SLIM_E_WOULDBLOCK:
		case SLIM_E_IOSLEEP:
			result = slim_true;
			break;

		case SLIM_E_NOTFOUND:
			result = (DOMUtil_GetSetAttributeStr(in_engine, in_obj, TFixedString_Lock(name), inout_val, slim_true, slim_false) != slim_nil);
			TFixedString_Unlock(name);
			break;

		case SLIM_E_GENERIC:
		case SLIM_E_NOMEM:
		default:
			result = slim_false;
			break;
		}
	} else {
		DOMUtil_GetSetAttributeStr(in_engine, in_obj, TFixedString_Lock(name), inout_val, slim_false, slim_false);
		TFixedString_Unlock(name);

		err = DOMBind_SetNDCObject(in_bind, in_engine, in_obj, name, inout_val, slim_nil);
		result = (err == SLIM_E_OK || err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP || err == SLIM_E_NOTFOUND);
	}
	TFixedString_Delete(name);

	return result;
}
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */
slim_bool
DOMUtil_IsInvalidCharInName(slim_char *in_name, slim_int in_name_len)
{
	slim_int i;
	slim_char c;
	if (in_name_len <= 0) {
		return slim_true;
	}

	/* NameChar ::= Letter | Digit | '.' | '-' | '_' | ':' | CombiningChar | Extender */
	/* Name ::= (Letter | '_' | ':') (NameChar)*  */
	/* check the first char */
	c = in_name[0];
	if(c <= 0x7F) {		/* only check ASCII */
		if (!(slim_isalpha(c) || (c == SLIM_C('_')) || (c == SLIM_C(':')))) {
			return slim_true;
		}
	}

	/* check the rest chars (NameChar) */
	for (i = 1; i < in_name_len; i++) {
		c = in_name[i];
		if(c <= 0x7F) {		/* only check ASCII */
			if(!(slim_isalnum(c) || (c == SLIM_C('.')) || (c == SLIM_C('-')) || (c == SLIM_C('_')) || (c == SLIM_C(':')))) {
				return slim_true;
			}
		}
	}
	return slim_false;
}

#ifdef SLIM_CONFIG_USE_MEDIA
slim_int
DOMUtil_GetMediaInterface(TScriptEngine in_engine,TDOMObj in_obj, MIFuncs **out_mi, slim_opaque *out_userdata)
{
	TNetDoc *netdoc;
	TPageOutline *outline;
	TPageDepot *depot;
	TScriptEngineClass *engine_class;
	slim_pix outline_pix;
	THTMLBox *box;
	slim_pix plugin_pix;
	TDOMBind *bind;
	TPageEmbed *page_embed;

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &outline_pix)) {
		return SLIM_E_GENERIC;
	}

	outline = TNetDoc_PageOutline(netdoc);
	depot = TNetDoc_PageDepot(netdoc);
	box = TPageOutline_LocateItem(outline, outline_pix);
	if (box->uMediaElement.fBase.fPageEmbed == slim_pix_nil) {
		/* editor item is not ready */
		TPageOutline_UnlocateItem(outline, outline_pix);
		SLIM_ASSERT(box->uMediaElement.fState == SLIM_HTMLBOX_MEDIA_STATE_EMPTY);
		return SLIM_E_WOULDBLOCK;
	}

	if (box->uMediaElement.fState == SLIM_HTMLBOX_MEDIA_STATE_EMPTY) {
		TPageOutline_UnlocateItem(outline, outline_pix);
		return SLIM_E_GENERIC;
	}

	page_embed = TPageDepot_LocateItem(depot, box->uMediaElement.fBase.fPageEmbed);
	plugin_pix = page_embed->fPluginPix;
	TPageDepot_UnlocateItem(depot, box->uMediaElement.fBase.fPageEmbed);
	if (plugin_pix == slim_pix_nil) {
		/* TNSPlugin_NewInstance() is not called yet */
		TPageOutline_UnlocateItem(outline, outline_pix);
		return SLIM_E_WOULDBLOCK;
	}
	TPageOutline_UnlocateItem(outline, outline_pix);

	bind = TScriptEngine_GetBind(in_engine);
	return TNSPlugin_GetMIFuncs(bind->fClass->fPlugin, plugin_pix, out_mi, out_userdata);
}

TDOM1AttrInfo *
DOMUtil_GetDOM1AttrInfoOfSimpleObj(TScriptEngine in_engine, TDOMObj in_obj)
{
	TDOM1AttrInfo *info;
	slim_pix entry_pix;
	TDOMBind *bind;
	TDOMBindEntry *entry;
	TScriptEngineClass *engine_class;

	engine_class = TScriptEngine_Class(in_engine);
	bind = TDOMObj_GetBind(engine_class, in_obj);
	entry_pix = TDOMObj_GetBindPix(engine_class, in_obj);
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_OBJECT);
	info = (TDOM1AttrInfo *)(entry->fSimpleObj.fToken);
	TDOMBind_UnlocateEntry(bind, entry_pix);

	return info;
}
#endif /* SLIM_CONFIG_USE_MEDIA */

slim_bool
DOMUtil_CheckSameOriginPolicy(TURLSchemeInfoClass *in_scheme_class, TURLString in_obj_url, TURLString in_ref_url, slim_bool in_check_path)
{
	slim_bool same;
	slim_char *obj_s, *ref_s;
	slim_split_ss obj_ss[SLIM_SPLITURL_SPLITS], ref_ss[SLIM_SPLITURL_SPLITS], obj_path[2], ref_path[2];

	SLIM_ASSERT(!TURLString_IsAboutBlank(in_obj_url));

	obj_s = TURLString_Locate(in_obj_url);
	ref_s = TURLString_Locate(in_ref_url);
	URLSchemeInfo_SplitURL(in_scheme_class, obj_s, TURLString_Length(in_obj_url), obj_ss);
	URLSchemeInfo_SplitURL(in_scheme_class, ref_s, TURLString_Length(in_ref_url), ref_ss);
	same = slim_ss_streq_ss(obj_s, obj_ss[SLIM_SPLITURL_PATH].s - obj_s,
							ref_s, ref_ss[SLIM_SPLITURL_PATH].s - ref_s);
	if (same) {
		if (in_check_path) {
			SLIM_SPLIT_SS_SET(obj_path[0], obj_ss[SLIM_SPLITURL_PATH].s, obj_ss[SLIM_SPLITURL_PATH].len);
			SLIM_SPLIT_SS_SET(ref_path[0], ref_ss[SLIM_SPLITURL_PATH].s, ref_ss[SLIM_SPLITURL_PATH].len);
			slim_rsplboth_char(obj_path, SLIM_C('/'));
			slim_rsplboth_char(ref_path, SLIM_C('/'));
			if (obj_path[0].len < ref_path[0].len ) {
				same = slim_false;
			} else {
				same = (obj_path[0].s[ref_path[0].len] == SLIM_C('/')) && slim_ss_streq_ss(obj_path[0].s, ref_path[0].len, ref_path[0].s, ref_path[0].len);
			}
		}
	}

#ifdef STB_PATCHES_ALLOW_CORS_REQUESTS
	if (!same)
	{
		same = slimCheckCrossOriginRequestPeer(ref_s, obj_s);
	}
#endif /* STB_PATCHES_ALLOW_CORS_REQUESTS */
	
	TURLString_Unlocate(in_ref_url);
	TURLString_Unlocate(in_obj_url);
	return same;
}
#ifdef SLIM_CONFIG_USE_WEBGL
slim_bool
DOMUtil_IsDirtyImage(TScriptEngine in_engine, TDOMObj self)
{
	
	slim_int err;
	TPageDepot *out_depot;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	
	slim_pix element_pix, parent_pix;
	TNetDoc *netdoc;
	TPageEditor *editor;
	TPageOutline *outline;
	THTMLBox *box;
	
	TPageImage* image;
	slim_bool dirty=slim_false;
	/* Check layout done */
	err = TDOMObj_GetElementPix2(in_engine, self, &editor, &element_pix);
	if (err == SLIM_E_OK) {
		
		TDOMObj_GetNetDocPix(engine_class, self, &netdoc, &parent_pix);
		
		out_depot = TNetDoc_PageDepot(netdoc);
		outline = TNetDoc_PageOutline(netdoc);
		box = TPageOutline_LocateItem(outline, parent_pix);
		image = TPageDepot_LocateItem(out_depot, box->uImageElement.fPageImage);
		if(image->fPageImageFlag & SLIM_PAGEIMAGE_DIRTY)
		{
			dirty=slim_true;
		}
		TPageDepot_UnlocateItem(out_depot, box->uImageElement.fPageImage);
		TPageOutline_UnlocateItem(outline, parent_pix);
		
		return dirty;
	}
	return slim_true;
}
#endif
static slim_pix
DOMUtil_GetParentIfNodeIsText(TPageOutline *in_outline, slim_pix in_pix)
{
	int type_id;

	type_id = TPageOutline_ItemTypeID(in_outline, in_pix);
	if (type_id == SLIM_OUTLINE_TYPEID_TEXT)
		in_pix = TPageOutline_ParentItem(in_outline, in_pix);

#ifdef SLIM_CONFIG_DEBUG
	type_id = TPageOutline_ItemTypeID(in_outline, in_pix);
	SLIM_ASSERT(type_id != SLIM_OUTLINE_TYPEID_TEXT);
#endif

	return in_pix;
}

slim_bool
DOMUtil_RangePartiallySelectsNodes(TPageOutline *in_outline, slim_pix in_start_pix, slim_pix in_end_pix)
{
	in_start_pix = DOMUtil_GetParentIfNodeIsText(in_outline, in_start_pix);
	in_end_pix = DOMUtil_GetParentIfNodeIsText(in_outline, in_end_pix);

	return in_start_pix != in_end_pix;
}
#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */




