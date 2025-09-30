/*
	Copyright(c) 2010 - 2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/npglue.h>
#ifdef SLIM_CONFIG_DOM
#include <slim/www/domevent.h>
#include <slim/private/www/domevent.h>
#include <slim/private/token/domev.h>
#endif


#ifdef SLIM_CONFIG_DEPOT_DEBUG_DUMPTREE

#if defined(SLIM_CONFIG_MEMNODE_DEBUG) && defined(SLIM_CONFIG_MEMORY_STANDARD) && !defined(SLIM_CONFIG_POINTER_MEMNODE)
#define NF3_TREE_VERIFY_PIX(tree, pix) (TStdMemNode_VerifyPix(&(tree)->fBase.fBase, SLIM_VARBAG_PIX_OFFS(pix)))
#else
#define NF3_TREE_VERIFY_PIX(tree, pix) (slim_true)
#endif
#define NF3_TREE_VERIFY_PIX_OR_NIL(tree, pix) ((pix) ? NF3_TREE_VERIFY_PIX(tree, (pix)) : 0)
#define NF3_OUTLINE_VERIFY_PIX_OR_NIL(outline, pix) (NF3_TREE_VERIFY_PIX_OR_NIL(&(outline)->fTree.fBase, (pix)))
#define NF3_DEPOT_VERIFY_PIX_OR_NIL(depot, pix) (NF3_TREE_VERIFY_PIX_OR_NIL(&(depot)->fTree, (pix)))

#define DUMP_RECT(r)	(r).fX, (r).fY, (r).fWidth, (r).fHeight
#define DUMP_EDGE(e)	(e)[0], (e)[1], (e)[2], (e)[3]
#define DUMP_AXES(e)	(e)[0], (e)[1]

enum {
	DEPOT_FONT,
	DEPOT_INCLUSION,
	DEPOT_INCLUSION_CONTENT,
	DEPOT_IMAGE,
	DEPOT_EVENTTARGET,
	DEPOT_IMAGEENTRY,
	DEPOT_LISTENER,
	DEPOT_NAMEDMAP,
	DEPOT_AREA,
	DEPOT_FORM,
	DEPOT_INPUT,
	DEPOT_EMBED,
	DEPOT_FRAME,
	DEPOT_STAND_BY,
	DEPOT_BLINKER,
	DEPOT_MARQUEE,
	DEPOT_MARQUEE_SIGNAL,
	DEPOT_STYLE,
	DEPOT_EVENT,
	DEPOT_THREAD,
	DEPOT_SCRIPT,
	DEPOT_PROGRESS,
#ifdef SLIM_CONFIG_USE_CANVAS
	DEPOT_CANVAS,
#endif /* SLIM_CONFIG_USE_CANVAS */
	DEPOT_OUTPUT,
	DEPOT_TYPES
};

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cSlim_InputName[] = {
	SLIM_T("TEXT"),
	SLIM_T("PASSWORD"),
	SLIM_T("CHECKBOX"),
	SLIM_T("RADIO"),
	SLIM_T("SUBMIT"),
	SLIM_T("RESET"),
	SLIM_T("FILE"),
	SLIM_T("HIDDEN"),
	SLIM_T("IMAGE"),
	SLIM_T("BUTTON"),
	SLIM_T("TEXTAREA"),
	SLIM_T("SELECT"),
	SLIM_T("OPTION"),
	SLIM_T("OPTGROUP")
};

static void
dump_edge(slim_byte *in_end_table, slim_bool in_end, slim_int in_depth, PageDepot_DebugDumpTreeProc in_write_proc, slim_opaque in_aux)
{
	slim_int i;
	slim_bool b;

	if (in_depth <= 0) {
		return ;
	}
	i = in_depth - 1;
	if (i < 256 * 8) {
		if (in_end) {
			in_end_table[i >> 3] |= 1 << (i & 7);
		} else {
			in_end_table[i >> 3] &= ~(1 << (i & 7));
		}
	}
	for (i = 0; i < in_depth; i++) {
		if (i >= 256 * 8) {
			b = slim_true;
		} else {
			b = in_end_table[i >> 3] & (1 << (i & 7));
		}
		if (i == in_depth - 1) {
			if (b) {
				(*in_write_proc)(in_aux, "`---");
			} else {
				(*in_write_proc)(in_aux, "+---");
			}
		} else {
			if (b) {
				(*in_write_proc)(in_aux, "    ");
			} else {
				(*in_write_proc)(in_aux, "|   ");
			}
		}
	}
}


static void
dump_text(slim_char *in_s, slim_int in_len, PageDepot_DebugDumpTreeProc in_write_proc, slim_opaque in_aux)
{
	slim_split_ss ss[2];
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while (ss[0].len > 0) {
		slim_splboth_delim(ss, SLIM_T("\n\r"));
		(*in_write_proc)(in_aux, "%.*s", ss[1].len, ss[1].s);
	}
}



static void 
dump_depot_sub(TPageDepot *self, slim_pix in_pix, slim_int in_type, PageDepot_DebugDumpTreeProc in_write_proc, slim_opaque in_aux)
{
	TDepotTreeTraverse trav;
	slim_pix pix;
	slim_byte end_table[256];
	slim_int dir;
	slim_int depth = 0;
	slim_int type = in_type;
	slim_bool end;
	void* p;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(end_table, 0, sizeof(slim_byte)*256);
#endif
	if(in_pix == slim_pix_nil)
		return;

	TDepotTreeTraverse_Initialize(&trav, in_pix, SLIM_DOWN); 
	if(in_pix != self->fNotFoundImageIncl && in_pix != self->fCorruptImageIncl && in_pix != self->fLoadingImageIncl)
	TDepotTreeTraverse_Next(&trav, &self->fTree, &pix, &dir);
	for (;;){
		if (TDepotTreeTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		depth += TDepotTreeTraverse_Next(&trav, &self->fTree, &pix, &dir);
		depth = (depth > 0) ? depth : 1;
		end = TPageDepot_NextItem(self, pix) == slim_pix_nil;
		if (dir == SLIM_UP) {
			switch(type) {
				case DEPOT_INCLUSION_CONTENT:
				case DEPOT_IMAGE:
				case DEPOT_LISTENER:
				case DEPOT_AREA:
				case DEPOT_INPUT:
				case DEPOT_OUTPUT:
				case DEPOT_MARQUEE_SIGNAL:
				case DEPOT_THREAD:
					type = (depth > 1) ? type : in_type;
				default: 
					break;
			}
			continue;
		}
		
		p = TPageDepot_LocateItem(self, pix);

		if (type == DEPOT_INPUT || type == DEPOT_OUTPUT) {
			if (((TPageInput*)p)->uCommon.fControlType == SLIM_PAGEOUTPUT)
				type = DEPOT_OUTPUT;
			else 
				type = DEPOT_INPUT;
		}
		
		dump_edge(end_table, end, depth, in_write_proc, in_aux);
		switch (type) {
		case DEPOT_FONT:
			{
				TPageFont *font =(TPageFont*)p;
				slim_char *s;
				if (font->fFontFamily) {
					s = TFixedString_Locate(font->fFontFamily);
				} else {
					s = SLIM_T("(null)");
				}
				if (font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
					(*in_write_proc)(in_aux, ("(%x) size %d, act size %d.%03d, weight %d, style %d, variant %d, family "),
							   pix,
							   font->fFontStyle.fFontSize,
							   SLIM_DECIMAL_FIXED_POINT_INT((slim_decimal_fixed_point)font->fActualSize),
							   SLIM_DECIMAL_FIXED_POINT_FRAC((slim_decimal_fixed_point)font->fActualSize),
							   font->fFontStyle.fFontWeight,
							   font->fFontStyle.fFontStyle,
							   font->fFontStyle.fFontVariant);
				} else {
					(*in_write_proc)(in_aux, ("(%x) size %d, act size %d, weight %d, style %d, variant %d, family "),
							   pix,
							   font->fFontStyle.fFontSize,
							   (slim_int)font->fActualSize,
							   font->fFontStyle.fFontWeight,
							   font->fFontStyle.fFontStyle,
							   font->fFontStyle.fFontVariant);
				}
				dump_text(s, slim_strlen(s), in_write_proc, in_aux);
				(*in_write_proc)(in_aux, (" adjust %d, stretch %d"), font->fFontStyle.fFontSizeAdjust, font->fFontStyle.fFontStretch);

				if (font->fFontFamily) {
					TFixedString_Unlocate(font->fFontFamily);
				}
			}
			break;
		case DEPOT_INCLUSION:
			{
				slim_char *url;
				TPageInclusion *inclusion = (TPageInclusion*)p;
				
				if (inclusion->fRequestURL) {
					url = TURLString_Locate(inclusion->fRequestURL);
				} else {
					url = SLIM_T("(null)");
				}
				if (inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE) {
					TPageInclusion_Image *image = (TPageInclusion_Image*)p;

					(*in_write_proc)(in_aux, ("(%x) IMAGE "), pix);
					if (inclusion->fRequestURL) {
						dump_text(url, slim_strlen(url), in_write_proc, in_aux);
						if (image->fImage) {
							iTWWWImage *wimage = TWWWImage_Lock(image->fImage);
							(*in_write_proc)(in_aux, (", %dx%dx%d=%dK, flag %x"),
								wimage->fWidth, wimage->fHeight, wimage->fFrames,
								wimage->fWidth * wimage->fHeight * wimage->fFrames * 4 / 1024, image->fFlag);
							TWWWImage_Unlock(image->fImage);
						} else {
							(*in_write_proc)(in_aux, (", width %d, height %d, flag %x"), image->fWidth, image->fHeight, image->fFlag);
						}
					} else if (self->fNotFoundImageIncl == pix) {
						(*in_write_proc)(in_aux, ("%s, width %d, height %d, flag %x"), SLIM_T("NotFound"), image->fWidth, image->fHeight, image->fFlag);
					} else if (self->fCorruptImageIncl == pix) {
						(*in_write_proc)(in_aux, ("%s, width %d, height %d, flag %x"), SLIM_T("Corrupt"), image->fWidth, image->fHeight, image->fFlag);
					} else if (self->fLoadingImageIncl == pix) {
						(*in_write_proc)(in_aux, ("%s, width %d, height %d, flag %x"), SLIM_T("Loading"), image->fWidth, image->fHeight, image->fFlag);
					} else {
						dump_text(url, slim_strlen(url), in_write_proc, in_aux);
						(*in_write_proc)(in_aux, (", width %d, height %d, flag %x"), image->fWidth, image->fHeight, image->fFlag);
					}
					type = DEPOT_IMAGE;
				} else if (inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_NSPLUGIN) {
					(*in_write_proc)(in_aux, ("(%x) NSPLUGIN "), pix);
					dump_text(url, slim_strlen(url), in_write_proc, in_aux);
				} else if (inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_NSP_STREAM) {
					TPageInclusion_NPStream *npstream = (TPageInclusion_NPStream*)p;
					(*in_write_proc)(in_aux, ("(%x) NSPLUGIN_STREAM "), pix); 
					dump_text(url, slim_strlen(url), in_write_proc, in_aux);	
					(*in_write_proc)(in_aux, (" flag %x, state %d, type %d, npinstance %x, npstream %x, pageembed %x"), 
						npstream->fStreamFlag, npstream->fState, npstream->fStreamType, npstream->fNPInstancePix, npstream->fNPStream, npstream->fPageEmbed);
				} else if (inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_STYLESHEET) {
					(*in_write_proc)(in_aux, ("(%x) STYLESHEET "), pix);
					dump_text(url, slim_strlen(url), in_write_proc, in_aux);
					type = DEPOT_INCLUSION_CONTENT;
				} else if (inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_SCRIPT) {
					(*in_write_proc)(in_aux, ("(%x) SCRIPT "), pix);
					dump_text(url, slim_strlen(url), in_write_proc, in_aux);
					type = DEPOT_INCLUSION_CONTENT;
				} else if (inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_OBJECT) {
					(*in_write_proc)(in_aux, ("(%x) OBJECT "), pix);
					dump_text(url, slim_strlen(url), in_write_proc, in_aux);
				} else {
					(*in_write_proc)(in_aux, ("(%x) UNKNOWN "), pix);
					dump_text(url, slim_strlen(url), in_write_proc, in_aux);
				}
				if (inclusion->fRequestURL) {
					TURLString_Unlocate(inclusion->fRequestURL);
				}

			}
			break;
		case DEPOT_IMAGE:
			{
				TPageImage *image = (TPageImage*)p;
				(*in_write_proc)(in_aux, ("(%x) type %d, flag %d, TWWWImage %x, alt text \""),
					pix, image->fPageImageType, image->fPageImageFlag, image->fImage);
				if (image->fAltText) {
					slim_char *altText = TString_Lock(image->fAltText);
					dump_text(altText, slim_strlen(altText), in_write_proc, in_aux);
					TString_Unlock(image->fAltText);
				} else {
					(*in_write_proc)(in_aux, ("%s"), SLIM_T("(nil)"));
				}
				(*in_write_proc)(in_aux, ("\", editor pix %x, doc width %d, doc height %d"),	
					image->fImageElement, image->fDocWidth, image->fDocHeight);
				if (image->fPageImageFlag & SLIM_PAGEIMAGE_IMAGEINPUT) {
					TPageImageInput *imageinput = (TPageImageInput *)image;
					(*in_write_proc)(in_aux, (", input = %x"), imageinput->fPageInput);
				}
			}
			break;
		case DEPOT_EVENTTARGET:
			{
				TPageEventTarget *et = (TPageEventTarget *)p;
				(*in_write_proc)(in_aux, ("(%x) %x outline %x, editor %x, [%d %d %d %d] [%d %d] (%08X <- * -> %08X) (%08X <- * -> %08X), "
					"tabindex %d, accesskey %d(%d)"),
					pix, et->fEventTargetFlag,
					et->fCommon.fOutlinePix, et->fEditorElement,
					DUMP_RECT(et->fBoundRect), et->fLeft, et->fBaseline,
					et->fNeighbor[SLIM_EVT_PREV], et->fNeighbor[SLIM_EVT_NEXT],
					et->fNeighbor[SLIM_EVT_PREV_ALT], et->fNeighbor[SLIM_EVT_NEXT_ALT],
					et->fTabIndex, et->fAccessKey, et->fAccessKey);
			}
			type = DEPOT_LISTENER;
			break;
		case DEPOT_IMAGEENTRY:
			{
				TPageFocusTarget *ft = (TPageFocusTarget *)p;
				if (ft->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY) {
					(*in_write_proc)(in_aux, ("(%x) IMAGEENTRY outline %x, page image %x "),
						pix, ft->uCommon.fOutlinePix, ft->uImageEntry.fPageImage);
					NF3_OUTLINE_VERIFY_PIX_OR_NIL(TBrowserPane_PageOutline(self->fPane), ft->uCommon.fOutlinePix);
					NF3_DEPOT_VERIFY_PIX_OR_NIL(self, ft->uImageEntry.fPageImage);
				} else if (ft->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY) {
					(*in_write_proc)(in_aux, ("(%x) NPSTREAMENTRY outline %x, page embed %x "),
						pix, ft->uCommon.fOutlinePix, ft->uNPStreamEntry.fPageEmbed);
					NF3_OUTLINE_VERIFY_PIX_OR_NIL(TBrowserPane_PageOutline(self->fPane), ft->uCommon.fOutlinePix);
					NF3_DEPOT_VERIFY_PIX_OR_NIL(self, ft->uNPStreamEntry.fPageEmbed);
				} else {
					SLIM_ASSERT(slim_false);
				}
			}
			break;
		case DEPOT_LISTENER:
			{
				TPageEventListener *listener = (TPageEventListener*)p;
				TPageEventListener_SrcAnchor *anchor;

#ifdef SLIM_CONFIG_DEBUG
				slim_char *listener_type = listener->uObject.fDebugName;
#else
				slim_char *listener_type = SLIM_T("");
#endif
				if (listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_ACCEPT_MIX) {
					(*in_write_proc)(in_aux, "(%x) %s mix", pix, listener_type);
				} else if (listener->uObject.fAcceptEventType == SLIM_PAGEEVENT_TYPEID_NONE) {
					(*in_write_proc)(in_aux, "(%x) none", pix, listener_type);
				} else if (listener->uObject.fAcceptEventType == SLIM_PAGEEVENT_TYPEID_USER) {
					slim_char *typeName = TFixedString_Lock(listener->uObject.fAcceptEventTypeName);
					(*in_write_proc)(in_aux, ("(%x) ") , pix);
					dump_text(typeName, slim_strlen(typeName), in_write_proc, in_aux);
					(*in_write_proc)(in_aux, ("(%d)"), listener->uObject.fAcceptEventType);
					TFixedString_Unlock(listener->uObject.fAcceptEventTypeName);
#ifdef SLIM_CONFIG_USE_HBBTV
				} else if (SLIM_PAGEEVENT_IS_STREAM_EVENT(listener->uObject.fAcceptEventType)) {
					slim_char *typeName = TFixedString_Lock(listener->uObject.fAcceptEventTypeName);
					(*in_write_proc)(in_aux, ("(%x) stream") , pix);
					dump_text(typeName, slim_strlen(typeName), in_write_proc, in_aux);
					(*in_write_proc)(in_aux, ("(%d) stream"), listener->uObject.fAcceptEventType);
					TFixedString_Unlock(listener->uObject.fAcceptEventTypeName);
#endif
				} else {
					int i = listener->uObject.fAcceptEventType;
#ifdef SLIM_CONFIG_DOM
					(*in_write_proc)(in_aux, ("(%x) %s %s(%d)"), pix, listener_type, DOMEventInfo_GetItemName(i), i);
#else
					(*in_write_proc)(in_aux, ("(%x) %s %d"), pix, listener_type, i);
#endif
				}
				
				switch (listener->uObject.fEventListenerType) {
				case SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR:
					{
						slim_char *url;
						anchor = &listener->uSrcAnchor;
						(*in_write_proc)(in_aux, (" url = "));
						url = anchor->fURL ? TURLString_Locate(anchor->fURL) : SLIM_T("(null)");
						dump_text(url, slim_strlen(url), in_write_proc, in_aux);					
						(*in_write_proc)(in_aux, (", target = "));
						dump_text(url, slim_strlen(url), in_write_proc, in_aux);
						if (anchor->fURL)
							TURLString_Unlocate(anchor->fURL);
						if (anchor->fTarget)
							TFixedString_Unlocate(anchor->fTarget);
					}
					break;
				case SLIM_PAGEEVENT_LISTENER_TYPE_ISMAPANCHOR:
					{
						slim_char *url, *target;
						anchor = (TPageEventListener_SrcAnchor *)TPageDepot_LockItem(self, listener->uIsMapAnchor.fSrcAnchorListenerPix);
						(*in_write_proc)(in_aux, (" url = "));
						url = anchor->fURL ? TURLString_Locate(anchor->fURL) : SLIM_T("(null)");
						dump_text(url, slim_strlen(url), in_write_proc, in_aux);
						target = anchor->fTarget ? TFixedString_Locate(anchor->fTarget) : SLIM_T("(null)");
						(*in_write_proc)(in_aux, (", target = "));
						dump_text(target, slim_strlen(target), in_write_proc, in_aux);
						(*in_write_proc)(in_aux, (", src anchor = %x"), listener->uIsMapAnchor.fSrcAnchorListenerPix);
						if (anchor->fURL)
							TURLString_Unlocate(anchor->fURL);
						if (anchor->fTarget)
							TFixedString_Unlocate(anchor->fTarget);
						TPageDepot_UnlockItem(self, listener->uIsMapAnchor.fSrcAnchorListenerPix);
					}
					break;
				case SLIM_PAGEEVENT_LISTENER_TYPE_USEMAP:
					{
						slim_char *name;
						(*in_write_proc)(in_aux, (", name = "));
						name = TFixedString_Locate(listener->uUseMap.fName);
						dump_text(name, slim_strlen(name), in_write_proc, in_aux);
						(*in_write_proc)(in_aux, (", map = %x"), listener->uUseMap.fMap);
						TFixedString_Unlocate(listener->uUseMap.fName);
					}
					break;
				case SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT:
				case SLIM_PAGEEVENT_LISTENER_TYPE_DOM:
					{
						if (listener->uScript.fScript) {
							slim_char *script;
							(*in_write_proc)(in_aux, (", script = "));
							script = TString_Locate(listener->uScript.fScript);
							dump_text(script, slim_strlen(script), in_write_proc, in_aux);
							TString_Unlocate(listener->uScript.fScript);
						} else {
							(*in_write_proc)(in_aux, (", script = %x"), listener->uScript.fFunction);
						}
					}
					break;
				case SLIM_PAGEEVENT_LISTENER_TYPE_OBSERVESTATE:
					(*in_write_proc)(in_aux, (", style = %x"), listener->uObserveState.fStyle);
					break;
				default:
					break;
				}
			}
			break;
		case DEPOT_NAMEDMAP:
			{
				TPageNamedMap *item = (TPageNamedMap*)p;
				slim_char *name;
				if (item && item->fName)
					name = TURLString_Locate(item->fName);
				else
					name = SLIM_T("(null)");
				(*in_write_proc)(in_aux, ("(%x) Name = "), pix);
				dump_text(name, slim_strlen(name), in_write_proc, in_aux);
				(*in_write_proc)(in_aux, (", Element = %x"), item->fElementPix);
				if (item->fName)
					TURLString_Unlocate(item->fName);
				type = DEPOT_AREA;
			}
			break;
		case DEPOT_AREA:
			{
				TPageMapArea *area = (TPageMapArea *)p;
				slim_char *tp;
				slim_int i;
				switch (area->fType){
				case SLIM_PAGENAMEDMAP_AREA_DEFAULT:	tp = SLIM_T("DEFAULT"); break;
				case SLIM_PAGENAMEDMAP_AREA_RECT:		tp = SLIM_T("RECT"); break;
				case SLIM_PAGENAMEDMAP_AREA_CIRCLE:		tp = SLIM_T("CIRCLE"); break;
				case SLIM_PAGENAMEDMAP_AREA_POLY:		tp = SLIM_T("POLY"); break;
				default: tp = SLIM_T("?"); break;
				}
				(*in_write_proc)(in_aux, ("(%x) %s, Element = %x, Href = %d, NoHref = %d"), pix, tp, area->fEditorElement, area->fHref, area->fNoHref);
				for(i = 0; i < area->fCoordsLen; i++) {
					(*in_write_proc)(in_aux,(", %d"), area->fCoords[i]);
				}
			}

			break;
		case DEPOT_FORM:
			{
				TPageForm *form = (TPageForm*)p;
				slim_char *cs;
				if (form->fActionURL) {
					slim_char *url = TFixedString_Locate(form->fActionURL);
					(*in_write_proc)(in_aux, ("(%x) Action = "), pix);
					dump_text(url, slim_strlen(url), in_write_proc, in_aux);
					TFixedString_Unlocate(form->fActionURL);
				} else {
					(*in_write_proc)(in_aux, ("(%x) Action = (null)"), pix);
				}

				switch(form->fMethod) {
				case SLIM_CONTENT_METHOD_GET: cs = SLIM_T("GET"); break;
				case SLIM_CONTENT_METHOD_POST: cs = SLIM_T("POST"); break;
				default: cs = SLIM_T("?"); break;
				}
				(*in_write_proc)(in_aux, (", Method = %s"), cs);

				switch(form->fPostEncoding) {
				case SLIM_CONTENT_POST_URLENCODED: cs = SLIM_T("urlencoded"); break;
				case SLIM_CONTENT_POST_PLAINTEXT: cs = SLIM_T("text/plain"); break;
				case SLIM_CONTENT_POST_MULTIPART: cs = SLIM_T("multipart"); break;
				default: cs = SLIM_T("?"); break;
				}
				(*in_write_proc)(in_aux, (", Enctype = %s"), cs);

				if (form->fFormName) {
					slim_char *name = TString_Locate(form->fFormName);
					(*in_write_proc)(in_aux, (", Name = "));
					dump_text(name, slim_strlen(name), in_write_proc, in_aux);
					TString_Unlocate(form->fFormName);
				}
				if (form->fFormID) {
					slim_char *id = TString_Locate(form->fFormID);
					(*in_write_proc)(in_aux, (", ID = "));
					dump_text(id, slim_strlen(id), in_write_proc, in_aux);
					TString_Unlocate(form->fFormID);
				}
				if (form->fTarget) {
					slim_char *target = TFixedString_Locate(form->fTarget);
					(*in_write_proc)(in_aux, (", Target = "));
					dump_text(target, slim_strlen(target), in_write_proc, in_aux);
					TFixedString_Unlocate(form->fTarget);
				} else {
					(*in_write_proc)(in_aux, (", Target = (null)"));
				}

				if (form->fAccept) {
					slim_char *accept = TString_Locate(form->fAccept);
					(*in_write_proc)(in_aux, (", Accept = "));
					dump_text(accept, slim_strlen(accept), in_write_proc, in_aux);
					TString_Unlocate(form->fAccept);
				}
				(*in_write_proc)(in_aux, (", Chset = %d, Outline = %x, Element = %x"), form->fAcceptCharSet, form->fOutlinePix, form->fEditorElement);
				type = DEPOT_INPUT;
			}

			break;
		case DEPOT_INPUT:
			{
				slim_char *name, *value, *label, *cdata;
				TPageInput *input = (TPageInput*)p;

				name = value = label = cdata = SLIM_T("(null)");
				if (input->uCommon.fName)
					name = TString_Locate(input->uCommon.fName);
				if (input->uInputCommon.fValue)
					value = TString_Locate(input->uInputCommon.fValue);

				(*in_write_proc)(in_aux, ("(%x) %s, flag = %x, outline = %x, form = %x, name = "),
					pix, cSlim_InputName[input->uCommon.fControlType], input->uCommon.fControlFlag, input->uCommon.fOutlinePix, input->uCommon.fFormPix);
				dump_text(name, slim_strlen(name), in_write_proc, in_aux);
				(*in_write_proc)(in_aux, (", value = "));
				dump_text(value, slim_strlen(value), in_write_proc, in_aux);
				(*in_write_proc)(in_aux, (", chset = %d, color = %x, bgcolor = %x"), input->uInputCommon.fCharset, input->uInputCommon.fColor, input->uInputCommon.fBackgroundColor);
				if (input->uCommon.fControlType == SLIM_PAGEINPUT_OPTION) {
					if (input->uOption.fLabel)
						label = TString_Locate(input->uOption.fLabel);
					if (input->uOption.fCDATA)
						cdata = TString_Locate(input->uOption.fCDATA);
					(*in_write_proc)(in_aux, (", select = %x, optgroup = %x, label = "), input->uOption.fSelectPix, input->uOption.fOptGroupPix);
					dump_text(label, slim_strlen(label), in_write_proc, in_aux);
					(*in_write_proc)(in_aux, (", cdata = ")); 
					dump_text(cdata, slim_strlen(cdata), in_write_proc, in_aux);
				} else {
					(*in_write_proc)(in_aux, (", width = %d, height = %d, naturalWidth = %d, naturalHeight = %d"),
						input->uReplaced.fWidth, input->uReplaced.fHeight, input->uReplaced.fNaturalWidth, input->uReplaced.fNaturalHeight);
					if (input->uCommon.fControlType == SLIM_PAGEINPUT_SELECT) {
						(*in_write_proc)(in_aux, (", size = %d, length = %d"),
							input->uSelect.fSize, input->uSelect.fLength);
					}
				}
				if (input->uCommon.fName)
					TString_Unlocate(input->uCommon.fName);
				if (input->uInputCommon.fValue)
					TString_Unlocate(input->uInputCommon.fValue);
				if (input->uCommon.fControlType == SLIM_PAGEINPUT_OPTION) {
					if (input->uOption.fLabel)
						TString_Unlocate(input->uOption.fLabel);
					if (input->uOption.fCDATA)
						TString_Unlocate(input->uOption.fCDATA);
				}
			}
			break;
		case DEPOT_OUTPUT:
			{
				slim_char *value;
				TPageOutput *output = (TPageOutput*)p;
				
				value = SLIM_T("(null)");

				(*in_write_proc)(in_aux, ("(%x), outline = %x, form = %x"),
					pix, output->uCommon.fOutlinePix, output->uCommon.fFormPix);
				dump_text(value, slim_strlen(value), in_write_proc, in_aux);
			}
			break;
		case DEPOT_EMBED:
			{
				TPageEmbed *embed = (TPageEmbed*)p;
				(*in_write_proc)(in_aux, ("(%x) flag = %d, outline = %x, incl = %x, plugin = %x"), pix, embed->fEmbedFlag, embed->fOutlinePix, embed->fNPStreamInclusionPix, embed->fPluginPix);
			}
			break;
		case DEPOT_FRAME:
			{
				TPageFrameBase *framebase = (TPageFrameBase *)p;
				if (framebase->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMESET) {
					TPageFrameSet *frameset = (TPageFrameSet *)p;
					slim_char *rowstr, *colstr;
					rowstr = frameset->fInfo.fRowsStr ? TFixedString_Lock(frameset->fInfo.fRowsStr) : SLIM_T("(nil)");
					colstr = frameset->fInfo.fColsStr ? TFixedString_Lock(frameset->fInfo.fColsStr) : SLIM_T("(nil)");
					(*in_write_proc)(in_aux, ("(%x) flag = %x, outline = %x, pane = %x, comp w/h = (%d, %d), pix, rows = "),
						pix,
						frameset->fFrameFlag, frameset->fOutlinePix, frameset->fBrowserPane,
						frameset->fComputedWidth, frameset->fComputedHeight);
					dump_text(rowstr, slim_strlen(rowstr), in_write_proc, in_aux);
					(*in_write_proc)(in_aux, (", cols = "));
					dump_text(colstr, slim_strlen(colstr), in_write_proc, in_aux);
					(*in_write_proc)(in_aux, (", border color = %x, border width = %d"), frameset->fBorderColor, frameset->fInfo.fBorderWidth);
					if (frameset->fInfo.fRowsStr)
						TFixedString_Unlock(frameset->fInfo.fRowsStr);
					if (frameset->fInfo.fColsStr)
						TFixedString_Unlock(frameset->fInfo.fColsStr);
				} else {
					TPageFrame *frame = (TPageFrame *)p;
					slim_char *name, *url;
					name = frame->fFrameName ? TFixedString_Lock(frame->fFrameName) : SLIM_T("(nil)");
					url = frame->fSourceURL ? TURLString_Lock(frame->fSourceURL) : SLIM_T("(nil)");
					(*in_write_proc)(in_aux, ("(%x) flag = %x, outline = %x, pane = %x, comp w/h = (%d, %d), force w/h = (%d, %d), name = "),
						pix,
						frame->fFrameFlag, frame->fOutlinePix, frame->fBrowserPane,
						frame->fComputedWidth, frame->fComputedHeight, frame->fForcedWidth, frame->fForcedHeight);
					dump_text(name, slim_strlen(name), in_write_proc, in_aux);
					(*in_write_proc)(in_aux, (", marginw = %d, marginh = %d, scrolling = %d, border color = %x, url = "), 
						frame->fMarginWidth, frame->fMarginHeight, frame->fScrolling, frame->fBorderColor);
					dump_text(url, slim_strlen(url), in_write_proc, in_aux);
					if (frame->fFrameName)
						TFixedString_Unlock(frame->fFrameName);
					if (frame->fSourceURL)
						TURLString_Unlock(frame->fSourceURL);
				}
			}
			break;
		case DEPOT_STAND_BY:
			{
				TPageStandBy *standby = (TPageStandBy *)p;
				(*in_write_proc)(in_aux, ("(%x) outline = %x, incl = %x"), pix, standby->fOutlinePix, standby->fInclusionPix);
			}
			break;
		case DEPOT_BLINKER:
			{
				TPageBlinker *blinker = (TPageBlinker*)p;
				(*in_write_proc)(in_aux, ("(%x) editor = %x, [%d %d %d %d]"), pix, blinker->fEditorElement, DUMP_RECT(blinker->fBoundRect));
			}
			break;
		case DEPOT_MARQUEE:
			{
				TPageMarquee *marquee = (TPageMarquee*)p;
				TPageTimer_Marquee *timer = (TPageTimer_Marquee*)TPageDepot_LocateItem(self, marquee->fPageTimer);
				(*in_write_proc)(in_aux, ("(%x) editor = %x"), pix, timer->fEditorElement);
				TPageDepot_UnlocateItem(self, marquee->fPageTimer);
				type = DEPOT_MARQUEE_SIGNAL;
			}
			break;
		case DEPOT_MARQUEE_SIGNAL:
			{
				TPageMarquee_Signal *sign = (TPageMarquee_Signal*)p;
				(*in_write_proc)(in_aux, ("(%x) target = %x"), pix, sign->fEventTarget);
			}
			break;
		case DEPOT_STYLE:
			{
				TPageStyle *page_style = (TPageStyle*)p;
				slim_char *url, *title;
				url = page_style->fURL ? TURLString_Lock(page_style->fURL) : SLIM_T("(nil)");
				title = page_style->fTitle ? TFixedString_Lock(page_style->fTitle) : SLIM_T("(nil)");
				(*in_write_proc)(in_aux, ("(%x) flag = %x, state = %d, "), pix, page_style->fStyleFlag, page_style->fStyleState);
				if (TPageStyle_Source(page_style) == SLIM_PAGESTYLE_SRC_IMPORTED) {
					(*in_write_proc)(in_aux, ("offset = %d"), (slim_int)page_style->fIdentifier);
				} else {
					(*in_write_proc)(in_aux, ("outline = %x"), (slim_pix)page_style->fIdentifier);
				}
				(*in_write_proc)(in_aux, (", media = %x, inclusion = %x, URL = "), page_style->fMediaTypes, page_style->fInclusionPix);
				dump_text(url, slim_strlen(url), in_write_proc, in_aux);
				(*in_write_proc)(in_aux, (", title = "));
				dump_text(title, slim_strlen(title), in_write_proc, in_aux);
				(*in_write_proc)(in_aux, (", @media = %x"), page_style->fAtMediaTypes);
				if (page_style->fTitle)
					TFixedString_Unlock(page_style->fTitle);
				if (page_style->fURL)
					TURLString_Unlock(page_style->fURL);
			}
			break;
		case DEPOT_EVENT:
			{
				TPageEvent *page_event = (TPageEvent*)p;
				TPageEventHolder *holder;
				slim_int tp = page_event->u.Object.fEventType->fID;
#ifdef SLIM_CONFIG_DOM
				if (tp >= 0 && tp < SLIM_PAGEEVENT_TYPES) {
					(*in_write_proc)(in_aux, ("(%x) %s(%d)"), pix, DOMEventInfo_GetItemName(tp), tp);
				} else
#endif
				{
					(*in_write_proc)(in_aux, ("(%x) %d"), pix, tp);
				}
				holder = (TPageEventHolder *)p;
				if (holder->uCommon.fHolderFlag & SLIM_EVENTHOLDER_FLAG_PREPARED)
					(*in_write_proc)(in_aux, " prepared");
				if (holder->uCommon.fHolderFlag & SLIM_EVENTHOLDER_FLAG_WAIT)
					(*in_write_proc)(in_aux, " wait");
			}
			type = DEPOT_THREAD;
			break;
		case DEPOT_THREAD:
			{
				TPageThread *page_thread = (TPageThread*)p;
				switch(page_thread->uExecute.fType) {
				case SLIM_PAGETHREAD_EVENT:
					(*in_write_proc)(in_aux, ("event"));
					break;
				case SLIM_PAGETHREAD_SCHEME:
					(*in_write_proc)(in_aux, ("scheme"));
					break;
				case SLIM_PAGETHREAD_TIMER:
					(*in_write_proc)(in_aux, ("timer"));
					break;
				case SLIM_PAGETHREAD_ELEMENT:
					(*in_write_proc)(in_aux, ("element pagescript=%x"), page_thread->uElement.fPageScript);
					break;
				default:
					SLIM_ASSERT(slim_false);
					(*in_write_proc)(in_aux, ("unknown"));
					break;
				}
			}
			break;
		case DEPOT_SCRIPT:
			{
				TPageScript *page_script = (TPageScript*)p;
				(*in_write_proc)(in_aux, ("(%x) flag=%x outline=%x, incl=%x, line=%d, usecount=%d"),
					pix, page_script->fScriptFlag, page_script->fOutlinePix, page_script->fInclusionPix, page_script->fLineNumber, page_script->fUseCount);
			}
			break;
#ifdef SLIM_CONFIG_USE_CANVAS
		case DEPOT_CANVAS:
			{
				TPageCanvas *canvas = (TPageCanvas*)p;
				(*in_write_proc)(in_aux, ("(%x) TWWWCanvas = %x, width = %d, height = %d"), pix, canvas->fCanvas, canvas->fWidth, canvas->fHeight);
			}
			break;
#endif /* SLIM_CONFIG_USE_CANVAS */
		}
		TPageDepot_UnlocateItem(self, pix);
		(*in_write_proc)(in_aux, "\n");

		if (type == DEPOT_INCLUSION_CONTENT) {
			slim_vhandle v;
			TPageInclusion *inclusion = (TPageInclusion*)TPageDepot_LocateItem(self, pix);
			v = inclusion->fContent ? TContent_Content(inclusion->fContent) : slim_nil;
			if (v != slim_nil) {
				slim_char *cont = slim_vhandle_locate(v);
				slim_int length = TContent_ContentLength(inclusion->fContent);
				dump_edge(end_table, slim_true, depth + 1, in_write_proc, in_aux);
				length = SLIM_MIN(length, 2048);
				dump_text(cont, length, in_write_proc, in_aux);
				(*in_write_proc)(in_aux, "\n");
				slim_vhandle_unlocate(v);
			}
			TPageDepot_UnlocateItem(self, pix);
		}

		
	}
}


#ifdef SLIM_CONFIG_USE_NSPLUGIN
enum {
	PLUGIN_CLASS,
	PLUGIN_INSTANCE,
	PLUGIN_OBJECT,
	PLUGIN_MEMBER
};

static void 
dump_plugin(TNSPlugin *in_plugin, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_type, PageDepot_DebugDumpTreeProc in_write_proc, slim_opaque in_aux, slim_int in_depth)
{
	slim_pix class_pix;
	slim_pix next_pix;
	TNSPlugin_Class *classe;
	TNSPlugin_Instance *instance;
	TNSPlugin_NDCObject *object;
	TNSPlugin_NDCMember *member;
	slim_byte end_table[256];
	slim_bool end;
	slim_int depth;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(end_table, 0, sizeof(slim_byte)*256);
#endif

	while(in_pix) {
		next_pix = in_pix;	
		end = TNSPlugin_NextItem(in_plugin, next_pix) == slim_nil;
		switch(in_type) {
		case PLUGIN_CLASS:
			dump_plugin(in_plugin, in_pane, TNSPlugin_FirstChild(in_plugin, in_pix), PLUGIN_INSTANCE, in_write_proc, in_aux, in_depth);
			break;
		case PLUGIN_INSTANCE:
			instance = (TNSPlugin_Instance*)TNSPlugin_LockItem(in_plugin, in_pix);
			if (instance->fBrowserPane == in_pane) {
				slim_char *name, *mime;
				class_pix = TNSPlugin_ParentItem(in_plugin, in_pix);
				classe = (TNSPlugin_Class*)TNSPlugin_LocateItem(in_plugin, class_pix);
				dump_edge(end_table, end, in_depth, in_write_proc, in_aux);
				(*in_write_proc)(in_aux, ("(%x) '"), in_pix);
				name = TString_Lock(classe->fName);
				dump_text(name, slim_strlen(name), in_write_proc, in_aux);
				(*in_write_proc)(in_aux, ("' '"));
				mime = TString_Lock(classe->fMIMEType);
				dump_text(mime, slim_strlen(mime), in_write_proc, in_aux);
				(*in_write_proc)(in_aux, ("', npp=%x AWSEW=%x(%x) NPW=%x PageEmbed=%x"),
					instance->fNPInstance, instance->fAWSEmbedWindow, instance->fCompatWindow, instance->fNPWindow, instance->fPageEmbedPix);
				(*in_write_proc)(in_aux, "\n");
				TString_Unlock(classe->fName);
				TString_Unlock(classe->fMIMEType);
				TNSPlugin_UnlocateItem(in_plugin, class_pix);
				if (instance->fNDCObject) {
					depth = (instance->fNDCObject == slim_pix_nil) ? in_depth : in_depth + 1;
					dump_plugin(in_plugin, in_pane, instance->fNDCObject, PLUGIN_OBJECT, in_write_proc, in_aux, depth);
				}
				next_pix = TNSPlugin_FirstChild(in_plugin, instance->fNDCObjectList);
				depth = (next_pix == slim_pix_nil) ? in_depth : in_depth + 1;
				dump_plugin(in_plugin, in_pane, next_pix, PLUGIN_OBJECT, in_write_proc, in_aux, depth);
			}
			TNSPlugin_UnlockItem(in_plugin, in_pix);
			break;
		case PLUGIN_OBJECT:
			object = (TNSPlugin_NDCObject*)TNSPlugin_LockItem(in_plugin, in_pix);
			dump_edge(end_table, end, in_depth, in_write_proc, in_aux);
			(*in_write_proc)(in_aux, ("NDCObject(%x) flag %x, userdata %x, script %x"), in_pix, object->fFlag, object->fUserData, object->fScriptObject);
			next_pix = TNSPlugin_FirstChild(in_plugin, in_pix);
			depth = (next_pix == slim_pix_nil) ? in_depth : in_depth + 1;
			dump_plugin(in_plugin, in_pane, next_pix, PLUGIN_MEMBER, in_write_proc, in_aux, depth);
			(*in_write_proc)(in_aux, "\n");
			TNSPlugin_UnlockItem(in_plugin, in_pix);
			break;
		case PLUGIN_MEMBER:
			member = (TNSPlugin_NDCMember*)TNSPlugin_LockItem(in_plugin, in_pix);
			switch(member->uCommon.fMemberType) {
			case SLIM_NSPLUGIN_NDC_MEMBER_PROP:
				{
					slim_char *name = TFixedString_Lock(member->uProp.fPropName);
					dump_edge(end_table, end, in_depth, in_write_proc, in_aux);
					(*in_write_proc)(in_aux, ("NDCProp(%x) "), in_pix);
					dump_text(name, slim_strlen(name), in_write_proc, in_aux);
					(*in_write_proc)(in_aux, (", userdata %x"), member->uProp.fUserData);
					(*in_write_proc)(in_aux, "\n");
					TFixedString_Unlock(member->uProp.fPropName);
				}
				break;
			case SLIM_NSPLUGIN_NDC_MEMBER_METHOD:
				{
					slim_char *name = TFixedString_Lock(member->uMethod.fMethodName);
					dump_edge(end_table, end, in_depth, in_write_proc, in_aux);
					(*in_write_proc)(in_aux, ("NDCMethod(%x) "), in_pix);
					dump_text(name, slim_strlen(name), in_write_proc, in_aux);
					(*in_write_proc)(in_aux, (", userdata %x, script %x"), member->uMethod.fUserData, member->uMethod.fMethodObject);
					(*in_write_proc)(in_aux, "\n");
					TFixedString_Unlock(member->uMethod.fMethodName);
				}
				break;
			}
			TNSPlugin_UnlockItem(in_plugin, in_pix);
			break;
		default: 
			(*in_write_proc)(in_aux, ("Default(%x)"), in_pix);
			(*in_write_proc)(in_aux, "\n");
			break;
		}
		in_pix = TNSPlugin_NextItem(in_plugin, in_pix);

	}
	return;
}
#endif

void
TPageDepot_DebugDumpTree(TPageDepot *self, PageDepot_DebugDumpTreeProc in_write_proc, slim_opaque in_aux)
{

	(*in_write_proc)(in_aux, "*PageFontList\n");
	dump_depot_sub(self, self->fPageFontList, DEPOT_FONT, in_write_proc, in_aux);

	(*in_write_proc)(in_aux, "*PageInclusionList\n");
	dump_depot_sub(self, self->fNotFoundImageIncl, DEPOT_INCLUSION, in_write_proc, in_aux);
	dump_depot_sub(self, self->fCorruptImageIncl, DEPOT_INCLUSION, in_write_proc, in_aux);
	dump_depot_sub(self, self->fLoadingImageIncl, DEPOT_INCLUSION, in_write_proc, in_aux);
	dump_depot_sub(self, self->fPageInclusionList, DEPOT_INCLUSION, in_write_proc, in_aux);

	/*
	    For dubug porpose, we don't call TPageDepot_SyncEventTargetRect().
	    If you want to see real Event Target Rects, please call TPageDepot_SyncEventTargetRect().
	 */
	(*in_write_proc)(in_aux, "*EventTargetList\n");
	dump_depot_sub(self, self->fEventTargetList, DEPOT_EVENTTARGET, in_write_proc, in_aux);

	(*in_write_proc)(in_aux, "*ImageEntryList\n");
	dump_depot_sub(self, self->fImageEntryList, DEPOT_IMAGEENTRY, in_write_proc, in_aux);

	(*in_write_proc)(in_aux, "*NamedMapList\n");
	dump_depot_sub(self, self->fNamedMapList, DEPOT_NAMEDMAP, in_write_proc, in_aux);

	(*in_write_proc)(in_aux, "*PageFormList\n");
	dump_depot_sub(self, self->fPageFormList, DEPOT_FORM, in_write_proc, in_aux);

	(*in_write_proc)(in_aux, "*PageEmbedList\n");
	dump_depot_sub(self, self->fPageEmbedList, DEPOT_EMBED, in_write_proc, in_aux);

	(*in_write_proc)(in_aux, "*PageFrameList\n");
	dump_depot_sub(self, self->fPageFrameList, DEPOT_FRAME, in_write_proc, in_aux);

	(*in_write_proc)(in_aux, "*PageStandByList\n");
	dump_depot_sub(self, self->fPageStandByList, DEPOT_STAND_BY, in_write_proc, in_aux);

	(*in_write_proc)(in_aux, "*PageBlinkerList\n");
	dump_depot_sub(self, self->fPageBlinkerList, DEPOT_BLINKER, in_write_proc, in_aux);

	(*in_write_proc)(in_aux, "*PageMarqueeList\n");
	dump_depot_sub(self, self->fPageMarqueeList, DEPOT_MARQUEE, in_write_proc, in_aux);

	(*in_write_proc)(in_aux, "*PageStyleTree\n");
	dump_depot_sub(self, self->fPageStyleTree, DEPOT_STYLE, in_write_proc, in_aux);

	(*in_write_proc)(in_aux, "*UnchainPageStyleTree\n");
	dump_depot_sub(self, self->fUnchainPageStyleTree, DEPOT_STYLE, in_write_proc, in_aux);

	(*in_write_proc)(in_aux, "*PageProgList\n");
	dump_depot_sub(self, self->fPageProgList, DEPOT_PROGRESS, in_write_proc, in_aux);

#ifdef SLIM_CONFIG_USE_CANVAS
	if (TBrowserPane_EnableCanvasElement(self->fPane)) {
		(*in_write_proc)(in_aux, "*PageCanvasList\n");
		dump_depot_sub(self, self->fPageCanvasList, DEPOT_CANVAS, in_write_proc, in_aux);
	}
#endif /* SLIM_CONFIG_USE_CANVAS */

	(*in_write_proc)(in_aux, "*PageEventList\n");
	dump_depot_sub(self, self->fEventList, DEPOT_EVENT, in_write_proc, in_aux);

	(*in_write_proc)(in_aux, "*PageScriptList\n");
	dump_depot_sub(self, self->fScriptList, DEPOT_SCRIPT, in_write_proc, in_aux);

#ifdef SLIM_CONFIG_USE_NSPLUGIN
	{
	TNSPlugin *plugin = &self->fPane->fClass->fBrowser->fNSPlugin;
	
	(*in_write_proc)(in_aux, "*NSPlugin\n");
	dump_plugin(plugin, self->fPane, TNSPlugin_FirstCertainClass(plugin), PLUGIN_CLASS, in_write_proc, in_aux, 1);
	}
#endif
	return;
}


#endif
