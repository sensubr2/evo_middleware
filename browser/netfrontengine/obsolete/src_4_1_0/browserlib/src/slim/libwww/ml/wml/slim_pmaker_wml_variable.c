/*
	slim_pmaker_wml_variable.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_WML

/*****************
 * set variables *
 *****************/

struct BySetvarElement_Arg {
	TWMLPageMaker *fMaker;
	TSpecArray *fInfo;
};

static slim_int
Tree_Foreach_BySetvarElement( slim_pix pix, slim_int in_dir, void *in_item, slim_opaque in_arg )
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	struct BySetvarElement_Arg *arg = (struct BySetvarElement_Arg *)in_arg;
	slim_offlen name,val;
	slim_char *cont_str;

	if( item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT )
		return SLIM_TREE_FOREACH_CONTINUE;

	if( TOutlineItem_GetWMLElementInfo(item)->fBase.fID
	    != SLIM_TKID_WMLEL_setvar )
		return SLIM_TREE_FOREACH_CONTINUE;

	switch (TWMLPageMaker_ExpandVarNode_Elem(arg->fMaker, pix, &((TWMLBoxItem *)in_item)->uElement, arg->fInfo, TPageOutline_ContentStringCharSet(TPageMaker_PageOutline(arg->fMaker)))) {
	case SLIM_E_NOMEM:
		return SLIM_TREE_FOREACH_BREAK;
	case SLIM_E_OK:
	default:
		break;
	}

	cont_str = TPageOutline_LockContentString(arg->fMaker->fBase.fPageOutline, 0);
	if( TWMLPageMaker_FindAttribute2(
		arg->fMaker, pix, SLIM_TKID_WMLAT_name, &name.off, &name.len )
	    && TWMLPageMaker_FindAttribute2(
		    arg->fMaker, pix, SLIM_TKID_WMLAT_value, &val.off, &val.len )
		){
		TWMLPageMaker_SetPendVarSS(
			arg->fMaker, cont_str + name.off, name.len,
			cont_str + val.off, val.len);
	}
	TPageOutline_UnlockContentString(arg->fMaker->fBase.fPageOutline);
	return SLIM_TREE_FOREACH_CONTINUE;
}

static slim_int
TWMLPageMaker_SetVariableBySetvarElement(TWMLPageMaker *self, slim_pix in_pix)
{
	struct BySetvarElement_Arg arg;
	TSpecArray varinfo;

	if (!TSpecArray_Initialize(&varinfo, sizeof(TWMLVarInfoItem))) {
		return SLIM_E_NOMEM;
	}

	arg.fMaker = self;
	arg.fInfo = &varinfo;

	TPageOutline_Foreach1(
		TWMLPageMaker_Outline(self), in_pix,
		Tree_Foreach_BySetvarElement, (slim_opaque)&arg, slim_nil );
	
	TSpecArray_Finalize(&varinfo);

	return SLIM_E_OK;
}


static slim_int
TWMLPageMaker_SetVariableBySelectElement(TWMLPageMaker *self, slim_pix in_pix)
{
	slim_offlen name_ol, iname_ol;
	TString value, ivalue;
	TString name, iname;

	value = String_NewSS(slim_nil, 0);
	if (!value) {
		return SLIM_E_NOMEM;
	}
	ivalue = String_NewSS(slim_nil, 0);
	if (!ivalue) {
		TString_Delete(value);
		return SLIM_E_NOMEM;
	}

	switch (TWMLPageMaker_GetSelectValue(self, in_pix, value, ivalue)) {
	case SLIM_E_NOMEM:
		TString_Delete(ivalue);
		TString_Delete(value);
		return SLIM_E_NOMEM;
	case SLIM_E_OK:
	default:
		break;
	}
	
	name_ol.len = iname_ol.len = 0;
	TWMLPageMaker_FindAttribute2(
		self, in_pix, SLIM_TKID_WMLAT_name, &name_ol.off, &name_ol.len );

	TWMLPageMaker_FindAttribute2(
		self, in_pix, SLIM_TKID_WMLAT_iname,
		&iname_ol.off, &iname_ol.len );

	{
		slim_char *contstr;

		contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0 );
		name = String_NewSS(contstr + name_ol.off, name_ol.len);
		if (!name) {
			TPageOutline_UnlockContentString(self->fBase.fPageOutline);
			TString_Delete(ivalue);
			TString_Delete(value);
			return SLIM_E_NOMEM;
		}
		iname = String_NewSS(contstr + iname_ol.off, iname_ol.len);
		if (!iname) {
			TPageOutline_UnlockContentString(self->fBase.fPageOutline);
			TString_Delete(name);
			TString_Delete(ivalue);
			TString_Delete(value);
			return SLIM_E_NOMEM;
		}
		TPageOutline_UnlockContentString(self->fBase.fPageOutline);
	}

	TWMLPageMaker_SetCurVarTS(self, name, value);
	TWMLPageMaker_SetCurVarTS(self, iname, ivalue);


	TString_Delete(name);
	TString_Delete(iname);
	TString_Delete(value);
	TString_Delete(ivalue);

	return SLIM_E_OK;
}

static slim_int
TWMLPageMaker_SetVariableByInputElement(TWMLPageMaker *self, slim_pix in_pix)
{
	slim_offlen name;
	TString name_s = slim_nil;
	TString value;
	

	if( !TWMLPageMaker_FindAttribute2(
		self, in_pix, SLIM_TKID_WMLAT_name, &name.off, &name.len )
		){
		return SLIM_E_NOTFOUND;
	}

	{
		slim_char *text;
		text = TPageOutline_LockContentString( self->fBase.fPageOutline, name.off );
		name_s = String_NewSS(text, name.len);
		TPageOutline_UnlockContentString( self->fBase.fPageOutline);
	}
	if( name_s == slim_nil ) {
		return SLIM_E_NOMEM;
	}

	value = TWMLPageMaker_GetInputValue(self, in_pix);
	if( value == slim_nil )
		value = String_NewSS(slim_nil, 0);
	if( value == slim_nil ) {
		TString_Delete(name_s);
		return SLIM_E_NOMEM;
	}

	TWMLPageMaker_SetCurVarTS(self, name_s, value );

	TString_Delete(name_s);
	TString_Delete(value);

	return SLIM_E_OK;
}

slim_int
TWMLPageMaker_SetVariableByNode(TWMLPageMaker *self, slim_pix in_pix)
{
	if( in_pix == slim_pix_nil ){
		SLIM_DP(( "in_pix is nil" ));
		return SLIM_E_OK;
	}

	if( TPageOutline_ItemTypeID(self->fBase.fPageOutline, in_pix)
	    != SLIM_OUTLINE_TYPEID_ELEMENT ){
		return SLIM_E_OK;
	}

	switch( TWMLPageMaker_GetElementInfo(self,in_pix)->fBase.fID ){
	case SLIM_TKID_WMLEL_select:
	case SLIM_TKID_WMLEL_radiosel:
		switch (TWMLPageMaker_SetVariableBySelectElement(self,in_pix)) {
		case SLIM_E_NOMEM:
			return SLIM_E_NOMEM;
		case SLIM_E_OK:
		default:
			break;
		}
		break;
	case SLIM_TKID_WMLEL_input:
		switch (TWMLPageMaker_SetVariableByInputElement(self,in_pix)) {
		case SLIM_E_NOMEM:
			return SLIM_E_NOMEM;
		case SLIM_E_NOTFOUND:
			return SLIM_E_NOTFOUND;
		case SLIM_E_OK:
		default:
			break;
		}
		break;
	case SLIM_TKID_WMLEL_onevent:
	case SLIM_TKID_WMLEL_do:
	case SLIM_TKID_WMLEL_anchor:
	case SLIM_TKID_WMLEL_option:
	case SLIM_TKID_WMLEL_radioopt:
		switch (TWMLPageMaker_SetVariableBySetvarElement(self,in_pix)) {
		case SLIM_E_NOMEM:
			return SLIM_E_NOMEM;
		case SLIM_E_OK:
		default:
			break;
		}
		break;
	case SLIM_TKID_WMLEL_card:
	case SLIM_TKID_WMLEL_template:
	case SLIM_TKID_WMLEL_a:
	default:
		break;
	}

	return SLIM_E_OK;
}


slim_bool
TWMLPageMaker_SetVarSS(TWMLPageMaker *self, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len, slim_bool in_pending )
{
	slim_bool result;
	slim_int charset;
	charset = TPageOutline_ContentStringCharSet(self->fBase.fPageOutline);

	if(in_pending){
		result = TWMLContext_SetPendingVar(TWMLPageMaker_WMLContext(self), charset,
			in_name, in_name_len, in_val, in_val_len);
	}else{
		result = TWMLContext_SetVar(TWMLPageMaker_WMLContext(self), charset,
			in_name, in_name_len, in_val, in_val_len);
	}
	return result;
}

slim_bool
TWMLPageMaker_SetVarTS(TWMLPageMaker *self, TString in_name, TString in_value, slim_bool in_pending )
{
	slim_bool result;
	result = TWMLPageMaker_SetVarSS(self, TString_Lock(in_name), TString_Length(in_name),
		TString_Lock(in_value), TString_Length(in_value), in_pending);
	TString_Unlock(in_name);
	TString_Unlock(in_value);
	return result;
}

TString
TWMLPageMaker_GetVar(TWMLPageMaker *self, slim_char *in_name, slim_int in_name_len )
{
	slim_int charset;
	charset = TPageOutline_ContentStringCharSet(self->fBase.fPageOutline);

	return TWMLContext_GetVar(TWMLPageMaker_WMLContext(self), charset, in_name, in_name_len);
}


/********************
 * Expand variables *
 ********************/

/* for reporting a invalid variable */
static TString
TWMLPageMaker_ElementToStr(TWMLPageMaker *self, slim_pix in_pix)
{
	slim_pix attr_pix;
	TOutlineAttributesReader reader;
	TString str;
	TStringFormatCookie format;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*TWMLElementInfo *eleminfo;*/
#else
	TWMLElementInfo *eleminfo;
#endif
	TOutlineItem_Element *item;
	slim_split_ss ss;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TWMLPageMaker_GetElementInfo(self, in_pix);
#else
	eleminfo = TWMLPageMaker_GetElementInfo(self, in_pix);
#endif
	item = TPageOutline_LocateItem(self->fBase.fPageOutline, in_pix);
	attr_pix = item->fAttrPix;
	TPageOutline_UnlocateItem(self->fBase.fPageOutline, in_pix);

	if(!TOutlineAttributesReader_Start(&reader, self->fBase.fPageOutline, attr_pix))
		return slim_nil;

	str = String_NewCS(SLIM_T("<"));
	TString_ContinueFormat(str, &format, 1);

	item = TPageOutline_LockItem(self->fBase.fPageOutline, in_pix);
	if (TOutlineNameID_Lock(&item->fNameID, slim_true, &ss)) {
		TString_FormatSS(str, &format, ss.s, ss.len);
		TOutlineNameID_Unlock(&item->fNameID, slim_true);
	}
	TPageOutline_UnlockItem(self->fBase.fPageOutline, in_pix);

	TString_FormatCS(str, &format, SLIM_T(" "));

	while(TOutlineAttributesReader_Next(&reader, slim_nil, slim_nil, slim_nil)){
		if(TOutlineNameID_Lock(reader.fNameID, slim_false, &ss)){
			TString_FormatSS(str, &format, ss.s, ss.len); 
			TString_FormatCS(str, &format, SLIM_T("='")); 
			TString_FormatSS(str, &format, reader.fValue.s, reader.fValue.len);
			TString_FormatCS(str, &format, SLIM_T("' "));
			TOutlineNameID_Unlock(reader.fNameID, slim_false);
		}
	} 
		
	TString_FormatCS(str, &format, SLIM_T(">"));
	TString_EndFormat(str, &format);

	TOutlineAttributesReader_End(&reader);

	return str;
}

static void
TWMLPageMaker_WarnInvalidVarRef(TWMLPageMaker *self, slim_pix in_pix)
{
	TBrowserCommand cmd;
	TStringFormatCookie format;
	
	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_WML_ERROR;
	cmd.fSubType = SLIM_WML_E_INVALID_VARREF;

	cmd.u.WMLError.uGeneral.fMessage = String_NewSS(slim_nil, 0);


	TString_ContinueFormat(cmd.u.WMLError.uGeneral.fMessage, &format, 0);

	switch(TPageOutline_ItemTypeID(self->fBase.fPageOutline, in_pix)){
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	{
		TString elem_s;
		elem_s = TWMLPageMaker_ElementToStr(self, in_pix);
		TString_FormatTS(
			cmd.u.WMLError.uGeneral.fMessage, &format, elem_s);
		TString_Delete(elem_s);
		break;
	}
	case SLIM_OUTLINE_TYPEID_TEXT:
	{
		TOutlineItem_Text *item;
		slim_char *contstr;
		contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0);
		item = TPageOutline_LockItem(self->fBase.fPageOutline, in_pix);
		TString_FormatSS(
			cmd.u.WMLError.uGeneral.fMessage,
			&format, contstr + item->fOffset, item->fLength);
		TPageOutline_UnlockItem(self->fBase.fPageOutline, in_pix);
		TPageOutline_UnlockContentString(self->fBase.fPageOutline);
		break;
	}
	default:
		break;
	}
	TString_EndFormat(cmd.u.WMLError.uGeneral.fMessage, &format);

	TBrowser_CommandPost(self->fBase.fPane->fClass->fBrowser, &cmd);
}



static void
TWMLVarInfoItem_Init( TWMLVarInfoItem *self )
{
	self->fName.off = 0;
	self->fName.len = 0;
	self->fMode = SLIM_WMLVARINFO_MODE_NOESC;
	self->fWhole.off = 0;
	self->fWhole.len = 0;
}


enum {
	WMLPMAKE_PARSEVAR_STATE_TEXT,
	WMLPMAKE_PARSEVAR_STATE_DOLLAR,
	WMLPMAKE_PARSEVAR_STATE_NAME,
	WMLPMAKE_PARSEVAR_STATE_ESCMODE,
	WMLPMAKE_PARSEVAR_STATE_ADDITEM
};


static slim_int
WMLPageMaker_ParseVariableString(
	slim_char *in_str, slim_offlen *in_raw, TSpecArray *inout_info,
	slim_int in_default_mode, slim_bool in_omit_val)
{
	slim_int state = WMLPMAKE_PARSEVAR_STATE_TEXT;
	slim_int terminator = 0;
	slim_int variables = 0;
	slim_split_ss ss[2];
	slim_char *doller_ptr = slim_nil;
	TWMLVarInfoItem item;

	SLIM_SPLIT_SS_SET( ss[0], in_str + in_raw->off, in_raw->len );
	TWMLVarInfoItem_Init(&item);

	while( slim_true ){
		slim_int read_len;

		switch(state){
		case WMLPMAKE_PARSEVAR_STATE_TEXT:
			if( !slim_splbefore_char(ss, SLIM_C('$')) ){
				goto end_while;
			}
			/* if just '$', express just '$' (same as '$$') */ 
			if(ss[0].len == 1){
				if(!in_omit_val)
					variables = -1;
				goto end_while;
			}
			doller_ptr = ss[0].s;
			item.fWhole.off = doller_ptr - in_str;
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, 1);

			state = WMLPMAKE_PARSEVAR_STATE_DOLLAR;
			continue;

		case WMLPMAKE_PARSEVAR_STATE_DOLLAR:
			if( ss[0].s[0] == SLIM_C('$') ){
				/* $$ */
				item.fWhole.len = 2;
				item.fName.off = item.fWhole.off + 1;
				item.fName.len = 1;
				item.fMode = SLIM_WMLVARINFO_MODE_NOESC;

				read_len = 1;
				state = WMLPMAKE_PARSEVAR_STATE_ADDITEM;
			}
			else if(slim_iswml_var_name_1st(ss[0].s[0])){
				terminator = 0;
				read_len = 0;
				state = WMLPMAKE_PARSEVAR_STATE_NAME;
			}
			else if(ss[0].s[0] == SLIM_C('(')
				&& slim_iswml_var_name_1st(ss[0].s[1]) ){
				terminator = SLIM_C(')');
				read_len = 1;
				state = WMLPMAKE_PARSEVAR_STATE_NAME;
			}
			else{
				if (!in_omit_val)
					variables = -1;
				goto end_while;
			}

			SLIM_SS_FORWARD(ss[0].s, ss[0].len, read_len);
			continue;

		case WMLPMAKE_PARSEVAR_STATE_NAME:
			slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_WML_VAR_NAME);
			item.fName.off = ss[1].s - in_str;
			item.fName.len = ss[1].len;
			item.fMode = in_default_mode;

			if( ss[0].s[0] == SLIM_C(':') ){
				read_len = 1;
				state = WMLPMAKE_PARSEVAR_STATE_ESCMODE;
			}
			else if( terminator != 0 && ss[0].s[0] == terminator ){
				read_len = 1;
				state = WMLPMAKE_PARSEVAR_STATE_ADDITEM;
			}
			else if( terminator == 0 ){
				read_len = 0;
				state = WMLPMAKE_PARSEVAR_STATE_ADDITEM;
			}
			else{
				/* missing close parenthesis */
				variables = -1;
				goto end_while;
			}

			SLIM_SS_FORWARD(ss[0].s, ss[0].len, read_len);
			item.fWhole.len = ss[0].s - doller_ptr;
			continue;

		case WMLPMAKE_PARSEVAR_STATE_ESCMODE:
			switch( ss[0].s[0] ){
			case SLIM_C('e'):
			case SLIM_C('E'):
				item.fMode = SLIM_WMLVARINFO_MODE_ESCAPE;
				slim_splbefore_span(ss, SLIM_T("escapeESCAPE"));
				break;
			case SLIM_C('n'):
			case SLIM_C('N'):
				item.fMode = SLIM_WMLVARINFO_MODE_NOESC;
				slim_splbefore_span(ss, SLIM_T("noescNOESC"));
				break;
			case SLIM_C('u'):
			case SLIM_C('U'):
				item.fMode = SLIM_WMLVARINFO_MODE_UNESC;
				slim_splbefore_span(ss, SLIM_T("unescUNESC"));
				break;
			default:
				break;
			}

			if( terminator != 0 ){
				if( ss[0].s[0] != terminator ){
					/* invalid */
					variables = -1;
					goto end_while;
				}
				SLIM_SS_FORWARD(ss[0].s, ss[0].len, 1);
			}

			item.fWhole.len = ss[0].s - doller_ptr;

			state = WMLPMAKE_PARSEVAR_STATE_ADDITEM;
			continue;

		case WMLPMAKE_PARSEVAR_STATE_ADDITEM:

			if( inout_info != slim_nil )
				TSpecArray_Append( inout_info, &item );

			variables++;

			TWMLVarInfoItem_Init(&item);
			state = WMLPMAKE_PARSEVAR_STATE_TEXT;
			continue;

		default:
			variables = -1;
			goto end_while;

		}
	}
end_while:
	return variables;
}

#define TWMLPageMaker_WMLParser( self ) \
        &((self)->fBase.fNetDoc->fContentParserStore.uWMLParser)
        
static slim_int
TWMLPageMaker_ParseVariableAttribute(TWMLPageMaker *self, TOutlineAttrItem *in_item, TSpecArray *inout_info)
{
	slim_int default_mode;
	slim_char *contstr;
	slim_offlen offlen;
	slim_int result;
	TWMLParser * wmlparser = slim_nil;
	
	offlen = in_item->fValue;

	switch(TOutlineNameID_ToWMLAttrInfo(&in_item->fNameID)->fBase.fID){
	case SLIM_TKID_WMLAT_href:
	case SLIM_TKID_WMLAT_onpick:
	case SLIM_TKID_WMLAT_ontimer:
	case SLIM_TKID_WMLAT_onenterforward:
	case SLIM_TKID_WMLAT_onenterbackward:
	case SLIM_TKID_WMLAT_src:
		default_mode = SLIM_WMLVARINFO_MODE_ESCAPE;
		break;
	default:
		default_mode = SLIM_WMLVARINFO_MODE_NOESC;
		break;
	}

	wmlparser = TWMLPageMaker_WMLParser(self);
	SLIM_ASSERT(wmlparser != slim_nil);
	
	contstr = TPageOutline_LockContentString(TPageMaker_PageOutline(self), 0);
	result = WMLPageMaker_ParseVariableString(contstr, &offlen, inout_info, default_mode, TWMLParser_DoesOmitValidation(wmlparser));
	TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));

	return result;
}


static slim_int
TWMLPageMaker_ParseVarNode_Text(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem_Text *inout_item, TSpecArray *inout_info)
{
	slim_int result;
	slim_char *contstr;
	slim_offlen offlen;
	TWMLParser * wmlparser = slim_nil;
	
	if(!inout_item->fVariable){
		inout_item->fRawText.off = inout_item->fBase.fOffset;
		inout_item->fRawText.len = inout_item->fBase.fLength;
	}

	if(TWMLPageMaker_FindAncestorByID(self, in_pix, SLIM_TKID_WMLEL_CDSECT, slim_nil))
		return 0;

	offlen = inout_item->fRawText;

	wmlparser = TWMLPageMaker_WMLParser(self);
	SLIM_ASSERT(wmlparser != slim_nil);
		
	contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0);
	result = WMLPageMaker_ParseVariableString(contstr, &offlen, inout_info,
				     SLIM_WMLVARINFO_MODE_NOESC, TWMLParser_DoesOmitValidation(wmlparser));
	TPageOutline_UnlockContentString(self->fBase.fPageOutline);
	inout_item->fVariable = (result > 0);
	return result;
}

#ifdef SLIM_CONFIG_DEBUG
static void
dump_expandedvar(slim_char *in_name, slim_int in_name_len, TString in_val)
{
	TString name_s;
	slim_char *name, *val;

	name_s = String_NewSS(in_name, in_name_len);
	if (name_s) {
		name = TString_Lock(name_s);
		val = TString_Lock(in_val);
		SLIM_DP(("expanded var: name = %s, val = %s", name, val));
		TString_Unlock(in_val);
		TString_Unlock(name_s);
		TString_Delete(name_s);
	}
}
#endif

static TString
TWMLPageMaker_MakeExpandedContent(TWMLPageMaker *self, slim_char *in_str, TSpecArray *inout_info, slim_offlen *in_raw, slim_int in_tocharset)
{
	TString newcontent;
	TStringFormatCookie format;
	slim_int curoff;
	TArrayVisit visit;
	slim_int i;

	newcontent = String_NewSS(slim_nil, 0);
	TString_ContinueFormat(newcontent, &format, 0);

	curoff = in_raw->off;
	TSpecArray_BeginVisit(inout_info, 0, &visit);
	for( i=0; i<TSpecArray_Length(inout_info); i++){
		TWMLVarInfoItem *item;
		item = TSpecArray_VisitAt(inout_info,i,&visit);

		/* reading or intermediate ordinary text */
		TString_FormatSS(newcontent, &format, in_str + curoff,
				 item->fWhole.off - curoff );
		curoff = item->fWhole.off;

		/* variable */
		if( slim_ss_streq_ss(in_str + item->fName.off, item->fName.len, SLIM_T("$"), 1) ){
			TString_FormatChar(newcontent, &format, SLIM_C('$'));
		}
		else{
			TString orig_val;
			orig_val = TWMLPageMaker_GetVar(self, in_str + item->fName.off, item->fName.len );

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
			if (!WMLScript_IsKilled()) {
				WMLScriptUtil_DumpExpandedVar(in_str + item->fName.off, item->fName.len, orig_val);
			}
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

#ifdef SLIM_CONFIG_DEBUG
			dump_expandedvar(in_str + item->fName.off, item->fName.len, orig_val);
#endif
			if( item->fMode == SLIM_WMLVARINFO_MODE_ESCAPE ){
				TString conv_val;
				conv_val = TWMLPageMaker_ConvertCharsetSS(self, TString_Lock(orig_val), TString_Length(orig_val), in_tocharset );
				TString_Unlock(orig_val);
				
				TString_FormatEscapeTS(newcontent, &format, conv_val, slim_false);
				TString_Delete(conv_val);
			}
			else if( item->fMode == SLIM_WMLVARINFO_MODE_UNESC ){
				slim_split_ss ss[2];

				SLIM_SPLIT_SS_SET(ss[0], TString_Lock(orig_val), TString_Length(orig_val));
				TString_Unlock(orig_val);
				if (slim_splboth_char(ss, SLIM_C('%'))) {
					slim_int len;
					TStringFormatCookie temp_format;
					TString temp_cont = String_NewSS(slim_nil, 0);
					
					TString_ContinueFormat(temp_cont, &temp_format, 0);
					TString_FormatUnescapeTS(temp_cont, &temp_format, orig_val);
					TString_EndFormat(temp_cont, &temp_format);					
											
					SLIM_SPLIT_SS_SET(ss[0],  TString_Lock(temp_cont), TString_Length(temp_cont));
					TString_Unlock(temp_cont);
					TString_Delete(orig_val);

					len = CharSet_Convert(slim_nil, &ss[0], TPageOutline_ContentStringCharSet(self->fBase.fPageOutline), TPageOutline_OriginalCharSet(self->fBase.fPageOutline));
					orig_val = String_NewSS(slim_nil, len);
					len = CharSet_Convert(TString_Lock(orig_val), &ss[0], TPageOutline_ContentStringCharSet(self->fBase.fPageOutline), TPageOutline_OriginalCharSet(self->fBase.fPageOutline));
					TString_Unlock(orig_val);
					slim_vhandle_realloc((slim_vhandle)orig_val, len + 1);

					TString_Delete(temp_cont);
				} 
				TString_FormatTS(newcontent, &format, orig_val);
			}
			else{  
				TString_FormatTS(newcontent,&format, orig_val);
			}
			TString_Delete(orig_val);
		}
		curoff += item->fWhole.len;
	}
	TSpecArray_EndVisit(inout_info, &visit);

	/* trailing ordinary text */
	TString_FormatSS(newcontent, &format, in_str + curoff,
			 in_raw->len - (curoff - in_raw->off) );
	TString_EndFormat(newcontent, &format);
	return newcontent;
}

static void
TWMLPageMaker_WriteExpandedVariable(TWMLPageMaker *self, TSpecArray *inout_info, slim_offlen *inout_offlen, slim_bool in_pre, slim_int in_tocharset)
{
	slim_offlen newofflen;
	slim_char *contstr;
	TString newcontent;

	if( !inout_info || !inout_offlen ){
		return;
	}

	contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0);

	newcontent = TWMLPageMaker_MakeExpandedContent(
		self, contstr, inout_info, inout_offlen, in_tocharset);

	TPageOutline_UnlockContentString(self->fBase.fPageOutline);

	if( in_pre ){
		if (!TPageOutline_WritePreContentString(self->fBase.fPageOutline,
						   TString_Lock(newcontent),
						   TString_Length(newcontent), &newofflen.off, &newofflen.len)) {
			newofflen.off = newofflen.len = 0;
		}
	}
	else{
		if (!TPageOutline_WriteContentString(self->fBase.fPageOutline,
						TString_Lock(newcontent),
						TString_Length(newcontent), &newofflen.off, &newofflen.len)) {
			newofflen.off = newofflen.len = 0;
		}
	}

	TString_Unlock(newcontent);
	TString_Delete(newcontent);

	*inout_offlen = newofflen;


}

static slim_int
TWMLPageMaker_ExpandVarNode_Text(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem_Text *in_item, TSpecArray *in_array )
{
	TSpecArray workinfo, *array_p;
	slim_offlen offlen;
	slim_bool inPRE;

	if( !in_item->fVariable )
		return SLIM_E_OK;

	if(!in_array){
		if (!TSpecArray_Initialize(&workinfo, sizeof(TWMLVarInfoItem))) {
			return SLIM_E_NOMEM;
		}
		if( TWMLPageMaker_ParseVarNode_Text(
			self, in_pix, in_item, &workinfo) < 1 )
			goto cleanup;
		array_p = &workinfo;
	}
	else{
		array_p = in_array;
	}

	inPRE = TWMLPageMaker_FindAncestorByID(self, in_pix, SLIM_TKID_WMLEL_pre, slim_nil);

	offlen = in_item->fRawText;

	TWMLPageMaker_WriteExpandedVariable(self, array_p, &offlen, inPRE, TPageOutline_OriginalCharSet(TPageMaker_PageOutline(self)));

	in_item->fBase.fOffset = offlen.off;
	in_item->fBase.fLength = offlen.len;

cleanup:
	if(!in_array)
		TSpecArray_Finalize(&workinfo);
	return SLIM_E_OK;
}

slim_int
TWMLPageMaker_ExpandVarNode_Elem(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem_Element *in_item, TSpecArray *in_array, slim_int in_tocharset)
{
	slim_pix item_pix, temp_pix, new_attr_pix = slim_pix_nil;
	slim_int attrs_flag;
	TOutlineAttributes *new_attr;
	TOutlineAttributes *raw_attr;
	TOutlineAttrItem *item;
	TSpecArray workinfo, *array_p;
	TCDATAFormatter *formatter;

	if (in_item->fRawAttr == slim_pix_nil) {
		if (in_item->fBase.fAttrPix == slim_pix_nil)
			return SLIM_E_OK;
		in_item->fRawAttr = in_item->fBase.fAttrPix;
	}
	raw_attr = TPageOutline_LocateItem(self->fBase.fPageOutline, in_item->fRawAttr);
	item_pix = raw_attr->fItemList;
	TPageOutline_UnlocateItem(self->fBase.fPageOutline, in_item->fRawAttr);
	if (item_pix == slim_pix_nil)
		return SLIM_E_OK;

	new_attr_pix = TPageOutline_NewOutlineAttributes(self->fBase.fPageOutline);
	if (new_attr_pix == slim_pix_nil)
		return SLIM_E_NOMEM;

	formatter = &(TWMLPageMaker_WMLParser(self))->fBase.fCDATAFormatter;
	if (!TPageOutline_UnregisterGroupedElem(self->fBase.fPageOutline, formatter, in_pix, SLIM_MLAT_FLAG_ALL)) {
		TPageOutline_RemoveItem(self->fBase.fPageOutline, new_attr_pix);
		return SLIM_E_NOMEM;
	}
	
	if (in_item->fBase.fAttrPix != slim_pix_nil && in_item->fBase.fAttrPix != in_item->fRawAttr) {
		TPageOutline_RemoveItem(self->fBase.fPageOutline, in_item->fBase.fAttrPix);
		in_item->fBase.fAttrPix = slim_pix_nil;
	}

	if (in_array != slim_nil) {
		array_p = in_array;
	} else {
		if (!TSpecArray_Initialize(&workinfo, sizeof(TWMLVarInfoItem))) {
			TPageOutline_RemoveItem(self->fBase.fPageOutline, new_attr_pix);
			return SLIM_E_NOMEM;
		}
		array_p = &workinfo;
	}

	new_attr = TPageOutline_LockItem(self->fBase.fPageOutline, new_attr_pix);
	raw_attr = TPageOutline_LocateItem(self->fBase.fPageOutline, in_item->fRawAttr);
	attrs_flag = new_attr->fAttrsFlag = raw_attr->fAttrsFlag;
	item_pix = raw_attr->fItemList;
	TPageOutline_UnlocateItem(self->fBase.fPageOutline, in_item->fRawAttr);
	while (item_pix != slim_pix_nil) {
		item = TPageOutline_LockItem(self->fBase.fPageOutline, item_pix);
		TSpecArray_MakeEmpty(array_p);
		if (TWMLPageMaker_ParseVariableAttribute(self, item, array_p) > 0) {
			TWMLPageMaker_WriteExpandedVariable(self, array_p, &item->fValue, slim_true, in_tocharset);
		}
		if (!TOutlineAttributes_AppendItemX(new_attr, self->fBase.fPageOutline, &item->fNameID, (slim_opaque)item->fValue.off, item->fValue.len, slim_true, 0)) {
			TPageOutline_UnlockItem(self->fBase.fPageOutline, item_pix);
			TPageOutline_UnlockItem(self->fBase.fPageOutline, new_attr_pix);
			TPageOutline_DeleteAttributes(self->fBase.fPageOutline, new_attr_pix);
			if (in_array == slim_nil) {
				TSpecArray_Finalize(&workinfo);
			}
			return SLIM_E_NOMEM;
		}
		temp_pix = item->fNextItemPix;
		TPageOutline_UnlockItem(self->fBase.fPageOutline, item_pix);
		item_pix = temp_pix;
	}
	TPageOutline_UnlockItem(self->fBase.fPageOutline, new_attr_pix);
	in_item->fBase.fAttrPix = new_attr_pix;

	if (in_array == slim_nil) {
		TSpecArray_Finalize(&workinfo);
	}

	attrs_flag &= SLIM_MLAT_FLAG_ALL;
	if (attrs_flag != SLIM_FLAG_NONE) {
		if (!TPageOutline_RegisterGroupedElem(self->fBase.fPageOutline, formatter, in_pix, attrs_flag))
			return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

struct ExpandVariable_Arg{
	TWMLPageMaker *fMaker;
	TSpecArray *fInfo;
};

static slim_int
Tree_Foreach_ExpandVariable(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TWMLBoxItem *boxitem = (TWMLBoxItem *)in_item;
	struct ExpandVariable_Arg *arg = (struct ExpandVariable_Arg *)in_arg;
	slim_int vars = 0;

	TSpecArray_MakeEmpty(arg->fInfo);
	switch( boxitem->uObject.fType->fID ){
	case SLIM_OUTLINE_TYPEID_TEXT:
		vars = TWMLPageMaker_ParseVarNode_Text(
			arg->fMaker, in_pix, &boxitem->uText, arg->fInfo);
		if(vars > 0){
			switch (TWMLPageMaker_ExpandVarNode_Text(
					arg->fMaker, in_pix, &boxitem->uText, arg->fInfo)) {
			case SLIM_E_NOMEM:
				return SLIM_TREE_FOREACH_BREAK;
			case SLIM_E_OK:
			default:
				break;
			}
		}
		break;
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		switch (TWMLPageMaker_ExpandVarNode_Elem(
			arg->fMaker, in_pix, &boxitem->uElement, arg->fInfo, TPageOutline_ContentStringCharSet(TPageMaker_PageOutline(arg->fMaker)))) {
		case SLIM_E_NOMEM:
			return SLIM_TREE_FOREACH_BREAK;
		case SLIM_E_OK:
		default:
			break;
		}
		break;
	default:
		break;
	}

	if(vars < 0){
		SLIM_DP(("invalid variable reference"));
		return SLIM_TREE_FOREACH_BREAK;
	}

	return SLIM_TREE_FOREACH_CONTINUE;
}


slim_int
TWMLPageMaker_ExpandVarNodeInChildren(TWMLPageMaker *self, slim_pix in_pix)
{
	slim_pix err_pix = slim_pix_nil;
	TSpecArray varinfo;
	struct ExpandVariable_Arg arg;

	if (!TSpecArray_Initialize(&varinfo, sizeof(TWMLVarInfoItem))) {
		return SLIM_E_NOMEM;
	}

	arg.fMaker = self;
	arg.fInfo = &varinfo;

	TPageOutline_Foreach1(
		TWMLPageMaker_Outline(self), in_pix,
		Tree_Foreach_ExpandVariable, (slim_opaque)&arg, &err_pix);

	TSpecArray_Finalize(&varinfo);

	if(err_pix){
		TWMLPageMaker_WarnInvalidVarRef(self, err_pix);
		return SLIM_E_INVAL;
	}

	return SLIM_E_OK;
}


#endif /*SLIM_CONFIG_USE_WML*/
