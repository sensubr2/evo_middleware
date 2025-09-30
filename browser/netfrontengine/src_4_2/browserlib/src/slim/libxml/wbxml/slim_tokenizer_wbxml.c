/*
	slim_tokenizer_wbxml.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libxml.h>

/* util */

static slim_bool
WBXMLUtil_ReadMBIntAndForwardSS(slim_split_ss *inout_ss, slim_int *out_int)
{
	slim_int read_len;
	read_len = slim_read_multibyteinteger(inout_ss->s, inout_ss->len, out_int);
	if(read_len < 0)
		return slim_false;
	SLIM_SS_FORWARD(inout_ss->s, inout_ss->len, read_len);
	return slim_true;
}

static slim_char *
CharSetInfo_GetTermChar(slim_int in_charset)
{
	switch(in_charset){
	case SLIM_CHARSET_UTF_16BE:
	case SLIM_CHARSET_UTF_16LE:
		return SLIM_T("\x0\x0");
	}
	return SLIM_T("\x0");
}

/*
 * WBXMLStringTable
 */

slim_int
TWBXMLStringTable_SetTable(TWBXMLStringTable *self, slim_byte *in_str, slim_int in_len, slim_int in_charset)
{
	slim_byte *buf;

	if(self->fStringTable){
		slim_vhandle_free(self->fStringTable);
		self->fStringTable = slim_nil;
		self->fStringTableLen = 0;
	}

	self->fStringTable = slim_vhandle_zeroalloc(in_len);
	if(!self->fStringTable)
		return SLIM_E_NOMEM;
	self->fStringTableLen = in_len;
	buf = slim_vhandle_locate(self->fStringTable);
	slim_memcpy(buf, in_str, in_len);
	slim_vhandle_unlocate(self->fStringTable);

	self->fCharSet = in_charset;
	self->fTermChar = CharSetInfo_GetTermChar(in_charset);
	return SLIM_E_OK;
}

slim_bool
TWBXMLStringTable_Lock(TWBXMLStringTable *self, slim_int in_offset, slim_char **out_s, slim_int *out_len)
{
	slim_split_ss ss[2];

	if(in_offset < 0 || self->fStringTableLen <= in_offset)
		return slim_false;
	
	SLIM_SPLIT_SS_SET(ss[0], slim_vhandle_lock(self->fStringTable), self->fStringTableLen);
	SLIM_SS_FORWARD(ss[0].s, ss[0].len, in_offset);

	slim_i18n_splbefore_char(ss, self->fCharSet, self->fTermChar, 1, SLIM_CHARSET_US_ASCII);
	*out_s = ss[1].s;
	*out_len = ss[1].len;
	return slim_true;
}

void
TWBXMLStringTable_Unlock(TWBXMLStringTable *self)
{
	slim_vhandle_unlock(self->fStringTable);
}

slim_bool
TWBXMLStringTable_Init(TWBXMLStringTable *self)
{
	self->fStringTable = slim_nil;
	self->fStringTableLen = 0;
	self->fCharSet = SLIM_CHARSET_UNKNOWN;
	self->fTermChar = SLIM_T("\x0");
	return slim_true;
}

void
TWBXMLStringTable_Tidy(TWBXMLStringTable *self)
{
	if(self->fStringTable)
		slim_vhandle_free(self->fStringTable);
}

/*
 * WBXMLToken
 */

void
TWBXMLToken_Tidy(TWBXMLToken *self)
{
	TxxToken_Tidy(&self->fBase);
	slim_memset(&self->u, 0, sizeof(self->u));
}

/*
 * WBXMLTokenizer
 */

slim_char *
WBXMLTokenizer_GetWellKnownPublicID(slim_int in_id)
{
	/* cf. http://www.wapforum.org/WINA/ */
	switch (in_id) {
	case 0x02:	/* WML 1.0 */
		return SLIM_T("-//WAPFORUM//DTD WML 1.0//EN");
	case 0x03:	/* WTA Event 1.0 (Deprecated) */
		return SLIM_T("-//WAPFORUM//DTD WTA 1.0//EN");
	case 0x04:	/* WML 1.1 */
		return SLIM_T("-//WAPFORUM//DTD WML 1.1//EN");
	case 0x05:	/* Service Indication 1.0 */
		return SLIM_T("-//WAPFORUM//DTD SI 1.0//EN");
	case 0x06:	/* Service Loading 1.0 */
		return SLIM_T("-//WAPFORUM//DTD SL 1.0//EN");
	case 0x07:	/* Cache Operation 1.0 */
		return SLIM_T("-//WAPFORUM//DTD CO 1.0//EN");
	case 0x08:	/* Channel 1.1 */
		return SLIM_T("-//WAPFORUM//DTD CHANNEL 1.1//EN");
	case 0x09:	/* WML 1.2 */
		return SLIM_T("-//WAPFORUM//DTD WML 1.2//EN");
	case 0x0a:	/* WML 1.3 */
		return SLIM_T("-//WAPFORUM//DTD WML 1.3//EN");
	case 0x0b:	/* Provisioning 1.0 */
		return SLIM_T("-//WAPFORUM//DTD PROV 1.0//EN");
	case 0x0c:	/* WTA-WML 1.2 */
		return SLIM_T("-//WAPFORUM//DTD WTA-WML 1.2//EN");
	case 0x0d:	/* Email Notification 1.0 WAP-297 */
		return SLIM_T("-//WAPFORUM//DTD EMN 1.0//EN");
	case 0x0e:	/* DRM REL 1.0 */
		return SLIM_T("-//OMA//DTD DRMREL 1.0//EN");
	case 0x00:	/* String table index follows; public identifier is encoded as a literal in the string table. */
	case 0x01:	/* Unknown or missing public identifier. */
	default:	/* Reserved */
		return SLIM_T("");
	}
}

static slim_int
TWBXMLTokenizer_ReadHeader(TWBXMLTokenizer *self, slim_split_ss *inout_ss)
{
	slim_split_ss ss;
	slim_int mb_int, err, pending_pubid = -1;

	ss = *inout_ss;
	if(ss.len < 1)
		return SLIM_TKNZ_E_TOOSHORT;
	if(self->fMajorVersion < 0){
		self->fMajorVersion = ((ss.s[0] >> 4) & 0x0F) + 1;
		self->fMinorVersion = (ss.s[0] & 0x0F);
	}
	SLIM_SS_INC(ss.s, ss.len);

	if(!WBXMLUtil_ReadMBIntAndForwardSS(&ss, &mb_int))
		return SLIM_TKNZ_E_TOOSHORT;
	if(!self->fPubID){
		if(mb_int == 0){
			if(!WBXMLUtil_ReadMBIntAndForwardSS(&ss, &mb_int))
				return SLIM_TKNZ_E_TOOSHORT;
			pending_pubid = mb_int;
		}else{
			self->fPubID = FixedString_NewCS(WBXMLTokenizer_GetWellKnownPublicID(mb_int));
			if(!self->fPubID)
				return SLIM_TKNZ_E_NOMEM;
		}
	}
	
	if(!WBXMLUtil_ReadMBIntAndForwardSS(&ss, &mb_int))
		return SLIM_TKNZ_E_TOOSHORT;
	if(self->fCharSet == SLIM_CHARSET_UNCERTAIN){
		self->fCharSet = CharSetInfo_MIBenumToID(mb_int);
	}

	SLIM_ASSERT(self->fCharSet != SLIM_CHARSET_UNKNOWN);
	self->fTermChar = CharSetInfo_GetTermChar(self->fCharSet);

	if(!WBXMLUtil_ReadMBIntAndForwardSS(&ss, &mb_int))
		return SLIM_TKNZ_E_TOOSHORT;
	if(ss.len < mb_int)
		return SLIM_TKNZ_E_TOOSHORT;
	err = TWBXMLStringTable_SetTable(&self->fStringTable, ss.s, mb_int, self->fCharSet);
	if(err != SLIM_E_OK){
		if(err == SLIM_E_NOMEM)
			return SLIM_TKNZ_E_NOMEM;
		return SLIM_TKNZ_E_GENERIC;
	}
	SLIM_SS_FORWARD(ss.s, ss.len, mb_int);

	if(pending_pubid >= 0){
		slim_split_ss pubid_ss;
		if(TWBXMLStringTable_Lock(&self->fStringTable, pending_pubid, &pubid_ss.s, &pubid_ss.len)){
			self->fPubID = FixedString_NewSS(pubid_ss.s, pubid_ss.len);
			TWBXMLStringTable_Unlock(&self->fStringTable);
			if(!self->fPubID)
				return SLIM_E_NOMEM;
		}
	}
	*inout_ss = ss;
	return SLIM_TKNZ_E_DETERMINED;
}


/* read tokens */

static slim_bool
WBXMLTokenizer_IsExtension(slim_int in_token_id)
{
	if(in_token_id & 0xC0){
		switch(in_token_id & 0x3F){
		case 0: case 1: case 2:
			return slim_true;
		default:
			return slim_false;
		}
	}
	return slim_false;
}

static slim_int
WBXMLTokenizer_ReadString(slim_split_ss *inout_ss, slim_int in_charset, slim_char *in_termchar, slim_int *inout_tag_page, slim_int *inout_attr_page, TWBXMLToken *out_token)
{
	slim_split_ss ss[2];
	ss[0] = *inout_ss;
	
	if(ss[0].s[0] == SLIM_WBXML_GLOBALTK_STR_I){
		SLIM_SS_INC(ss[0].s, ss[0].len);
		if(!slim_i18n_splboth_char(ss, in_charset, in_termchar, 1, SLIM_CHARSET_US_ASCII))
			return SLIM_TKNZ_E_TOOSHORT;
		out_token->fBase.fType = SLIM_WBXMLTK_TYPE_Inline;
		out_token->u.Inline = ss[1];
	}else{
		SLIM_SS_INC(ss[0].s, ss[0].len);
		out_token->fBase.fType = SLIM_WBXMLTK_TYPE_TableRef;
		if(!WBXMLUtil_ReadMBIntAndForwardSS(ss, &out_token->u.Offset))
			return SLIM_TKNZ_E_TOOSHORT;
	}

	*inout_ss = ss[0];
	return SLIM_TKNZ_E_DETERMINED;
}

static slim_int
WBXMLTokenizer_ReadEntity(slim_split_ss *inout_ss, slim_int *inout_tag_page, slim_int *inout_attr_page, TWBXMLToken *out_token)
{
	slim_split_ss ss;
	ss = *inout_ss;
	SLIM_SS_INC(ss.s, ss.len);
	out_token->fBase.fType = SLIM_WBXMLTK_TYPE_Entity;
	if(!WBXMLUtil_ReadMBIntAndForwardSS(&ss, &out_token->u.Entcode))
		return SLIM_TKNZ_E_TOOSHORT;
	*inout_ss = ss;
	return SLIM_TKNZ_E_DETERMINED;
}

static slim_int
WBXMLTokenizer_ReadOpaque(slim_split_ss *inout_ss, slim_int *inout_tag_page, slim_int *inout_attr_page, TWBXMLToken *out_token)
{
	slim_int len;
	slim_split_ss ss;
	ss = *inout_ss;
	SLIM_SS_INC(ss.s, ss.len);
	if(!WBXMLUtil_ReadMBIntAndForwardSS(&ss, &len))
		return SLIM_TKNZ_E_TOOSHORT;
	if(ss.len < len)
		return SLIM_TKNZ_E_TOOSHORT;

	out_token->fBase.fType = SLIM_WBXMLTK_TYPE_Opaque;
	out_token->u.Opaque.s = ss.s;
	out_token->u.Opaque.len = len;
	SLIM_SS_FORWARD(ss.s, ss.len, len);
	*inout_ss = ss;
	return SLIM_TKNZ_E_DETERMINED;	
}

#define WBXMLTokenizer_ReadTagExtension(ss, cs, tc, tp, ap, tk) WBXMLTokenizer_ReadExtension((ss), (cs), (tc), (tp), (ap), (tk), slim_true)
#define WBXMLTokenizer_ReadAttrExtension(ss, cs, tc, tp, ap, tk) WBXMLTokenizer_ReadExtension((ss),(cs), (tc), (tp), (ap), (tk), slim_false)

static slim_int
WBXMLTokenizer_ReadExtension(slim_split_ss *inout_ss, slim_int in_charset, slim_char *in_termchar, slim_int *inout_tag_page, slim_int *inout_attr_page, TWBXMLToken *out_token, slim_bool in_tag)
{
	slim_int page;
	slim_split_ss ss[2];
	ss[0] = *inout_ss;

	if(in_tag)
		page = *inout_tag_page;
	else
		page = *inout_attr_page;

	if(ss[0].s[0] == SLIM_WBXML_GLOBALTK_SWITCH_PAGE){
		if(ss[0].len < 2)
			return SLIM_TKNZ_E_TOOSHORT;
		page = ss[0].s[1];
		SLIM_SS_FORWARD(ss[0].s, ss[0].len, 2);
	}
	if(ss[0].len < 1)
		return SLIM_TKNZ_E_TOOSHORT;

	out_token->u.Ext.fPage = page;
	out_token->u.Ext.fNum = ss[0].s[0] & 0x0F;
	switch(ss[0].s[0] & 0xF0){
	case 0x40:
		out_token->fBase.fType = SLIM_WBXMLTK_TYPE_Ext_I;
		SLIM_SS_INC(ss[0].s, ss[0].len);
		if(!slim_i18n_splboth_char(ss, in_charset, in_termchar, 1, SLIM_CHARSET_US_ASCII))
			return SLIM_TKNZ_E_TOOSHORT;
		out_token->u.Ext.u.Inline = ss[1];
		break;
	case 0x80:
		out_token->fBase.fType = SLIM_WBXMLTK_TYPE_Ext_T;
		SLIM_SS_INC(ss[0].s, ss[0].len);
		if(!WBXMLUtil_ReadMBIntAndForwardSS(ss, &out_token->u.Ext.u.Offset))
			return SLIM_TKNZ_E_TOOSHORT;
		break;
	case 0xC0:
		out_token->fBase.fType = SLIM_WBXMLTK_TYPE_Ext;
		if(ss[0].len < 2)
			return SLIM_TKNZ_E_TOOSHORT;
		out_token->u.Ext.u.ID = ss[0].s[0];
		SLIM_SS_FORWARD(ss[0].s, ss[0].len, 2);
		break;
	}
	*inout_ss = ss[0];
	if(in_tag)
		*inout_tag_page = page;
	else
		*inout_attr_page = page;

	return SLIM_TKNZ_E_DETERMINED;
}

static slim_int
WBXMLTokenizer_ReadAttrStart(slim_split_ss *inout_ss, slim_int *inout_tag_page, slim_int *inout_attr_page, TWBXMLToken *out_token)
{
	slim_int page;
	slim_split_ss ss[2];
	ss[0] = *inout_ss;

	page = *inout_attr_page;
	if (ss[0].s[0] == SLIM_WBXML_GLOBALTK_SWITCH_PAGE) {
		if (ss[0].len < 2) {
			return SLIM_TKNZ_E_TOOSHORT;
		}
		page = ss[0].s[1];
		SLIM_SS_FORWARD(ss[0].s, ss[0].len, 2);
	}
	if (ss[0].len < 1) {
		return SLIM_TKNZ_E_TOOSHORT;
	}
	out_token->u.Attr.fPage = page;

	if (ss[0].s[0] > 127) {
		return SLIM_TKNZ_E_INVAL;
	}
	if (ss[0].s[0] == SLIM_WBXML_GLOBALTK_LITERAL) {
		out_token->fBase.fType = SLIM_WBXMLTK_TYPE_LiteralAttrStart;
		SLIM_SS_INC(ss[0].s, ss[0].len);
		if (!WBXMLUtil_ReadMBIntAndForwardSS(ss, &out_token->u.Attr.u.Offset)) {
			return SLIM_TKNZ_E_TOOSHORT;
		}
	} else {
		out_token->fBase.fType = SLIM_WBXMLTK_TYPE_AttrStart;
		out_token->u.Attr.u.ID = ss[0].s[0];
		SLIM_SS_INC(ss[0].s, ss[0].len);
	}

	*inout_ss = ss[0];
	*inout_attr_page = page;
	return SLIM_TKNZ_E_DETERMINED;
}

static slim_int
WBXMLTokenizer_ReadAttrX(slim_split_ss *inout_ss, slim_int *inout_tag_page, slim_int *inout_attr_page, TWBXMLToken *out_token)
{
	slim_int page;
	slim_split_ss ss[2];
	ss[0] = *inout_ss;

	page = *inout_attr_page;
	if(ss[0].s[0] == SLIM_WBXML_GLOBALTK_SWITCH_PAGE){
		if(ss[0].len < 2)
			return SLIM_TKNZ_E_TOOSHORT;
		page = ss[0].s[1];
		SLIM_SS_FORWARD(ss[0].s, ss[0].len, 2);
	}
	if(ss[0].len < 1)
		return SLIM_TKNZ_E_TOOSHORT;

	out_token->u.Attr.fPage = page;

	if(ss[0].s[0] == SLIM_WBXML_GLOBALTK_LITERAL){
		out_token->fBase.fType = SLIM_WBXMLTK_TYPE_LiteralAttrStart;
		SLIM_SS_INC(ss[0].s, ss[0].len);
		if(!WBXMLUtil_ReadMBIntAndForwardSS(ss, &out_token->u.Attr.u.Offset))
			return SLIM_TKNZ_E_TOOSHORT;
	}else{
		if(ss[0].s[0] > 127)
			out_token->fBase.fType = SLIM_WBXMLTK_TYPE_AttrVal;
		else
			out_token->fBase.fType = SLIM_WBXMLTK_TYPE_AttrStart;
		out_token->u.Attr.u.ID = ss[0].s[0];
		SLIM_SS_INC(ss[0].s, ss[0].len);
	}

	*inout_ss = ss[0];
	*inout_attr_page = page;
	return SLIM_TKNZ_E_DETERMINED;
}

slim_int
WBXMLTokenizer_ReadAttribute(slim_split_ss *inout_ss, slim_bool in_start, slim_int in_charset, slim_char *in_termchar, slim_int *inout_tag_page, slim_int *inout_attr_page, TWBXMLToken *out_token)
{
	slim_int err;
	slim_split_ss ss = *inout_ss;
	
	if (ss.len < 1) {
		return SLIM_TKNZ_E_TOOSHORT;
	}

	if (in_start) {
		err = WBXMLTokenizer_ReadAttrStart(&ss, inout_tag_page, inout_attr_page, out_token);
	} else {
		switch (ss.s[0]) {
		case SLIM_WBXML_GLOBALTK_STR_I:
		case SLIM_WBXML_GLOBALTK_STR_T:
			err = WBXMLTokenizer_ReadString(&ss, in_charset, in_termchar, inout_tag_page, inout_attr_page, out_token);
			break;
		case SLIM_WBXML_GLOBALTK_ENTITY:
			err = WBXMLTokenizer_ReadEntity(&ss, inout_tag_page, inout_attr_page, out_token);
			break;
		case SLIM_WBXML_GLOBALTK_OPAQUE:
			err = WBXMLTokenizer_ReadOpaque(&ss, inout_tag_page, inout_attr_page, out_token);
			break;
		case SLIM_WBXML_GLOBALTK_SWITCH_PAGE:
			if (ss.len < 3) {
				err = SLIM_TKNZ_E_TOOSHORT;
			} else if (WBXMLTokenizer_IsExtension(ss.s[2])) {
				err = WBXMLTokenizer_ReadAttrExtension(&ss, in_charset, in_termchar, inout_tag_page, inout_attr_page, out_token);
			} else {
				err = WBXMLTokenizer_ReadAttrX(&ss, inout_tag_page, inout_attr_page, out_token);
			}
			break;
		default:
			if (WBXMLTokenizer_IsExtension(ss.s[0])) {
				err = WBXMLTokenizer_ReadAttrExtension(&ss, in_charset, in_termchar, inout_tag_page, inout_attr_page, out_token);
			} else {
				err = WBXMLTokenizer_ReadAttrX(&ss, inout_tag_page, inout_attr_page, out_token);
			}
			break;
		}
	}
	*inout_ss = ss;
	return err;
}

static slim_bool
WBXMLTokenizer_SplitAfterAttributes(slim_split_ss *inout_ss, slim_int in_charset, slim_char *in_termchar, slim_int *inout_tag_page, slim_int *inout_attr_page)
{
	slim_int err;
	TWBXMLToken token;
	slim_split_ss ss = inout_ss[0];
	slim_bool start = slim_true;
	
	while(ss.len > 0){
		err = WBXMLTokenizer_ReadAttribute(&ss, start, in_charset, in_termchar, inout_tag_page, inout_attr_page, &token);
		if(err != SLIM_TKNZ_E_DETERMINED)
			return slim_false;
		if(ss.s[0] == SLIM_WBXML_GLOBALTK_END){
			inout_ss[1] = inout_ss[0];
			inout_ss[1].len = ss.s - inout_ss[1].s;
			SLIM_SS_INC(ss.s, ss.len);
			inout_ss[0] = ss;
			return slim_true;
		}
		if (start) {
			start = slim_false;
		}
	}
	return slim_false;
}


static slim_int
WBXMLTokenizer_ReadElement(slim_split_ss *inout_ss, slim_int in_charset, slim_char *in_termchar, slim_int *inout_tag_page, slim_int *inout_attr_page, TWBXMLToken *out_token)
{
	slim_int id, page;
	slim_bool has_attr;
	slim_split_ss ss[2];
	ss[0] = *inout_ss;

	page = *inout_tag_page;
	if(ss[0].s[0] == SLIM_WBXML_GLOBALTK_SWITCH_PAGE){
		if(ss[0].len < 2)
			return SLIM_TKNZ_E_TOOSHORT;
		page = ss[0].s[1];
		SLIM_SS_FORWARD(ss[0].s, ss[0].len, 2);
	}
	if(ss[0].len < 1)
		return SLIM_TKNZ_E_TOOSHORT;

	has_attr = ((ss[0].s[0] & 0x80) != 0);
	out_token->u.Tag.fHasContent = ((ss[0].s[0] & 0x40) != 0);
	id = (ss[0].s[0] & 0x3F);
	
	out_token->u.Tag.fTagPage = (slim_short)page;
	if(id == 0x04){
		out_token->fBase.fType = SLIM_WBXMLTK_TYPE_LiteralTag;
		SLIM_SS_INC(ss[0].s, ss[0].len);
		if(!WBXMLUtil_ReadMBIntAndForwardSS(ss, &out_token->u.Tag.u.Offset))
			return SLIM_TKNZ_E_TOOSHORT;
	}else{
		out_token->fBase.fType = SLIM_WBXMLTK_TYPE_Tag;
		out_token->u.Tag.u.ID = id;
		SLIM_SS_INC(ss[0].s, ss[0].len);
	}

	out_token->u.Tag.fAttrPage = (slim_short)*inout_attr_page;
	if(has_attr){
		if(!WBXMLTokenizer_SplitAfterAttributes(ss, in_charset, in_termchar, &page, inout_attr_page))
			return SLIM_TKNZ_E_TOOSHORT;
		out_token->u.Tag.fAttrs = ss[1];
	}else{
		out_token->u.Tag.fAttrs.s = ss[0].s;
		out_token->u.Tag.fAttrs.len = 0;
	}
		
		
	*inout_ss = ss[0];
	*inout_tag_page = page;
	return SLIM_TKNZ_E_DETERMINED;
}

static slim_int
WBXMLTokenizer_ReadPI(slim_split_ss *inout_ss, slim_int in_charset, slim_char *in_termchar, slim_int *inout_tag_page, slim_int *inout_attr_page, TWBXMLToken *out_token)
{
	slim_split_ss ss[2];
	ss[0] = *inout_ss;
	SLIM_SS_INC(ss[0].s, ss[0].len);
	out_token->fBase.fType = SLIM_WBXMLTK_TYPE_PI;
	out_token->u.PI.fPage = *inout_attr_page;
	if(!WBXMLTokenizer_SplitAfterAttributes(ss, in_charset, in_termchar, inout_tag_page, inout_attr_page))
		return SLIM_TKNZ_E_TOOSHORT;
	out_token->u.PI.fAttr = ss[1];
	*inout_ss = ss[0];
	return SLIM_TKNZ_E_DETERMINED;
}


static slim_int
TWBXMLTokenizer_Read(TTokenizer *in_base, TReaderInput *in_input)
{
	TWBXMLTokenizer *self = (TWBXMLTokenizer *)in_base;
	TWBXMLToken *token = &self->fCurrentToken;
	slim_int err;
	slim_split_ss ss;
	
	SLIM_SPLIT_SS_SET(ss, TReaderInput_Ptr(in_input), TReaderInput_Remain(in_input));

	token->fBase.fWhole.s = ss.s;

	if(TWBXMLTokenizer_CheckFlag(self, SLIM_WBXMLTKNZ_FLAG_IN_HEAD)){
		err = TWBXMLTokenizer_ReadHeader(self, &ss);
		if(err == SLIM_TKNZ_E_DETERMINED){
			token->fBase.fType = SLIM_WBXMLTK_TYPE_Header;
			TWBXMLTokenizer_ClearFlag(self, SLIM_WBXMLTKNZ_FLAG_IN_HEAD);
		}
	}else{
		switch(ss.s[0]){
		case SLIM_WBXML_GLOBALTK_STR_I:
		case SLIM_WBXML_GLOBALTK_STR_T:
			err = WBXMLTokenizer_ReadString(&ss, self->fCharSet, self->fTermChar, &self->fTagPage, &self->fAttrPage, token);
			break;
		case SLIM_WBXML_GLOBALTK_ENTITY:
			err = WBXMLTokenizer_ReadEntity(&ss, &self->fTagPage, &self->fAttrPage, token);
			break;
		case SLIM_WBXML_GLOBALTK_PI:
			err = WBXMLTokenizer_ReadPI(&ss, self->fCharSet, self->fTermChar, &self->fTagPage, &self->fAttrPage, token);
			break;
		case SLIM_WBXML_GLOBALTK_OPAQUE:
			err = WBXMLTokenizer_ReadOpaque(&ss, &self->fTagPage, &self->fAttrPage, token);
			break;
		case SLIM_WBXML_GLOBALTK_END:
			SLIM_SS_INC(ss.s, ss.len);
			token->fBase.fType = SLIM_WBXMLTK_TYPE_ContentEnd;
			err = SLIM_TKNZ_E_DETERMINED;
			break;
		case SLIM_WBXML_GLOBALTK_SWITCH_PAGE:
			if(ss.len < 3)
				err = SLIM_TKNZ_E_TOOSHORT;
			else{
				if(WBXMLTokenizer_IsExtension(ss.s[2]))
					err = WBXMLTokenizer_ReadTagExtension(&ss, self->fCharSet, self->fTermChar, &self->fTagPage, &self->fAttrPage, token);
				else
					err = WBXMLTokenizer_ReadElement(&ss, self->fCharSet, self->fTermChar, &self->fTagPage, &self->fAttrPage, token);
			}
			break;
		default:
			if(WBXMLTokenizer_IsExtension(ss.s[0]))
				err = WBXMLTokenizer_ReadTagExtension(&ss, self->fCharSet, self->fTermChar, &self->fTagPage, &self->fAttrPage, token);
			else
				err = WBXMLTokenizer_ReadElement(&ss, self->fCharSet, self->fTermChar, &self->fTagPage, &self->fAttrPage, token);
			break;
		}
	}

	token->fBase.fWhole.len = ss.s - token->fBase.fWhole.s;

	if(err == SLIM_TKNZ_E_DETERMINED)
		return SLIM_TKNZ_E_DETERMINED;
	if(err == SLIM_TKNZ_E_TOOSHORT){
		if(TReaderInput_HasEOF(in_input)){
			SLIM_SPLIT_SS_SET(token->fBase.fWhole, TReaderInput_Ptr(in_input), TReaderInput_Remain(in_input));
			return SLIM_TKNZ_E_INVAL;
		}
		return SLIM_TKNZ_E_TOOSHORT;
	}
	return err;
}


static TxxToken *
TWBXMLTokenizer_CurrentToken(TTokenizer *in_base)
{
	TWBXMLTokenizer *self = (TWBXMLTokenizer *)in_base;
	return &self->fCurrentToken.fBase;
}

static void
TWBXMLTokenizer_ResetToken(TTokenizer *in_base, slim_int in_charset)
{
	TWBXMLTokenizer *self = (TWBXMLTokenizer *)in_base;
	TWBXMLToken_Tidy(&self->fCurrentToken);
	
}

static slim_bool
TWBXMLTokenizer_Init(TTokenizer *in_base, TTokenizerClass *in_class)
{
	TWBXMLTokenizer *self = (TWBXMLTokenizer *)in_base;

	if(!TWBXMLStringTable_Init(&self->fStringTable))
		return slim_false;
	self->fFlag = SLIM_WBXMLTKNZ_FLAG_IN_HEAD;
	self->fMajorVersion = -1;
	self->fMinorVersion = -1;
	self->fPubID = slim_nil;
	self->fCharSet = SLIM_CHARSET_UNCERTAIN;
	self->fTermChar = SLIM_T("\x0");
	self->fTagPage = 0;
	self->fAttrPage = 0;
	return slim_true;
}

static void
TWBXMLTokenizer_Tidy(TTokenizer *in_base)
{
	TWBXMLTokenizer *self = (TWBXMLTokenizer *)in_base;
	if(self->fPubID)
		TFixedString_Delete(self->fPubID);
	TWBXMLStringTable_Tidy(&self->fStringTable);
}

SLIM_API void
WBXMLTokenizer_Initialize(TWBXMLTokenizerClass *in_class)
{
	Tokenizer_Initialize((TTokenizerClass *)in_class, sizeof(TWBXMLTokenizer), TWBXMLTokenizer_CurrentToken, TWBXMLTokenizer_Read, TWBXMLTokenizer_ResetToken, TWBXMLTokenizer_Init, TWBXMLTokenizer_Tidy);
}

SLIM_API void
WBXMLTokenizer_Finalize(TWBXMLTokenizerClass *in_class)
{
}
