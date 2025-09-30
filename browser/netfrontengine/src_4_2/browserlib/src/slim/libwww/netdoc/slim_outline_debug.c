/*
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_OUTLINE_DEBUG_DUMPTREE

static slim_int
TPageOutline_AttrsFlag(TPageOutline *in_outline, slim_pix in_attr_pix)
{
	TOutlineAttributes *attrs;
	slim_int flag;
	slim_pix pix;

	pix = in_attr_pix;
	flag = SLIM_FLAG_NONE;
	while (pix != slim_pix_nil) {
		attrs = (TOutlineAttributes *)TPageOutline_LocateItem(in_outline, pix);
		flag |= attrs->fAttrsFlag;
		TPageOutline_UnlocateItem(in_outline, pix);
		pix = TPageOutline_FirstChild(in_outline, pix);
	}
	return flag;	
}

static void
dump_edge(slim_byte *in_end_table, slim_bool in_end, slim_int in_depth, PageOutline_DebugDumpTreeProc in_write_proc, slim_opaque in_aux)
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
dump_text(slim_char *in_s, slim_int in_len, PageOutline_DebugDumpTreeProc in_write_proc, slim_opaque in_aux)
{
	slim_split_ss ss[2];
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while (ss[0].len > 0) {
		slim_splboth_delim(ss, SLIM_T("\n\r"));
		(*in_write_proc)(in_aux, "%.*s", ss[1].len, ss[1].s);
	}
}

void
TPageOutline_DebugDumpTree(TPageOutline *self, slim_pix in_pix, PageOutline_DebugDumpTreeProc in_write_proc, slim_opaque in_aux)
{
	TPageOutlineTraverse trav;
	TOutlineItem *outline_item;
	slim_pix pix, attr_pix;
	slim_int id, depth, dir;
	slim_bool end;
	slim_byte end_table[256];
	slim_split_ss ss;
	slim_char *s;
	TFixedString uri, prefix;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(end_table, 0, sizeof(slim_byte)*256);
#endif

	TPageOutlineTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	depth = 0;
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		depth += TPageOutlineTraverse_Next(&trav, self, &pix, &dir);
		end = TPageOutline_NextItem(self, pix) == slim_pix_nil;
		outline_item = (TOutlineItem *)TPageOutline_LockItem(self, pix);
		id = outline_item->uObject.fType->fID;
		if (dir == SLIM_UP) {
			TPageOutline_UnlockItem(self, pix);
			if (id == SLIM_OUTLINE_TYPEID_ROOT && pix != TPageOutline_Root(self))
				depth++;
			continue;
		}
		if (id == SLIM_OUTLINE_TYPEID_ROOT) {
			if (pix == TPageOutline_Root(self)) {
				dump_edge(end_table, end, depth, in_write_proc, in_aux);
				(*in_write_proc)(in_aux, "*Root %x\n", pix);
				end = TPageOutline_FirstChild(self, pix) == slim_pix_nil;
				depth++;
				dump_edge(end_table, end, depth, in_write_proc, in_aux);
				(*in_write_proc)(in_aux, "*DocType %s\n", self->fDocTypeName ? TFixedString_Lock(self->fDocTypeName) : SLIM_T("(none)"));
				if (self->fDocTypeName != slim_nil)
					TFixedString_Unlock(self->fDocTypeName);
				depth++;
				dump_edge(end_table, slim_false, depth, in_write_proc, in_aux);
				(*in_write_proc)(in_aux, "public ID: %s\n", self->fDocTypePublicID ?
							  TFixedString_Locate(self->fDocTypePublicID) : SLIM_T("(none)"));
				if (self->fDocTypePublicID)
					TFixedString_Unlocate(self->fDocTypePublicID);
				dump_edge(end_table, slim_false, depth, in_write_proc, in_aux);
				(*in_write_proc)(in_aux, "system ID: %s\n", self->fDocTypeSystemID ?
							  TFixedString_Locate(self->fDocTypeSystemID) : SLIM_T("(none)"));
				if (self->fDocTypeSystemID)
					TFixedString_Unlocate(self->fDocTypeSystemID);
				dump_edge(end_table, slim_true, depth, in_write_proc, in_aux);
				(*in_write_proc)(in_aux, "language: %s\n", self->fLanguage ?
							  TFixedString_Locate(self->fLanguage) : SLIM_T("(none)"));
				if (self->fLanguage)
					TFixedString_Unlocate(self->fLanguage);
				depth -= 2;
			} else {
				/* do not add */
				depth--;
			}
		} else if (id == SLIM_OUTLINE_TYPEID_TEXT) {
			s = TPageOutline_LockContentString(self, outline_item->uText.fOffset);
			dump_edge(end_table, end, depth, in_write_proc, in_aux);
			(*in_write_proc)(in_aux, "Text: (%x) var %x, off %d, ", pix, outline_item->uText.fType->fVariantFlag, outline_item->uText.fInputOffset);
			dump_text(s, outline_item->uText.fLength, in_write_proc, in_aux);
			(*in_write_proc)(in_aux, "\n");
			TPageOutline_UnlockContentString(self);
		} else if (id == SLIM_OUTLINE_TYPEID_COMMENT) {
			s = TPageOutline_LocateContentString(self, outline_item->uComment.fOffset);
			dump_edge(end_table, end, depth, in_write_proc, in_aux);
			(*in_write_proc)(in_aux, "Comment: (%x) off %d, ", pix, outline_item->uComment.fInputOffset);
			dump_text(s, outline_item->uComment.fLength, in_write_proc, in_aux);
			(*in_write_proc)(in_aux, "\n");
			TPageOutline_UnlocateContentString(self);
		} else if (id == SLIM_OUTLINE_TYPEID_CDATASECTION) {
			s = TPageOutline_LocateContentString(self, outline_item->uCDATASection.fOffset);
			dump_edge(end_table, end, depth, in_write_proc, in_aux);
			(*in_write_proc)(in_aux, "CDATASection: (%x) off %d, ", pix, outline_item->uCDATASection.fInputOffset);
			dump_text(s, outline_item->uCDATASection.fLength, in_write_proc, in_aux);
			(*in_write_proc)(in_aux, "\n");
			TPageOutline_UnlocateContentString(self);
		} else if (id == SLIM_OUTLINE_TYPEID_PI) {
			slim_char *target_s;
			slim_int target_len;
			slim_char *data_s;
			slim_int data_len;
			s = TPageOutline_LocateContentString(self, 0);
			target_s = s + outline_item->uPI.fTarget.off;
			target_len = outline_item->uPI.fTarget.len;
			data_s = s + outline_item->uPI.fData.off;
			data_len = outline_item->uPI.fData.len;
			dump_edge(end_table, end, depth, in_write_proc, in_aux);
			(*in_write_proc)(in_aux, "PI: (%x) off %d, target:", pix, outline_item->uPI.fInputOffset);
			dump_text(target_s, target_len, in_write_proc, in_aux);
			(*in_write_proc)(in_aux, " data:");
			dump_text(data_s, data_len, in_write_proc, in_aux);
			(*in_write_proc)(in_aux, " type:%d auxdata:%x\n", outline_item->uPI.fTargetType, outline_item->uPI.fAuxData);
			TPageOutline_UnlocateContentString(self);
		} else if (TOutlineItem_IsElement(outline_item)) {
			/* dump element */
			dump_edge(end_table, end, depth, in_write_proc, in_aux);
			if (TOutlineNameID_xxMLID(&outline_item->uElement.fNameID) == SLIM_xxML_HTML) {
				THTMLBox_Element *element;
				THTMLElementInfo *info = TOutlineItem_GetHTMLElementInfoX(outline_item, &ss);
				element = (THTMLBox_Element*)outline_item;
				if ((info == SLIM_TOKEN_HTEL_input) || (info == SLIM_TOKEN_HTEL_select) || (info == SLIM_TOKEN_HTEL_option)) {
					(*in_write_proc)(in_aux, "*%s (%x) var %x, off %d, attr %x, css %x, editor %x, input %x",
						ss.s, pix, element->fBase.fType->fVariantFlag, element->fBase.fInputOffset,
						element->fBase.fAttrPix, element->fStyle, element->fBase.fEditorElement,
						((THTMLBox_InputElement*)element)->fPageInput);
				} else if (info == SLIM_TOKEN_HTEL_form) {
					(*in_write_proc)(in_aux, "*%s (%x) var %x, off %d, attr %x, css %x, editor %x, form %x",
						ss.s, pix, element->fBase.fType->fVariantFlag, element->fBase.fInputOffset,
						element->fBase.fAttrPix, element->fStyle, element->fBase.fEditorElement,
						((THTMLBox_FormElement*)element)->fPageForm);
				} else {
					(*in_write_proc)(in_aux, "*%s (%x) var %x, off %d, attr %x, css %x, editor %x",
						ss.s, pix, element->fBase.fType->fVariantFlag, element->fBase.fInputOffset,
						element->fBase.fAttrPix, element->fStyle, element->fBase.fEditorElement);
				}
				attr_pix = element->fBase.fAttrPix;
			}
#ifdef SLIM_CONFIG_USE_FEED
			else if(TOutlineItem_IsMetaElement(outline_item)){
				TOutlineItem_Element *element;
				slim_int len;
				TxxMLElementInfo *info = TOutlineItem_GetMetaElementInfoX(outline_item, &ss);
				element = (TOutlineItem_Element *)outline_item;
				switch (info->fBase.fID) {
				case SLIM_TKID_METAEL_ITEM:
					(*in_write_proc)(in_aux, "*META:%s (%x) var %x, off %d, editor %x, flag %08x, parent item %x",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset, element->fEditorElement,
						((TMetaBox_ItemElement *)element)->fFlag,
						((TMetaBox_ItemElement *)element)->fParentItemPix);
					break;
				case SLIM_TKID_METAEL_TEXT:
					len = TPageOutline_GetDataPoolItemSize(self, ((TMetaBox_TextElement *)element)->fStringPix);
					s = TPageOutline_LockDataPoolItem(self, ((TMetaBox_TextElement *)element)->fStringPix);
					(*in_write_proc)(in_aux, "*META:%s (%x) var %x, off %d, flag %08x, type %d, string: %s",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset,
						((TMetaBox_TextElement *)element)->fFlag, ((TMetaBox_TextElement *)element)->fType,
						(len > 0) ? s : SLIM_T("(nil)"));
					TPageOutline_UnlockDataPoolItem(self, ((TMetaBox_TextElement *)element)->fStringPix);
					break;
				case SLIM_TKID_METAEL_LINK:
					len = TPageOutline_GetDataPoolItemSize(self, ((TMetaBox_LinkElement *)element)->fURLStringPix);
					s = TPageOutline_LockDataPoolItem(self, ((TMetaBox_LinkElement *)element)->fURLStringPix);
					(*in_write_proc)(in_aux, "*META:%s (%x) var %x, off %d, flag %08x, type %d, media %08x, url: %s",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset,
						((TMetaBox_LinkElement *)element)->fFlag,
						((TMetaBox_LinkElement *)element)->fType,
						((TMetaBox_LinkElement *)element)->fMedia,
						(len > 0) ? s : SLIM_T("(nil)"));
					TPageOutline_UnlockDataPoolItem(self, ((TMetaBox_LinkElement *)element)->fURLStringPix);
					break;
				case SLIM_TKID_METAEL_DATE:
					len = TPageOutline_GetDataPoolItemSize(self, ((TMetaBox_DateElement *)element)->fStringPix);
					s = TPageOutline_LockDataPoolItem(self, ((TMetaBox_DateElement *)element)->fStringPix);
					(*in_write_proc)(in_aux, "*META:%s (%x) var %x, off %d, flag %08x, type %d, string: %s",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset,
						((TMetaBox_DateElement *)element)->fFlag, ((TMetaBox_DateElement *)element)->fType,
						(len > 0) ? s : SLIM_T("(nil)"));
					TPageOutline_UnlockDataPoolItem(self, ((TMetaBox_DateElement *)element)->fStringPix);
					break;
				case SLIM_TKID_METAEL_INTEGER:
					(*in_write_proc)(in_aux, "*META:%s (%x) var %x, off %d, flag %08x, type %d, value %d",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset,
						((TMetaBox_IntegerElement *)element)->fFlag, ((TMetaBox_IntegerElement *)element)->fType,
						((TMetaBox_IntegerElement *)element)->fInteger);
					break;
				case SLIM_TKID_METAEL_HEADER:
				case SLIM_TKID_METAEL_BODY:
				case SLIM_TKID_METAEL_FOOTER:
				case SLIM_TKID_METAEL_BLOCK:
					(*in_write_proc)(in_aux, "*META:%s (%x) var %x, off %d, editor %x, flag %08x",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset, element->fEditorElement,
						((TMetaBox_Block *)element)->fFlag);
					break;
				case SLIM_TKID_METAEL_ANCHOR:
					len = TPageOutline_GetDataPoolItemSize(self, ((TMetaBox_Anchor *)element)->fURLStringPix);
					s = TPageOutline_LockDataPoolItem(self, ((TMetaBox_Anchor *)element)->fURLStringPix);
					(*in_write_proc)(in_aux, "*META:%s (%x) var %x, off %d, editor %x, flag %08x, url: %s",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset, element->fEditorElement,
						((TMetaBox_Anchor *)element)->fFlag,
						(len > 0) ? s : SLIM_T("(nil)"));
					TPageOutline_UnlockDataPoolItem(self, ((TMetaBox_Anchor *)element)->fURLStringPix);
					break;
				case SLIM_TKID_METAEL_IFRAME:
					(*in_write_proc)(in_aux, "*META:%s (%x) var %x, off %d, editor %x, flag %08x, page frame: %08x",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset, element->fEditorElement,
						((TMetaBox_IFrame *)element)->fFlag, ((TMetaBox_IFrame *)element)->fPageFrame);
					break;
				case SLIM_TKID_METAEL_CATEGORY:
				case SLIM_TKID_METAEL_PERSON:
				default:
					(*in_write_proc)(in_aux, "*META:%s (%x) var %x, off %d, editor %x",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset, element->fEditorElement);
					break;
				}
				attr_pix = element->fAttrPix;                          
			}
#endif
#ifdef SLIM_CONFIG_USE_RDF
			else if(TOutlineItem_IsRDFElement(outline_item)){
				TOutlineItem_Element *element;
				/* TRDFElementInfo *info = */TOutlineItem_GetRDFElementInfoX(outline_item, &ss);
				element = (TOutlineItem_Element *)outline_item;
				(*in_write_proc)(in_aux, "*rdf:%s (%x) var %x, off %d, attr %x, editor %x",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset, element->fAttrPix, element->fEditorElement);
				attr_pix = element->fAttrPix;                          
			}
#endif
#ifdef SLIM_CONFIG_USE_RSS
			else if(TOutlineItem_IsRSSElement(outline_item)){
				TOutlineItem_Element *element;
				/* TRSSElementInfo *info = */TOutlineItem_GetRSSElementInfoX(outline_item, &ss);
				element = (TOutlineItem_Element *)outline_item;
				(*in_write_proc)(in_aux, "*rss:%s (%x) var %x, off %d, attr %x, editor %x",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset, element->fAttrPix, element->fEditorElement);
				attr_pix = element->fAttrPix;                          
			}
			else if(TOutlineItem_IsDCElement(outline_item)){
				TOutlineItem_Element *element;
				/* TDCElementInfo *info = */TOutlineItem_GetDCElementInfoX(outline_item, &ss);
				element = (TOutlineItem_Element *)outline_item;
				(*in_write_proc)(in_aux, "*dc:%s (%x) var %x, off %d, attr %x, editor %x",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset, element->fAttrPix, element->fEditorElement);
				attr_pix = element->fAttrPix;                          
			}
			else if(TOutlineItem_IsSynElement(outline_item)){
				TOutlineItem_Element *element;
				/* TSynElementInfo *info = */TOutlineItem_GetSynElementInfoX(outline_item, &ss);
				element = (TOutlineItem_Element *)outline_item;
				(*in_write_proc)(in_aux, "*syn:%s (%x) var %x, off %d, attr %x, editor %x",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset, element->fAttrPix, element->fEditorElement);
				attr_pix = element->fAttrPix;                          
			}
			else if(TOutlineItem_IsContElement(outline_item)){
				TOutlineItem_Element *element;
				/* TContElementInfo *info = */TOutlineItem_GetContElementInfoX(outline_item, &ss);
				element = (TOutlineItem_Element *)outline_item;
				(*in_write_proc)(in_aux, "*content:%s (%x) var %x, off %d, attr %x, editor %x",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset, element->fAttrPix, element->fEditorElement);
				attr_pix = element->fAttrPix;                          
			}
#endif
#ifdef SLIM_CONFIG_USE_ATOM
			else if(TOutlineItem_IsAtomElement(outline_item)){
				TOutlineItem_Element *element;
				/* TAtomElementInfo *info = */TOutlineItem_GetAtomElementInfoX(outline_item, &ss);
				element = (TOutlineItem_Element *)outline_item;
				(*in_write_proc)(in_aux, "*atom:%s (%x) var %x, off %d, attr %x, editor %x",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset, element->fAttrPix, element->fEditorElement);
				attr_pix = element->fAttrPix;                          
			}
#endif
#ifdef SLIM_CONFIG_USE_WML
			else if(TOutlineItem_IsWMLElement(outline_item)){
			  	TWMLBoxItem_Element *element;
				TWMLElementInfo *info = TOutlineItem_GetWMLElementInfoX(outline_item, &ss);				
				element = (TWMLBoxItem_Element*)outline_item;
				if ((info == SLIM_TOKEN_WMLEL_input) ||
				    (info == SLIM_TOKEN_WMLEL_select) ||
				    (info == SLIM_TOKEN_WMLEL_option))
					(*in_write_proc)(in_aux, "*%s (%x) var %x, off %d, attr %x, editor %x, input %x",
					     ss.s, pix, element->fBase.fType->fVariantFlag, element->fBase.fInputOffset,
					     element->fBase.fAttrPix, element->fBase.fEditorElement, element->fDepotPix);
				else
					(*in_write_proc)(in_aux, "*%s (%x) var %x, off %d, attr %x, editor %x",
					     ss.s, pix, element->fBase.fType->fVariantFlag, element->fBase.fInputOffset,
					     element->fBase.fAttrPix, element->fBase.fEditorElement);

				attr_pix= element->fBase.fAttrPix;
			}
#endif
#ifdef SLIM_CONFIG_USE_SMIL
			else if(TOutlineItem_IsSMILElement(outline_item)){
				TSMILBox_Element *element;
				/* TSMILElementInfo *info = */TOutlineItem_GetSMILElementInfoX(outline_item, &ss);
				element = (TSMILBox_Element*)outline_item;
				(*in_write_proc)(in_aux, "*%s (%x) var %x, off %d, attr %x, editor %x, begin %d, dur %d",
						ss.s, pix, element->fBase.fType->fVariantFlag, element->fBase.fInputOffset,
						element->fBase.fAttrPix, element->fBase.fEditorElement,
						element->fStaticBegin, element->fStaticDur);
				attr_pix = element->fBase.fAttrPix;                          
			}
#endif /* SLIM_CONFIG_USE_SMIL */
			else {
				TOutlineItem_Element *element = &outline_item->uElement;
				if (TOutlineNameID_Lock(&element->fNameID, slim_true, &ss)) {
					(*in_write_proc)(in_aux, "*%s (%x) var %x, off %d, attr %x, editor %x",
						ss.s, pix, element->fType->fVariantFlag, element->fInputOffset,
						element->fAttrPix, element->fEditorElement);
					TOutlineNameID_Unlock(&element->fNameID, slim_true);
				} else {
					(*in_write_proc)(in_aux, "*%s (%x) var %x, off %d, attr %x, editor %x",
						SLIM_T(">UNKNOWN<"), pix, element->fType->fVariantFlag, element->fInputOffset,
						element->fAttrPix, element->fEditorElement);
				}
				attr_pix = element->fAttrPix;                          
			}
			TPageOutline_ElementURIAndPrefix(self, pix, &uri, &prefix);
			if (uri) {
				(*in_write_proc)(in_aux, ", uri = %s", TFixedString_Lock(uri));
				TFixedString_Unlock(uri);
			}
			if (prefix) {
				(*in_write_proc)(in_aux, ", prefix = %s", TFixedString_Lock(prefix));
				TFixedString_Unlock(prefix);
			}
			(*in_write_proc)(in_aux, "\n");
			if (attr_pix) {
				TOutlineAttributesReader reader;
				TOutlineNameID *name_id;
				slim_int len, ml, flag;
				slim_char *val;
				depth++;
				end = TPageOutline_FirstChild(self, pix) == slim_pix_nil;
				dump_edge(end_table, end, depth, in_write_proc, in_aux);
				flag = TPageOutline_AttrsFlag(self, attr_pix);
				if (flag != SLIM_FLAG_NONE) {
					(*in_write_proc)(in_aux, "attr [");
					if (flag & SLIM_MLAT_FLAG_ID) {
						(*in_write_proc)(in_aux, "I");
					}
					if (flag & SLIM_MLAT_FLAG_NAME) {
						(*in_write_proc)(in_aux, "N");
					}
					if (flag & SLIM_MLAT_FLAG_CLASS) {
						(*in_write_proc)(in_aux, "C");
						if (flag & SLIM_MLAT_FLAG_MULTICLASS) {
							(*in_write_proc)(in_aux, "C");
						}
					}
					if (flag & SLIM_MLAT_FLAG_STYLE) {
						(*in_write_proc)(in_aux, "S");
					}
					if (flag & SLIM_MLAT_FLAG_LANG) {
						(*in_write_proc)(in_aux, "L");
					}
					if (flag & SLIM_MLAT_FLAG_TITLE) {
						(*in_write_proc)(in_aux, "T");
					}
					if (flag & SLIM_MLAT_FLAG_BASE) {
						(*in_write_proc)(in_aux, "B");
					}
					(*in_write_proc)(in_aux, "]\n");
				} else {
					(*in_write_proc)(in_aux, "attr\n");
				}
				depth++;
				TOutlineAttributesReader_Start(&reader, self, attr_pix);
				while (TOutlineAttributesReader_Next(&reader, &name_id, &val, &len)) {
					slim_split_ss ss;
					slim_char *mlstr;
					if (TOutlineNameID_Lock(name_id, slim_false, &ss)) {
						ml = TOutlineNameID_xxMLID(name_id);
						switch (ml) {
						case SLIM_xxML_XHTML:
							mlstr = SLIM_T("XHTML:"); break;
						case SLIM_xxML_XML_SPECIAL_ATTRS:
							mlstr = SLIM_T("XML:"); break;
						case SLIM_xxML_XMLNS:
							mlstr = SLIM_T("XMLNS:"); break;
						case SLIM_xxML_RSS:
							mlstr = SLIM_T("RSS:"); break;
						case SLIM_xxML_RDF:
							mlstr = SLIM_T("RDF:"); break;
						case SLIM_xxML_DUBLIN_CORE:
							mlstr = SLIM_T("DC:"); break;
						case SLIM_xxML_SYNDICATION:
							mlstr = SLIM_T("SYN:"); break;
						case SLIM_xxML_CONTENT:
							mlstr = SLIM_T("CONT:"); break;
						case SLIM_xxML_ATOM:
							mlstr = SLIM_T("ATOM:"); break;
						case SLIM_xxML_WML:
							mlstr = SLIM_T("WML:"); break;
						case SLIM_xxML_SMIL:
							mlstr = SLIM_T("SMIL:"); break;
						case SLIM_xxML_SVG:
							mlstr = SLIM_T("SVG:"); break;
						case SLIM_xxML_VXML:
							mlstr = SLIM_T("VXML:"); break;
						case SLIM_xxML_XML_EVENTS:
							mlstr = SLIM_T("XML-EVENTS:"); break;
						case SLIM_xxML_XHTML_VOICE:
							mlstr = SLIM_T("XHTML+VOICE:"); break;
						default:
							mlstr = SLIM_T(""); break;
						}
						end = reader.fEndItemPix == reader.fCurrentItemPix; /* ugh! */
						dump_edge(end_table, end, depth, in_write_proc, in_aux);
						(*in_write_proc)(in_aux, "%s%.*s = \"", mlstr, ss.len, ss.s);
						dump_text(val, len, in_write_proc, in_aux);
						(*in_write_proc)(in_aux, "\"");
						TOutlineNameID_Unlock(name_id, slim_false);

						TOutlineAttributesReader_CurrentURIAndPrefix(&reader, &uri, &prefix);
						if (uri != slim_nil) {
							(*in_write_proc)(in_aux, ", uri = %s", TFixedString_Lock(uri));
							TFixedString_Unlock(uri);
						}
						if (prefix != slim_nil) {
							(*in_write_proc)(in_aux, ", prefix = %s", TFixedString_Lock(prefix));
							TFixedString_Unlock(prefix);
						}
						(*in_write_proc)(in_aux, "\n");
					}
				}
				TOutlineAttributesReader_End(&reader);
				depth -= 2;
			}
		}
		TPageOutline_UnlockItem(self, pix);
	}
}

static void
dump_grouped_elem_x(TPageOutline *self, slim_pix in_cs_list_pix, PageOutline_DebugDumpTreeProc in_write_proc, slim_opaque in_aux, slim_int in_depth, slim_byte *in_end_table)
{
	TOutlineGroupedElemInfo *info;
	slim_pix info_pix, next_pix;

	info_pix = TPageOutline_FirstChild(self, in_cs_list_pix);
	while (info_pix != slim_pix_nil) {
		next_pix = TPageOutline_NextItem(self, info_pix);
		info = (TOutlineGroupedElemInfo *)TPageOutline_LocateItem(self, info_pix);
		/* state = TVIF_TEXT; */
		dump_edge(in_end_table, next_pix == slim_nil, in_depth, in_write_proc, in_aux);
		(*in_write_proc)(in_aux, "src %x, flag %x, elem %x (gen:%d), attr (%x:%d)\n", 
			info->fSrc, info->fFlag, info->fElemPix, info->fGeneration, info->fAttrPix, info->fAttrIdx);
		TPageOutline_UnlocateItem(self, info_pix);

		info_pix = next_pix;
	}
}

static void
dump_grouped_elem_listitem(TOutlineGroupedElemList *list, PageOutline_DebugDumpTreeProc in_write_proc, slim_opaque in_aux, slim_int in_depth, slim_byte *in_end_table, slim_bool in_end)
{
	slim_char *s;
	slim_int len;
	
	dump_edge(in_end_table, in_end, in_depth, in_write_proc, in_aux);
	(*in_write_proc)(in_aux, "*");
	s = TFixedString_Locate(list->fValue);
	len = TFixedString_Length(list->fValue);
	dump_text(s, len, in_write_proc, in_aux);
	TFixedString_Unlocate(list->fValue);
	(*in_write_proc)(in_aux, " (%d)\n", list->fNumOfInfo);
}

static void
dump_grouped_elem_list(TPageOutline *self, slim_pix in_list_pix, PageOutline_DebugDumpTreeProc in_write_proc, slim_opaque in_aux, slim_int in_depth, slim_byte *in_end_table, slim_bool in_end)
{
	TOutlineGroupedElemList *list;
	slim_pix list_item_pix, next_pix;
	slim_int depth = in_depth;

	list = (TOutlineGroupedElemList *)TPageOutline_LocateItem(self, in_list_pix);
	dump_grouped_elem_listitem(list, in_write_proc, in_aux, depth, in_end_table, in_end);
	TPageOutline_UnlocateItem(self, in_list_pix);

	++depth;
	list_item_pix = TPageOutline_FirstChild(self, in_list_pix);
	while (list_item_pix != slim_pix_nil) {
		next_pix = TPageOutline_NextItem(self, list_item_pix);
		list = (TOutlineGroupedElemList *)TPageOutline_LocateItem(self, list_item_pix);
		dump_grouped_elem_listitem(list, in_write_proc, in_aux, depth, in_end_table, next_pix == slim_pix_nil);
		TPageOutline_UnlocateItem(self, list_item_pix);

		dump_grouped_elem_x(self, list_item_pix, in_write_proc, in_aux, depth + 1, in_end_table);
		list_item_pix = next_pix;
	}
}

void
TPageOutline_DebugDumpGroupedElementTree(TPageOutline *self, PageOutline_DebugDumpTreeProc in_write_proc, slim_opaque in_aux)
{
	slim_int depth;
	slim_byte end_table[256];
	slim_pix list_pix, next_pix;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(end_table, 0, sizeof(slim_byte)*256);
#endif

	depth = 0;
	(*in_write_proc)(in_aux, "*[GroupedElem]\n");
	++depth;

	if (self->fNamedElementTree != slim_pix_nil) {
		dump_edge(end_table, self->fClassedElementTree == slim_pix_nil, depth, in_write_proc, in_aux);
		(*in_write_proc)(in_aux, "*[NamedElem]\n");

		list_pix = TPageOutline_FirstChild(self, self->fNamedElementTree);
		while (list_pix != slim_pix_nil) {
			next_pix = TPageOutline_NextItem(self, list_pix);
			dump_grouped_elem_list(self, list_pix, in_write_proc, in_aux, depth + 1, end_table, next_pix == slim_pix_nil);
			list_pix = next_pix;
		}
	}
	if (self->fClassedElementTree != slim_pix_nil) {
		dump_edge(end_table, slim_true, depth, in_write_proc, in_aux);
		(*in_write_proc)(in_aux, "*[ClassedElem]\n");

		list_pix = TPageOutline_FirstChild(self, self->fClassedElementTree);
		while (list_pix != slim_pix_nil) {
			next_pix = TPageOutline_NextItem(self, list_pix);
			dump_grouped_elem_list(self, list_pix, in_write_proc, in_aux, depth + 1, end_table, next_pix == slim_pix_nil);
			list_pix = next_pix;
		}
	}
}

#endif /* SLIM_CONFIG_OUTLINE_DEBUG_DUMPTREE */
