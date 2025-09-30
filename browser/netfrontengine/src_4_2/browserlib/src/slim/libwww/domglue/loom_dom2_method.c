/*
	loom_dom2_method.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

/**
 * TCSSPropInfo_id => TDOM2AttrInfo_id.
 * see IdConvTable_ToCsspId()@loom_dom2_attr.c
 */

static slim_int
IdConvTable_ToDOM2AttrId(TCSSPropInfo *in_tokenInfo)
{
	slim_int id;

	switch(in_tokenInfo->fBase.fID) {
	case SLIM_TKID_CSSP_background:					id = SLIM_TKID_DOM2A_background; break;
	case SLIM_TKID_CSSP_background_attachment:		id = SLIM_TKID_DOM2A_backgroundAttachment; break;
	case SLIM_TKID_CSSP_background_color:			id = SLIM_TKID_DOM2A_backgroundColor; break;
	case SLIM_TKID_CSSP_background_image:			id = SLIM_TKID_DOM2A_backgroundImage; break;
	case SLIM_TKID_CSSP_background_position:		id = SLIM_TKID_DOM2A_backgroundPosition; break;
	case SLIM_TKID_CSSP_background_repeat:			id = SLIM_TKID_DOM2A_backgroundRepeat; break;
	case SLIM_TKID_CSSP_border:						id = SLIM_TKID_DOM2A_border; break;
	case SLIM_TKID_CSSP_border_bottom:				id = SLIM_TKID_DOM2A_borderBottom; break;
	case SLIM_TKID_CSSP_border_bottom_width:		id = SLIM_TKID_DOM2A_borderBottomWidth; break;
	case SLIM_TKID_CSSP_border_color:				id = SLIM_TKID_DOM2A_borderColor; break;
	case SLIM_TKID_CSSP_border_left:				id = SLIM_TKID_DOM2A_borderLeft; break;
	case SLIM_TKID_CSSP_border_left_width:			id = SLIM_TKID_DOM2A_borderLeftWidth; break;
	case SLIM_TKID_CSSP_border_right:				id = SLIM_TKID_DOM2A_borderRight; break;
	case SLIM_TKID_CSSP_border_right_width:			id = SLIM_TKID_DOM2A_borderRightWidth; break;
	case SLIM_TKID_CSSP_border_style:				id = SLIM_TKID_DOM2A_borderStyle; break;
	case SLIM_TKID_CSSP_border_top:					id = SLIM_TKID_DOM2A_borderTop; break;
	case SLIM_TKID_CSSP_border_top_width:			id = SLIM_TKID_DOM2A_borderTopWidth; break;
	case SLIM_TKID_CSSP_border_width:				id = SLIM_TKID_DOM2A_borderWidth; break;
	case SLIM_TKID_CSSP_color:						id = SLIM_TKID_DOM2A_color; break;
	case SLIM_TKID_CSSP_font:						id = SLIM_TKID_DOM2A_font; break;
	case SLIM_TKID_CSSP_font_family:				id = SLIM_TKID_DOM2A_fontFamily; break;
	case SLIM_TKID_CSSP_font_size:					id = SLIM_TKID_DOM2A_fontSize; break;
	case SLIM_TKID_CSSP_font_style:					id = SLIM_TKID_DOM2A_fontStyle; break;
	case SLIM_TKID_CSSP_font_variant:				id = SLIM_TKID_DOM2A_fontVariant; break;
	case SLIM_TKID_CSSP_font_weight:				id = SLIM_TKID_DOM2A_fontWeight; break;
	case SLIM_TKID_CSSP_height:						id = SLIM_TKID_DOM2A_height; break;
	case SLIM_TKID_CSSP_list_style:					id = SLIM_TKID_DOM2A_listStyle; break;
	case SLIM_TKID_CSSP_list_style_image:			id = SLIM_TKID_DOM2A_listStyleImage; break;
	case SLIM_TKID_CSSP_list_style_position:		id = SLIM_TKID_DOM2A_listStylePosition; break;
	case SLIM_TKID_CSSP_list_style_type:			id = SLIM_TKID_DOM2A_listStyleType; break;
	case SLIM_TKID_CSSP_margin:						id = SLIM_TKID_DOM2A_margin; break;
	case SLIM_TKID_CSSP_margin_bottom:				id = SLIM_TKID_DOM2A_marginBottom; break;
	case SLIM_TKID_CSSP_margin_left:				id = SLIM_TKID_DOM2A_marginLeft; break;
	case SLIM_TKID_CSSP_margin_right:				id = SLIM_TKID_DOM2A_marginRight; break;
	case SLIM_TKID_CSSP_margin_top:					id = SLIM_TKID_DOM2A_marginTop; break;
	case SLIM_TKID_CSSP_padding:					id = SLIM_TKID_DOM2A_padding; break;
	case SLIM_TKID_CSSP_padding_bottom:				id = SLIM_TKID_DOM2A_paddingBottom; break;
	case SLIM_TKID_CSSP_padding_left:				id = SLIM_TKID_DOM2A_paddingLeft; break;
	case SLIM_TKID_CSSP_padding_right:				id = SLIM_TKID_DOM2A_paddingRight; break;
	case SLIM_TKID_CSSP_padding_top:				id = SLIM_TKID_DOM2A_paddingTop; break;
	case SLIM_TKID_CSSP_text_align:					id = SLIM_TKID_DOM2A_textAlign; break;
	case SLIM_TKID_CSSP_text_decoration:			id = SLIM_TKID_DOM2A_textDecoration; break;
	case SLIM_TKID_CSSP_text_indent:				id = SLIM_TKID_DOM2A_textIndent; break;
	case SLIM_TKID_CSSP_text_transform:				id = SLIM_TKID_DOM2A_textTransform; break;
	case SLIM_TKID_CSSP_vertical_align:				id = SLIM_TKID_DOM2A_verticalAlign; break;
	case SLIM_TKID_CSSP_white_space:				id = SLIM_TKID_DOM2A_whiteSpace; break;
	case SLIM_TKID_CSSP_width:						id = SLIM_TKID_DOM2A_width; break;
	case SLIM_TKID_CSSP_display:					id = SLIM_TKID_DOM2A_display; break;
	case SLIM_TKID_CSSP_clear:						id = SLIM_TKID_DOM2A_clear; break;
	case SLIM_TKID_CSSP_float:						id = SLIM_TKID_DOM2A_cssFloat; break;
	case SLIM_TKID_CSSP_letter_spacing:				id = SLIM_TKID_DOM2A_letterSpacing; break;
	case SLIM_TKID_CSSP_line_height:				id = SLIM_TKID_DOM2A_lineHeight; break;
	case SLIM_TKID_CSSP_word_spacing:				id = SLIM_TKID_DOM2A_wordSpacing; break;
	case SLIM_TKID_CSSP_border_bottom_color:		id = SLIM_TKID_DOM2A_borderBottomColor; break;
	case SLIM_TKID_CSSP_border_bottom_style:		id = SLIM_TKID_DOM2A_borderBottomStyle; break;
	case SLIM_TKID_CSSP_border_left_color:			id = SLIM_TKID_DOM2A_borderLeftColor; break;
	case SLIM_TKID_CSSP_border_left_style:			id = SLIM_TKID_DOM2A_borderLeftStyle; break;
	case SLIM_TKID_CSSP_border_right_color:			id = SLIM_TKID_DOM2A_borderRightColor; break;
	case SLIM_TKID_CSSP_border_right_style:			id = SLIM_TKID_DOM2A_borderRightStyle; break;
	case SLIM_TKID_CSSP_border_top_color:			id = SLIM_TKID_DOM2A_borderTopColor; break;
	case SLIM_TKID_CSSP_border_top_style:			id = SLIM_TKID_DOM2A_borderTopStyle; break;
	case SLIM_TKID_CSSP_font_size_adjust:			id = SLIM_TKID_DOM2A_fontSizeAdjust; break;
	case SLIM_TKID_CSSP_font_stretch:				id = SLIM_TKID_DOM2A_fontStretch; break;
#ifdef SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
	case SLIM_TKID_CSSP_bottom:						id = SLIM_TKID_DOM2A_bottom; break;
	case SLIM_TKID_CSSP_clip:						id = SLIM_TKID_DOM2A_clip; break;
	case SLIM_TKID_CSSP_left:						id = SLIM_TKID_DOM2A_left; break;
	case SLIM_TKID_CSSP_overflow:					id = SLIM_TKID_DOM2A_overflow; break;
	case SLIM_TKID_CSSP_position:					id = SLIM_TKID_DOM2A_position; break;
	case SLIM_TKID_CSSP_right:						id = SLIM_TKID_DOM2A_right; break;
	case SLIM_TKID_CSSP_top:						id = SLIM_TKID_DOM2A_top; break;
	case SLIM_TKID_CSSP_visibility:					id = SLIM_TKID_DOM2A_visibility; break;
	case SLIM_TKID_CSSP_z_index:					id = SLIM_TKID_DOM2A_zIndex; break;
#endif /* SLIM_CONFIG_CSS_LEVEL_1_POSITIONING */
#ifdef SLIM_CONFIG_CSS_LEVEL_2
	case SLIM_TKID_CSSP_border_collapse:			id = SLIM_TKID_DOM2A_borderCollapse; break;
	case SLIM_TKID_CSSP_border_spacing:				id = SLIM_TKID_DOM2A_borderSpacing; break;
	case SLIM_TKID_CSSP_caption_side:				id = SLIM_TKID_DOM2A_captionSide; break;
	case SLIM_TKID_CSSP_direction:					id = SLIM_TKID_DOM2A_direction; break;
	case SLIM_TKID_CSSP_empty_cells:				id = SLIM_TKID_DOM2A_emptyCells; break;
	case SLIM_TKID_CSSP_marker_offset:				id = SLIM_TKID_DOM2A_markerOffset; break;
	case SLIM_TKID_CSSP_max_height:					id = SLIM_TKID_DOM2A_maxHeight; break;
	case SLIM_TKID_CSSP_max_width:					id = SLIM_TKID_DOM2A_maxWidth; break;
	case SLIM_TKID_CSSP_min_height:					id = SLIM_TKID_DOM2A_minHeight; break;
	case SLIM_TKID_CSSP_min_width:					id = SLIM_TKID_DOM2A_minWidth; break;
	case SLIM_TKID_CSSP_quotes:						id = SLIM_TKID_DOM2A_quotes; break;
	case SLIM_TKID_CSSP_table_layout:				id = SLIM_TKID_DOM2A_tableLayout; break;
	case SLIM_TKID_CSSP_text_shadow:				id = SLIM_TKID_DOM2A_textShadow; break;
	case SLIM_TKID_CSSP_unicode_bidi:				id = SLIM_TKID_DOM2A_unicodeBidi; break;
	case SLIM_TKID_CSSP_cursor:						id = SLIM_TKID_DOM2A_cursor; break;
	case SLIM_TKID_CSSP_outline:					id = SLIM_TKID_DOM2A_outline; break;
	case SLIM_TKID_CSSP_outline_color:				id = SLIM_TKID_DOM2A_outlineColor; break;
	case SLIM_TKID_CSSP_outline_style:				id = SLIM_TKID_DOM2A_outlineStyle; break;
	case SLIM_TKID_CSSP_outline_width:				id = SLIM_TKID_DOM2A_outlineWidth; break;
	case SLIM_TKID_CSSP_marks:						id = SLIM_TKID_DOM2A_marks; break;
	case SLIM_TKID_CSSP_orphans:					id = SLIM_TKID_DOM2A_orphans; break;
	case SLIM_TKID_CSSP_page:						id = SLIM_TKID_DOM2A_page; break;
	case SLIM_TKID_CSSP_page_break_after:			id = SLIM_TKID_DOM2A_pageBreakAfter; break;
	case SLIM_TKID_CSSP_page_break_before:			id = SLIM_TKID_DOM2A_pageBreakBefore; break;
	case SLIM_TKID_CSSP_page_break_inside:			id = SLIM_TKID_DOM2A_pageBreakInside; break;
	case SLIM_TKID_CSSP_size:						id = SLIM_TKID_DOM2A_size; break;
	case SLIM_TKID_CSSP_widows:						id = SLIM_TKID_DOM2A_widows; break;
	case SLIM_TKID_CSSP_content:					id = SLIM_TKID_DOM2A_content; break;
	case SLIM_TKID_CSSP_counter_increment:			id = SLIM_TKID_DOM2A_counterIncrement; break;
	case SLIM_TKID_CSSP_counter_reset:				id = SLIM_TKID_DOM2A_counterReset; break;
#endif /*  SLIM_CONFIG_CSS_LEVEL_2 */
#ifdef SLIM_CONFIG_CSS_LEVEL_3
	case SLIM_TKID_CSSP_overflow_x:					id = SLIM_TKID_DOM2A_overflowX; break;
	case SLIM_TKID_CSSP_overflow_y:					id = SLIM_TKID_DOM2A_overflowY; break;
#endif /*  SLIM_CONFIG_CSS_LEVEL_2 */
#ifdef SLIM_CONFIG_CSS_LEVEL_3_OPACITY
	case SLIM_TKID_CSSP_opacity:					id = SLIM_TKID_DOM2A_opacity; break;
#endif /* SLIM_CONFIG_CSS_LEVEL_3_OPACITY */
	default: id = -3; break;
	}

	return id;
}

void
DOM2_Method_append(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM2_Method_append);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method append()"));
    /*
      MediaList                 retval = void, args = {in DOMString newMedium}, exceptions = {DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM2M_append->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "append()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "append()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM2_Method_delete(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM2_Method_delete);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method delete()"));
    /*
      MediaList                 retval = void, args = {in DOMString oldMedium}, exceptions = {DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM2M_delete->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "delete()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "delete()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM2_Method_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class;
	slim_int iftype, index, err;
	TDOMObj obj;

    SLIM_ENTER(DOM2_Method_item);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method item()"));
    /*
      StyleSheetList            retval = StyleSheet, args = {in unsigned long index}, exceptions = {}
      MediaList                 retval = DOMString, args = {in unsigned long index}, exceptions = {}
    */

	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	if (iftype == SLIM_DOM2_IF_StyleSheetList) {
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		err = DOMUtil_StyleSheetListItem(bind_class, in_engine, in_obj, index, &obj);
		if (err == SLIM_E_OK) {
			TScriptEngine_SetReturn_obj(in_engine, obj);
		} else if (err == SLIM_E_NOTFOUND) {
			TScriptEngine_SetReturn_null(in_engine);
		}
		return;
	}
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "item()");
    TScriptEngine_SetReturn_void(in_engine);
}


static slim_bool
DOM2_ChangeStyle2(TScriptEngine in_engine, TDOMObj in_obj, TNetDoc *in_netdoc,
	slim_pix in_outline_pix, TDOMString in_propname, TDOMString in_value)
{
	TCSSPropInfo *prop;
	slim_int name_len, value_len, err, chset;
	slim_char *name_s, *value_s;
	TBrowserPane *pane;
	TInvokerInfo invoker;
	name_len = TDOMString_Length(in_propname);
	name_s = TDOMString_Lock(in_propname);
	prop = CSSPropInfo_FindSS(name_s, name_len);
	TDOMString_Unlock(in_propname);
	if (prop == slim_nil) {
		SLIM_DP(("DOM2_ChangeStyle2: in_propname is out of bound"));
		return slim_true;
	}
	value_s = TDOMString_Lock(in_value);
	value_len = TDOMString_Length(in_value);
	chset = TPageOutline_ContentStringCharSet(TNetDoc_PageOutline(in_netdoc));
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	pane = TNetDoc_BrowserPane(in_netdoc);
	err = TPageMaker_SetStyleProperty(TBrowserPane_PageMaker(pane), in_outline_pix, prop, value_s, value_len, chset, slim_false, &invoker);
	TDOMString_Unlock(in_value);
	return (err != SLIM_E_NOMEM);
}
void
DOM2_Method_setProperty(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int iftype;
	slim_pix tree_pix;
	TNetDoc *netdoc;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMBindStyleEntry *entry;
	TDOMObj elem_obj;
    SLIM_ENTER(DOM2_Method_setProperty);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setProperty()"));
    /*
      CSS2Properties            retval = void, args = {in DOMString propertyName, in DOMString value, in DOMString priority}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	if (iftype == SLIM_DOM2_IF_CurrentStyle) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		return;
	}
	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = (TDOMBindStyleEntry *) TDOMBind_LocateEntry(bind, entry_pix);
	elem_obj = entry->fNodeObj;
	TDOMBind_UnlocateEntry(bind, entry_pix);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
    if (TDOMArgs_Length(in_argv) >= 2) {
		TDOMString name, value;
		name = TDOMArgs_ToString(in_engine, in_argv, 0);
		if (name == slim_nil) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		value = TDOMArgs_ToString(in_engine, in_argv, 1);
		if (value == slim_nil) {
			TDOMString_Delete(name);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		/* Ugh!: priority is just ignore... */
		if (!DOM2_ChangeStyle2(in_engine, in_obj, netdoc, tree_pix, name, value)) {
			TDOMString_Delete(name);
			TDOMString_Delete(value);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		TDOMString_Delete(name);
		TDOMString_Delete(value);
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setProperty()");
    }
	
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM2_Method_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM2_Method_toString);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method toString()"));
    /*
      CSS2Properties            retval = DOMString, args = {}, exceptions = {}
      CurrentStyle              retval = DOMString, args = {}, exceptions = {}
      StyleSheetList            retval = DOMString, args = {}, exceptions = {}
      StyleSheet                retval = DOMString, args = {}, exceptions = {}
      MediaList                 retval = DOMString, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM2M_toString->fArgs) {
		DOM0_Method_toString(in_engine, in_obj, in_function, in_argv);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "toString()");
    }
	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM2_Method_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM2_Method_valueOf);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method valueOf()"));
    /*
      CSS2Properties            retval = DOMString, args = {}, exceptions = {}
      CurrentStyle              retval = DOMString, args = {}, exceptions = {}
      StyleSheetList            retval = DOMString, args = {}, exceptions = {}
      StyleSheet                retval = DOMString, args = {}, exceptions = {}
      MediaList                 retval = DOMString, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM2M_valueOf->fArgs) {
		DOM0_Method_toString(in_engine, in_obj, in_function, in_argv);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "valueOf()");
    }
	TScriptEngine_SetReturn_void(in_engine);
}

void
DOM2_Method_getPropertyValue(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int iftype, id;
	TDOMBind *bind;
	TDOMValue value;
	TCSSPropInfo *css_info;
	TDOM2AttrInfo *dom2_info;
	TDOMString str;
	slim_char *s;
	slim_bool ok;

	SLIM_ENTER(DOM2_Method_item);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getPropertyValue()"));
    /*
      ComputedStyle             retval = DOMString, args = {in DOMString propertyName}, exceptions = {}
      CSSStyleDeclaration       retval = DOMString, args = {in DOMString propertyName}, exceptions = {}
    */

	if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM2M_getPropertyValue->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getPropertyValue()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	TDOMObj_GetBindAndInterface(engine_class, in_obj, &bind, &iftype);
	if (iftype == SLIM_DOM2_IF_ComputedStyle || /* ugh! Object IF is SLIM_DOM2_IF_ComputedStyle now. */
		iftype == SLIM_DOM2_IF_CSSStyleDeclaration) {
		if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &str)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		s = TDOMString_Lock(str);
		css_info = CSSPropInfo_FindSS(s, TDOMString_Length(str));
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
		if (css_info == slim_nil) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		id = IdConvTable_ToDOM2AttrId(css_info);
		SLIM_ASSERT(id >= 0);
		dom2_info = DOM2AttrInfo_GetItem(id);
		SLIM_ASSERT(dom2_info != slim_nil);
		/* for safety */
		if (dom2_info == slim_nil) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		ok = DOM2_RWAttr_DOMString_style(in_engine, bind, in_obj, iftype, dom2_info, &value, slim_true);
		if (!ok) {
			return; /* would block */
		}
		TScriptEngine_SetReturn_value(in_engine, &value);
		return;
	}
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getPropertyValue()");
	TScriptEngine_SetReturn_void(in_engine);
}

SII_ROM jsbFNativeFunctionProc DOM2__method__append__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM2_Call,
};

SII_ROM jsbFNativeFunctionProc DOM2__method__delete__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM2_Call,
};

SII_ROM jsbFNativeFunctionProc DOM2__method__getPropertyValue__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM2_Call,
};

SII_ROM jsbFNativeFunctionProc DOM2__method__item__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM2_Call,
};

SII_ROM jsbFNativeFunctionProc DOM2__method__toString__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM2_Call,
};
SII_ROM jsbFNativeFunctionProc DOM2__method__setProperty__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM2_Call,
};
SII_ROM jsbFNativeFunctionProc DOM2__method__valueOf__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM2_Call,
};

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */

