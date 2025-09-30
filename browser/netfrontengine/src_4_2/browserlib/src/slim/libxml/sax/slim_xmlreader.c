/*
	slim_xmlreader.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libxml.h>

/* XMLAttrItem */
void
TXMLAttrItem_Tidy(TXMLAttrItem *self)
{
	if(self->fURI)
		TFixedString_Delete(self->fURI);
}

/* XMLAttributes */
SLIM_API slim_int
TXMLAttributes_GetLength(TXMLAttributes *self)
{
	return TSpecArray_Length(&self->fAttrList);
}

SLIM_API slim_bool
TXMLAttributes_StartRead(TXMLAttributes *self)
{
	if(self->fLockedString)
		return slim_true;
	if(!self->fWholeString)
		return slim_false;
	self->fLockedString = TString_Lock(self->fWholeString);
	return slim_true;
}


SLIM_API void
TXMLAttributes_EndRead(TXMLAttributes *self)
{
	if(!self->fLockedString)
		return;
	if(!self->fWholeString){
		self->fLockedString = slim_nil;
		return;
	}
	TString_Unlock(self->fWholeString);
	self->fLockedString = slim_nil;
}

/* NOTE: returned FixedString is read-only, should NOT be freed. */
SLIM_API TFixedString
TXMLAttributes_GetURI(TXMLAttributes *self, slim_int in_index)
{
	TXMLAttrItem *item;
	TFixedString uri;
	item = TSpecFastArray_LocateItem(&self->fAttrList, in_index);
	uri = item->fURI;
	TSpecFastArray_UnlocateItem(&self->fAttrList, in_index);
	return uri;
}

SLIM_API slim_bool
TXMLAttributes_GetX(TXMLAttributes *self, slim_int in_index, slim_char **out_str, slim_int *out_len, slim_int in_which)
{
	TXMLAttrItem *item;
	slim_offlen *offlen;
	if(!self->fLockedString)
		return slim_false;
	item = TSpecFastArray_LocateItem(&self->fAttrList, in_index);
	switch(in_which){
	case SLIM_XMLATTR_GET_QNAME:
		offlen = &item->fQName;
		break;
	case SLIM_XMLATTR_GET_LOCALNAME:
		offlen = &item->fLocalName;
		break;
	case SLIM_XMLATTR_GET_VALUE:
		offlen = &item->fValue;
		break;
	default:
		offlen = slim_nil;
	}
	if(offlen){
		*out_str = self->fLockedString + offlen->off;
		*out_len = offlen->len;
	}
	TSpecFastArray_UnlocateItem(&self->fAttrList, in_index);
	return offlen != slim_nil;
}

slim_bool
TXMLAttributes_LockUnlockX(TXMLAttributes *self, slim_int in_index, slim_char **out_str, slim_int *out_len, slim_int in_which, slim_bool in_lock)
{
	TXMLAttrItem *item;
	slim_char *locked_str;
	slim_offlen *offlen;

	if(in_lock){
		if(self->fLockedString){
			locked_str = self->fLockedString;
		}else if(self->fWholeString){
			locked_str = TString_Lock(self->fWholeString);
		}else{
			return  slim_false;
		}
	}else{
		TString_Unlock(self->fWholeString);
		return slim_true;
	}
	
	item = TSpecFastArray_LocateItem(&self->fAttrList, in_index);
	switch(in_which){
	case SLIM_XMLATTR_GET_QNAME:
		offlen = &item->fQName;
		break;
	case SLIM_XMLATTR_GET_LOCALNAME:
		offlen = &item->fLocalName;
		break;
	case SLIM_XMLATTR_GET_VALUE:
		offlen = &item->fValue;
		break;
	default:
		offlen = slim_nil;
	}
	if(offlen){
		*out_str = locked_str + offlen->off;
		*out_len = offlen->len;
	}
	TSpecFastArray_UnlocateItem(&self->fAttrList, in_index);
	if(!offlen)
		TString_Unlock(self->fWholeString);
	return offlen != slim_nil;
}

SLIM_API slim_int
TXMLAttributes_GetIndexByX(TXMLAttributes *self, TFixedString in_uri, slim_split_ss *in_name, slim_bool in_qname)
{
	slim_int i;
	slim_bool found;
	TFixedString uri;
	slim_split_ss name;
	TXMLAttributes_StartRead(self);
	found = slim_false;
	for(i=0; i < TXMLAttributes_GetLength(self); i++){
		if(in_qname){
			if(!TXMLAttributes_GetQName(self, i, &name.s, &name.len))
				continue;
			found = slim_true;
		}else{
			if(!TXMLAttributes_GetLocalName(self, i, &name.s, &name.len))
				continue;
			uri = TXMLAttributes_GetURI(self, i);
			if(uri && in_uri){
				found = TFixedString_EqualFS(uri, in_uri);
			}else{
				found = !(uri || in_uri);
			}
		}

		found = found && slim_ss_streq_ss(in_name->s, in_name->len, name.s, name.len);
		if(found)
			break;
	}
	TXMLAttributes_EndRead(self);
	if(found)
		return i;
	return SLIM_XMLATTR_E_NOTFOUND;
}

slim_int
TXMLAttributes_Append(TXMLAttributes *self, TFixedString in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname, slim_split_ss *in_val)
{
	slim_int index;
	slim_bool ok;
	TXMLAttrItem new_item;
	TStringFormatCookie format;
	index = TXMLAttributes_GetIndex(self, in_uri, in_localname);
	if(index >= 0){
		return SLIM_XMLATTR_E_COLLISION;
	}
	if(in_qname->len > 0){
		new_item.fQName.off = self->fWholeStringLen;
		new_item.fQName.len = in_qname->len;
		new_item.fLocalName.off = new_item.fQName.off + (in_qname->len - in_localname->len);
		new_item.fLocalName.len = in_localname->len;
	}else if(in_localname->len > 0){
		new_item.fQName.off = new_item.fLocalName.off = self->fWholeStringLen;
		new_item.fQName.len = new_item.fLocalName.len = in_localname->len;
		in_qname = in_localname;
	}else{
		return SLIM_XMLATTR_E_INVAL;
	}
	new_item.fValue.off = new_item.fQName.off + new_item.fQName.len;
	new_item.fValue.len = in_val->len;
	TString_ContinueFormat(self->fWholeString, &format, self->fWholeStringLen);
	ok = TString_FormatSS(self->fWholeString, &format, in_qname->s, in_qname->len);
	ok = ok && TString_FormatSS(self->fWholeString, &format, in_val->s, in_val->len);
	self->fWholeStringLen = TString_EndFormat(self->fWholeString, &format);
	if(!ok)
		return SLIM_XMLATTR_E_NOMEM;
	if(in_uri)
		new_item.fURI = FixedString_NewFS(in_uri);
	else
		new_item.fURI = slim_nil;
	index = TSpecFastArray_Append(&self->fAttrList, &new_item);
	if(index < 0){
		TXMLAttrItem_Tidy(&new_item);
		TString_SpliceX(self->fWholeString, new_item.fQName.off, new_item.fQName.len + new_item.fValue.len, &self->fWholeStringLen);
		return SLIM_XMLATTR_E_NOMEM;
	}
	return index;
}

slim_bool
TXMLAttributes_Initialize(TXMLAttributes *self)
{
	slim_bool ok;
	self->fLockedString = slim_nil;
	self->fWholeString = String_NewSS(slim_nil, 0);
	self->fWholeStringLen = 0;
	if(!self->fWholeString)
		return slim_false;
	ok = TSpecFastArray_Initialize(&self->fAttrList, sizeof(TXMLAttrItem));
	if(!ok){
		TString_Delete(self->fWholeString);
		return slim_false;
	}
	return slim_true;
}

void
TXMLAttributes_Finalize(TXMLAttributes *self)
{
	slim_int i;
	if(self->fWholeString)
		TString_Delete(self->fWholeString);
	self->fWholeStringLen = 0;
	for(i=0; i<TSpecFastArray_Length(&self->fAttrList); i++){
		TXMLAttrItem *item;
		item = TSpecFastArray_LockItem(&self->fAttrList, i);
		TXMLAttrItem_Tidy(item);
		TSpecFastArray_UnlockItem(&self->fAttrList, i);
	}
	TSpecFastArray_Finalize(&self->fAttrList);
}

/* XMLReaderInput */
SLIM_API void
TXMLReaderInput_SetEncoding(TXMLReaderInput *self, slim_int in_encoding)
{
	TReaderInput_SetEncoding(&self->fBase, in_encoding);
}

SLIM_API slim_int
TXMLReaderInput_GetEncoding(TXMLReaderInput *self)
{
	return TReaderInput_Encoding(&self->fBase);
}

SLIM_API void
TXMLReaderInput_Update(TXMLReaderInput *self, slim_char *in_str, slim_int in_len, slim_bool in_EOF)
{
	TReaderInput_Expand(&self->fBase, in_str, in_len, in_EOF);
}

SLIM_API slim_bool
TXMLReaderInput_SetPublicID(TXMLReaderInput *self, slim_char *in_id, slim_int in_len)
{
	if(self->fPublicID)
		TFixedString_Delete(self->fPublicID);
	self->fPublicID = FixedString_NewSS(in_id, in_len);
	return self->fPublicID != slim_nil;
}

SLIM_API slim_bool
TXMLReaderInput_SetSystemID(TXMLReaderInput *self, slim_char *in_id, slim_int in_len)
{
	if(self->fSystemID)
		TURLString_Delete(self->fSystemID);
	self->fSystemID = URLString_NewSS(in_id, in_len);
	return self->fSystemID != slim_nil;
}

SLIM_API void
TXMLReaderInput_Initialize(TXMLReaderInput *self, slim_char *in_str, slim_int in_len, slim_int in_encoding, slim_bool in_EOF)
{
	TReaderInput_Initialize(&self->fBase, in_str, in_len, in_encoding, in_EOF);
	self->fPublicID = slim_nil;
	self->fSystemID = slim_nil;
}

SLIM_API void
TXMLReaderInput_Finalize(TXMLReaderInput *self)
{
	if(self->fPublicID)
		TFixedString_Delete(self->fPublicID);
	if(self->fSystemID)
		TURLString_Delete(self->fSystemID);
	TReaderInput_Finalize(&self->fBase);
}

/* XMLLocator */

void
XMLLocator_IncrPosition(slim_char *in_str, slim_int in_off, slim_int in_len, slim_int in_charset, slim_int *inout_line, slim_int *inout_column)
{
	slim_int eol_len, column_offset, lines, columns;
	slim_split_ss ss[2], bol;

	if(in_len < 1)
		return;

	column_offset = *inout_column;
	SLIM_SPLIT_SS_SET(ss[0], in_str + in_off, in_len);
	bol = ss[0];
	lines = 0;
	while(ss[0].len > 0){
		if(slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_EOL)){
			eol_len = 1;
			if(ss[0].s[0] == 0x0D){
				if(ss[0].len > 1 && ss[0].s[1] == 0x0A)
					eol_len = 2;
			}
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, eol_len);
			bol = ss[0];
			lines++;
			column_offset = 1;
		}
	}
	bol.len = ss[0].s - bol.s;
	columns = CharSet_StringChars(bol.s, bol.len, in_charset);

	*inout_line += lines;
	*inout_column = columns + column_offset;
}


void
XMLLocator_CalcPosition(slim_char *in_str, slim_int in_off, slim_int in_charset, slim_int *out_line, slim_int *out_column)
{
	*out_line = 1;
	*out_column = 1;

	XMLLocator_IncrPosition(in_str, 0, in_off, in_charset, out_line, out_column);
}

void
TXMLLocator_SetPublicID(TXMLLocator *self, TFixedString in_pub_id)
{
	if(self->fPublicID)
		TFixedString_Delete(self->fPublicID);
	if(in_pub_id)
		self->fPublicID = FixedString_NewFS(in_pub_id);
	else
		self->fPublicID = slim_nil;
}

void
TXMLLocator_SetSystemID(TXMLLocator *self, TURLString in_sys_id)
{
	if(self->fSystemID)
		TURLString_Delete(self->fSystemID);
	if(in_sys_id)
		self->fSystemID = URLString_NewUS(in_sys_id);
	else
		self->fSystemID = slim_nil;
}

void
TXMLLocator_IncrPositionWithInput(TXMLLocator *self, TXMLReaderInput *in_input, slim_int in_len)
{
	XMLLocator_IncrPosition(TReaderInput_String(&in_input->fBase),
				TReaderInput_Offset(&in_input->fBase),
				in_len,
				TReaderInput_Encoding(&in_input->fBase), 
				&self->fLine, &self->fColumn );
}

void
TXMLLocator_UpdateInfoByInput(TXMLLocator *self, TXMLReaderInput *in_input)
{
	XMLLocator_CalcPosition(TReaderInput_String(&in_input->fBase),
				TReaderInput_Offset(&in_input->fBase),
				TReaderInput_Encoding(&in_input->fBase), 
				&self->fLine, &self->fColumn );
	TXMLLocator_SetPublicID(self, TXMLReaderInput_GetPublicID(in_input));
	TXMLLocator_SetSystemID(self, TXMLReaderInput_GetSystemID(in_input));
}

void
TXMLLocator_Initialize(TXMLLocator *self, slim_int in_line, slim_int in_column, TFixedString in_pub_id, TURLString in_sys_id)
{
	self->fLine = SLIM_MAX(0, in_line);
	self->fColumn = SLIM_MAX(0, in_column);
	self->fPublicID = slim_nil;
	self->fSystemID = slim_nil;
	TXMLLocator_SetPublicID(self, in_pub_id);
	TXMLLocator_SetSystemID(self, in_sys_id);
}

void
TXMLLocator_Finalize(TXMLLocator *self)
{
	if(self->fPublicID)
		TFixedString_Delete(self->fPublicID);
	if(self->fSystemID)
		TURLString_Delete(self->fSystemID);
}

/* SAXParseException */

slim_int
SAXParseException_NewExceptionID(slim_int in_type, slim_opaque in_err_id, TString *out_id)
{
	TString id;
	slim_bool ok;
	TStringFormatCookie format;

	id = String_NewCS(SLIM_T("http://xml.org/sax/exception/"));
	if(!id)
		return SLIM_E_NOMEM;
	TString_ContinueFormat(id, &format, 29);
	switch(in_type){
	case SLIM_XMLERR_TYPE_GRAMMAR:
		ok = TString_FormatCS(id, &format, SLIM_T("xml/rule-"));
		ok = ok && TString_FormatInt(id, &format, (slim_int)in_err_id);
		break;
	case SLIM_XMLERR_TYPE_WELLFORMEDNESS:
		ok = TString_FormatCS(id, &format, SLIM_T("xml/wfc-"));
		ok = ok && TString_FormatCS(id, &format, (slim_char *)in_err_id);
		break;
	case SLIM_XMLERR_TYPE_VALIDITY:
		ok = TString_FormatCS(id, &format, SLIM_T("xml/vc-"));
		ok = ok && TString_FormatCS(id, &format, (slim_char *)in_err_id);
		break;
	default:
		TString_EndFormat(id, &format);
		TString_Delete(id);
		return SLIM_E_INVAL;
	}
	TString_EndFormat(id, &format);
	if(!ok){
		TString_Delete(id);
		return SLIM_E_NOMEM;
	}
	*out_id = id;
	return SLIM_E_OK;
}

SLIM_API slim_bool
TSAXParseException_Initialize(TSAXParseException *self, slim_char *in_exception_id, slim_int in_len, slim_int in_exception_type, TXMLLocator *in_locator)
{
	self->fExceptionID = String_NewSS(in_exception_id, in_len);
	if(!self->fExceptionID)
		return slim_false;
	self->fExceptionType = in_exception_type;
	TXMLLocator_Initialize(&self->fLocator, TXMLLocator_GetLineNumber(in_locator),
			       TXMLLocator_GetColumnNumber(in_locator),
			       TXMLLocator_GetPublicID(in_locator),
			       TXMLLocator_GetSystemID(in_locator));
	return slim_true;
}

SLIM_API void
TSAXParseException_Finalize(TSAXParseException *self)
{
	TString_Delete(self->fExceptionID);
	TXMLLocator_Finalize(&self->fLocator);
}

TSAXParseException *
SAXParseException_New(slim_char *in_exception_id, slim_int in_len, slim_int in_exception_type, TXMLLocator *in_locator)
{
	TSAXParseException *self;
	self = slim_memory_alloc(sizeof(TSAXParseException));
	if(!self)
		return slim_nil;
	if(!TSAXParseException_Initialize(self, in_exception_id, in_len, in_exception_type, in_locator)){
		slim_memory_free(self);
		return slim_nil;
	}
	return self;
}

void
TSAXParseException_Delete(TSAXParseException *self)
{
	TSAXParseException_Finalize(self);
	slim_memory_free(self);
}

/* NSMap */

void
TXMLReader_NSMapItem_Finalize(TXMLReader_NSMapItem *self)
{
	if(self->fPrefix)
		TFixedString_Delete(self->fPrefix);
	if(self->fURI)
		TFixedString_Delete(self->fURI);
}


/* XMLReader */

void
TXMLReader_SetSAXParseException(TXMLReader *self, TSAXParseException *in_e)
{
	if(self->fException)
		TSAXParseException_Delete(self->fException);
	self->fException = in_e;
}

void
TXMLReader_NewAndHandleSAXParseException(TXMLReader *self, slim_int in_err_type, slim_opaque in_err_id)
{
	TString id;
	slim_int err;
	TSAXParseException *exception;
	err = SAXParseException_NewExceptionID(in_err_type, in_err_id, &id);
	if(err != SLIM_E_OK){
		exception = slim_nil;
	}else{
		exception = SAXParseException_New(TString_Lock(id), TString_Length(id), in_err_type, &self->fLocator);
		TString_Unlock(id);
		TString_Delete(id);
	}
	TXMLReader_SetSAXParseException(self, exception);
	TXMLErrorHandler_FatalError(self->fErrorHandler, self->fException);
}

static slim_int
XMLReader_HandlerErrorToReaderError(slim_int in_handler_err)
{
	switch(in_handler_err){
	case SLIM_TKHNDL_E_OK:
	case SLIM_TKHNDL_E_NOTFOUND:
		return SLIM_READER_E_OK;
	case SLIM_TKHNDL_E_WOULDBLOCK:
		return SLIM_READER_E_WOULDBLOCK;
	case SLIM_TKHNDL_E_NOMEM:
		return SLIM_READER_E_NOMEM;
	case SLIM_SAXHNDL_E_PARSE:
		return SLIM_XMLREADER_E_PARSE;
	case SLIM_TKHNDL_E_GENERIC:
	default:
		return SLIM_READER_E_GENERIC;
	}
}

/* NSMap */
static slim_pix TXMLReader_CurrentElementPix(TXMLReader *self);
static TFixedString TXMLReader_FindURIOfPrefix(TXMLReader *self, slim_split_ss *in_prefix, slim_bool in_is_strict_mode, slim_pix *out_pix);

static slim_pix 
TXMLReader_NewNSMapItem(TXMLReader *self, slim_split_ss *in_prefix, slim_split_ss *in_uri, slim_pix in_elem_pix, slim_bool in_is_strict_mode)
{
	TXMLReader_NSMapItem *item;
	slim_pix pix, prev_pix;
	slim_bool ok;

	pix = TTree_ZeroNewItem(&self->fTree, sizeof(TXMLReader_NSMapItem));
	if(!pix)
		return slim_pix_nil;

	if(in_is_strict_mode ? slim_ss_streq_ss(in_prefix->s, in_prefix->len, SLIM_T("xml"), 3) : slim_ss_istreq_ss(in_prefix->s, in_prefix->len, SLIM_T("xml"), 3))
		prev_pix = slim_pix_nil;
	else
		TXMLReader_FindURIOfPrefix(self, in_prefix, in_is_strict_mode, &prev_pix);
	item = TTree_LockItem(&self->fTree, pix);
	item->fOverridingItem = prev_pix;
	item->fOverriddenItem = slim_pix_nil;
	item->fURI = FixedString_NewSS(in_uri->s, in_uri->len);
	ok = slim_false;
	if(item->fURI){
		item->fPrefix = FixedString_NewSS(in_prefix->s, in_prefix->len);
		if(item->fPrefix)
			ok = slim_true;
		else
			TFixedString_Delete(item->fURI);
	}
	TTree_UnlockItem(&self->fTree, pix);
	if(!ok){
		TTree_Remove(&self->fTree, pix);
		return slim_pix_nil;
	}

	if(prev_pix){
		item = TTree_LocateItem(&self->fTree, prev_pix);
		item->fOverriddenItem = pix;
		TTree_UnlocateItem(&self->fTree, prev_pix);
	}
	TTree_ChainChildLast(&self->fTree, in_elem_pix, pix);
	return pix;
}

static void
TXMLReader_DeleteNSMapItem(TXMLReader *self, slim_pix in_pix)
{
	TXMLReader_NSMapItem *item, *prev_item;

	TTree_Unchain(&self->fTree, in_pix);
	item = TTree_LockItem(&self->fTree, in_pix);
	if(item->fOverridingItem){
		prev_item = TTree_LocateItem(&self->fTree, item->fOverridingItem);
		SLIM_ASSERT(prev_item->fOverriddenItem == in_pix);
		prev_item->fOverriddenItem = slim_pix_nil;
		TTree_UnlocateItem(&self->fTree, item->fOverridingItem);
	}
	TXMLReader_NSMapItem_Finalize(item);
	TTree_UnlockItem(&self->fTree, in_pix);
	TTree_Remove(&self->fTree, in_pix);
}

static slim_int
TXMLReader_StartPrefixMapping(TXMLReader *self, slim_split_ss *in_prefix, slim_split_ss *in_uri, slim_bool in_is_strict_mode)
{
	slim_int err;
	slim_pix pix, elem_pix;

	if(in_is_strict_mode ? slim_ss_prefix_ss(in_prefix->s, in_prefix->len, SLIM_SS("xml")) : slim_ss_iprefix_ss(in_prefix->s, in_prefix->len, SLIM_SS("xml"))){
		/* Ugh! fatal error? */
		return SLIM_READER_E_OK;
	}

	elem_pix = TXMLReader_CurrentElementPix(self);
	if(!elem_pix)
		return SLIM_READER_E_GENERIC;
	pix = TXMLReader_NewNSMapItem(self, in_prefix, in_uri, elem_pix, in_is_strict_mode);
	if(!pix)
		return SLIM_READER_E_NOMEM;
	err = TXMLContentHandler_StartPrefixMapping(self->fContentHandler, in_prefix, in_uri, in_is_strict_mode);
	return XMLReader_HandlerErrorToReaderError(err);
}

static slim_int
TXMLReader_EndPrefixMapping(TXMLReader *self)
{
	slim_pix elem_pix, pix, next;
	slim_int err;
	TXMLReader_NSMapItem *item;
	slim_split_ss prefix;

	elem_pix = TXMLReader_CurrentElementPix(self);
	if(!elem_pix)
		return SLIM_READER_E_GENERIC;
	pix = TTree_FirstChild(&self->fTree, elem_pix);
	while(pix){
		next = TTree_Next(&self->fTree, pix);
		item = TTree_LockItem(&self->fTree, pix);
		SLIM_SPLIT_SS_SET(prefix, TFixedString_Lock(item->fPrefix), TFixedString_Length(item->fPrefix));
		err = TXMLContentHandler_EndPrefixMapping(self->fContentHandler, &prefix);
		TFixedString_Unlock(item->fPrefix);
		TTree_UnlockItem(&self->fTree, pix);
		TXMLReader_DeleteNSMapItem(self, pix);
		if(err != SLIM_TKHNDL_E_OK)
			return XMLReader_HandlerErrorToReaderError(err);
		pix = next;
	}
	return SLIM_READER_E_OK;
}

static TFixedString
TXMLReader_FindURIOfPrefix(TXMLReader *self, slim_split_ss *in_prefix, slim_bool in_is_strict_mode, slim_pix *out_pix)
{
	slim_pix elem_pix, pix;
	TXMLReader_NSMapItem *item;
	TFixedString uri = slim_nil;

	if(in_is_strict_mode ? slim_ss_streq_ss(in_prefix->s, in_prefix->len, SLIM_T("xml"), 3) : slim_ss_istreq_ss(in_prefix->s, in_prefix->len, SLIM_T("xml"), 3)){
		pix = self->fNSMapOfxml;
		item = TTree_LocateItem(&self->fTree, pix);
		uri = item->fURI;
		TTree_UnlocateItem(&self->fTree, pix);
		goto found;
	}

	pix = slim_pix_nil;
	elem_pix = TTree_FirstChild(&self->fTree, self->fElementStackRoot);
	while(elem_pix){
		pix = TTree_FirstChild(&self->fTree, elem_pix);
		while(pix){
			item = TTree_LocateItem(&self->fTree, pix);
			if(in_is_strict_mode ? TFixedString_EqualSS(item->fPrefix, in_prefix->s, in_prefix->len) : TFixedString_IEqualSS(item->fPrefix, in_prefix->s, in_prefix->len)){
				uri = item->fURI;
			}
			TTree_UnlocateItem(&self->fTree, pix);
			if(uri)
				goto found;
			pix = TTree_Next(&self->fTree, pix);
		}
		elem_pix = TTree_Next(&self->fTree, elem_pix);
	}
found:
	if(out_pix)
		*out_pix = pix;
	return uri;
}

/* ElemStack */

slim_int
TXMLReader_IncrDecrElementStackDepth(TXMLReader *self, slim_int in_which)
{
	slim_int depth;
	TXMLReader_ElementStackRoot *root;
	root = TTree_LocateItem(&self->fTree, self->fElementStackRoot);
	if(in_which != 0)
		root->fDepth += in_which > 0 ? 1 : -1;
	SLIM_ASSERT(root->fDepth >= 0);
	root->fDepth = SLIM_MAX(0, root->fDepth);
	depth = root->fDepth;
	TTree_UnlocateItem(&self->fTree, self->fElementStackRoot);
	return depth;
}

static slim_pix
TXMLReader_CurrentElementPix(TXMLReader *self)
{
	return TTree_FirstChild(&self->fTree, self->fElementStackRoot);
}

TFixedString
TXMLReader_CurrentElementQName(TXMLReader *self)
{
	TFixedString fs;
	TXMLReader_ElementStackItem *item;
	slim_pix pix;

	pix = TXMLReader_CurrentElementPix(self);
	if(!pix)
		return slim_nil;
	item = TTree_LocateItem(&self->fTree, pix);
	fs = item->fQName;
	TTree_UnlocateItem(&self->fTree, pix);
	return fs;

}

slim_bool
TXMLReader_PushElement(TXMLReader *self, slim_char *in_qname, slim_int in_len)
{
	slim_pix pix;
	TFixedString qname;
	TXMLReader_ElementStackItem *item;

	pix = TTree_NewItem(&self->fTree, sizeof(TXMLReader_ElementStackItem));
	if(!pix)
		return slim_false;
	qname = FixedString_NewSS(in_qname, in_len);
	if(!qname){
		TTree_Remove(&self->fTree, pix);
		return slim_false;
	}
	item = TTree_LocateItem(&self->fTree, pix);
	item->fQName = qname;
	TTree_UnlocateItem(&self->fTree, pix);
	TXMLReader_IncrElementStackDepth(self);
	TTree_ChainChildFirst(&self->fTree, self->fElementStackRoot, pix);
	return slim_true;
}

static slim_bool
TXMLReader_DoesElementTypeMatch(TXMLReader *self, slim_char *in_qname, slim_int in_len, slim_bool in_is_strict_mode)
{
	slim_pix pix;
	slim_bool match;
	TXMLReader_ElementStackItem *item;
	pix = TXMLReader_CurrentElementPix(self);
	if(!pix)
		return slim_false;
	item = TTree_LocateItem(&self->fTree, pix);
	match = (in_is_strict_mode ? TFixedString_EqualSS(item->fQName, in_qname, in_len) : TFixedString_IEqualSS(item->fQName, in_qname, in_len));
	TTree_UnlocateItem(&self->fTree, pix);
	return match;
}

void
TXMLReader_PopElement(TXMLReader *self)
{
	slim_pix pix, nsmap, next;
	TXMLReader_ElementStackItem *item;

	pix = TXMLReader_CurrentElementPix(self);
	if(!pix)
		return;
	nsmap = TTree_FirstChild(&self->fTree, pix);
	while(nsmap){
		next = TTree_Next(&self->fTree, nsmap);
		TXMLReader_DeleteNSMapItem(self, nsmap);
		nsmap = next;
	}
	item = TTree_LockItem(&self->fTree, pix);
	TXMLReader_ElementStackItem_Finalize(item);
	TTree_UnlockItem(&self->fTree, pix);
	TTree_Remove(&self->fTree, pix);
	TXMLReader_DecrElementStackDepth(self);
}

/* NOTE: out_uri is read-only, should not be freed. */
void
TXMLReader_ParseQName(TXMLReader *self, slim_char *in_s, slim_int in_len, slim_bool in_is_strict_mode,
					  TFixedString *out_uri, slim_split_ss *out_localname)
{
	TXMLReader_NSMapItem *item;
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if (slim_splboth_char(ss, SLIM_C(':'))) {
		*out_localname = ss[0];
		*out_uri = TXMLReader_FindURIOfPrefix(self, &ss[1], in_is_strict_mode, slim_nil);
	} else {
		/* default namespace */
		*out_localname = ss[1];
		ss[1].len = 0;
		*out_uri = TXMLReader_FindURIOfPrefix(self, &ss[1], in_is_strict_mode, slim_nil);
		if (*out_uri == slim_nil) {
			item = TTree_LocateItem(&self->fTree, self->fEmptyNSMap);
			*out_uri = item->fURI;	/* empty FixedString */
			TTree_UnlocateItem(&self->fTree, self->fEmptyNSMap);
		}
	}
}

/* NOTE: out_uri is read-only, should not be freed. */
void
TXMLReader_ParseAttrQName(TXMLReader *self, slim_char *in_s, slim_int in_len, slim_bool in_is_strict_mode,
						  TFixedString *out_uri, slim_split_ss *out_localname)
{
	TXMLReader_NSMapItem *item;
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if (slim_splboth_char(ss, SLIM_C(':'))) {
		/* global attribute */
		*out_localname = ss[0];
		*out_uri = TXMLReader_FindURIOfPrefix(self, &ss[1], in_is_strict_mode, slim_nil);
	} else {
		/* local attribute */
		*out_localname = ss[1];
		item = TTree_LocateItem(&self->fTree, self->fEmptyNSMap);
		*out_uri = item->fURI;	/* empty FixedString */
		TTree_UnlocateItem(&self->fTree, self->fEmptyNSMap);
	}
}

SLIM_API slim_int
TXMLReader_ParseOne(TXMLReader *self, TXMLReaderInput *inout_input)
{
	if(self->fClass->fParseOne)
		return (*self->fClass->fParseOne)(self, inout_input);
	return SLIM_READER_E_GENERIC;
}

SLIM_API slim_int
TXMLReader_Parse(TXMLReader *self, TXMLReaderInput *inout_input, slim_int in_max_stay)
{
	slim_int result, start;
	slim_bool need_continue;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_int loop = 0;
#endif

	start = slimGetTickCount();
	need_continue = (in_max_stay != 0);
	do {
		result = TXMLReader_ParseOne(self, inout_input);
		if(result != SLIM_XMLREADER_E_CONTINUE)
			return result;
		if (in_max_stay > 0) {
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
			if (loop++ & SLIM_TICKYIELD_MASK)
				continue;
#endif
			need_continue = ((slimGetTickCount() - start) < in_max_stay);
		}
	} while (need_continue);

	return SLIM_READER_E_WOULDBLOCK;
}

#define slim_xmlreader_setgetfeature(self, ss, ID, member, set, get) {\
	if(slim_ss_streq_cs((ss)->s, (ss)->len, (ID))){\
		if((get))\
			*(get) = (self)-> member;\
		else\
			(self)-> member = (set);\
		return SLIM_READER_E_OK;\
	}\
}

#define slim_xmlreader_setgetproperty(self, ss, ID, member, set, get, type) {\
	if(slim_ss_streq_cs((ss)->s, (ss)->len, (ID))){\
		if((get))\
			*(get) = (slim_opaque)(self)-> member;\
		else\
			(self)-> member = (type)(set);\
		return SLIM_READER_E_OK;\
	}\
}

slim_int
TXMLReader_SetGetStdFeature(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_bool in_enable, slim_bool *out_enabled)
{
	slim_split_ss ss;
	SLIM_SPLIT_SS_SET(ss, in_name, in_len);
	if(!slim_ss_prefix_ss(ss.s, ss.len, SLIM_SS("http://xml.org/sax/features/")))
		return SLIM_XMLREADER_E_NOT_RECOGNIZED;
	SLIM_SS_FORWARD(ss.s, ss.len, 28);
	slim_xmlreader_setgetfeature(&self->fStdFeature, &ss, SLIM_T("is-standalone"), fStandAlone, in_enable, out_enabled);
	slim_xmlreader_setgetfeature(&self->fStdFeature, &ss, SLIM_T("lexical-handler/parameter-entities"), fLexHNDL_PEntity, in_enable, out_enabled);
	slim_xmlreader_setgetfeature(&self->fStdFeature, &ss, SLIM_T("namespaces"), fNameSpaces, in_enable, out_enabled);
	slim_xmlreader_setgetfeature(&self->fStdFeature, &ss, SLIM_T("namespace-prefixes"), fNameSpacePrefixes, in_enable, out_enabled);
	slim_xmlreader_setgetfeature(&self->fStdFeature, &ss, SLIM_T("validation"), fValidation, in_enable, out_enabled);
	return SLIM_XMLREADER_E_NOT_SUPPORTED;
}


slim_int
TXMLReader_SetGetStdProperty(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_opaque in_data, slim_opaque *out_data)
{
	slim_split_ss ss;
	SLIM_SPLIT_SS_SET(ss, in_name, in_len);
	if(!slim_ss_prefix_ss(ss.s, ss.len, SLIM_SS("http://xml.org/sax/properties/")))
		return SLIM_XMLREADER_E_NOT_RECOGNIZED;
	SLIM_SS_FORWARD(ss.s, ss.len, 30);
	slim_xmlreader_setgetproperty(&self->fStdProperty, &ss, SLIM_T("decl-handler"), fDeclHandler, in_data, out_data, TXMLDeclHandler *);
	slim_xmlreader_setgetproperty(&self->fStdProperty, &ss, SLIM_T("lexical-handler"), fLexicalHandler, in_data, out_data, TXMLLexicalHandler *);
	return SLIM_XMLREADER_E_NOT_SUPPORTED;
}

slim_int
TXMLReader_SetGetACSFeature(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_bool in_enable, slim_bool *out_enabled)
{
	slim_split_ss ss;
	SLIM_SPLIT_SS_SET(ss, in_name, in_len);
	if(!slim_ss_prefix_ss(ss.s, ss.len, SLIM_SS("http://access.co.jp/sax/features/")))
		return SLIM_XMLREADER_E_NOT_RECOGNIZED;
	SLIM_SS_FORWARD(ss.s, ss.len, 33);
	slim_xmlreader_setgetfeature(&self->fACSFeature, &ss, SLIM_T("wbxml"), fWBXML, in_enable, out_enabled);
	slim_xmlreader_setgetfeature(&self->fACSFeature, &ss, SLIM_T("ignore-grammer-error"), fIgnoreGrammerError, in_enable, out_enabled);
	slim_xmlreader_setgetfeature(&self->fACSFeature, &ss, SLIM_T("permit-invalid-reference"), fPermitInvalidReference, in_enable, out_enabled);
	slim_xmlreader_setgetfeature(&self->fACSFeature, &ss, SLIM_T("resolve-internal-entity"), fResolveInternalEntity, in_enable, out_enabled);
	return SLIM_XMLREADER_E_NOT_SUPPORTED;
}


slim_int
TXMLReader_SetGetACSProperty(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_opaque in_data, slim_opaque *out_data)
{
	slim_split_ss ss;
	SLIM_SPLIT_SS_SET(ss, in_name, in_len);
	if(!slim_ss_prefix_ss(ss.s, ss.len, SLIM_SS("http://access.co.jp/sax/properties/")))
		return SLIM_XMLREADER_E_NOT_RECOGNIZED;
	SLIM_SS_FORWARD(ss.s, ss.len, 35);
	slim_xmlreader_setgetproperty(&self->fACSProperty, &ss, SLIM_T("callbacks"), fCallbacks, in_data, out_data, TXMLReaderCallbacks *);
	slim_xmlreader_setgetproperty(&self->fACSProperty, &ss, SLIM_T("cdata-formatter"), fCDATAFormatter, in_data, out_data, TCDATAFormatter *);
	return SLIM_XMLREADER_E_NOT_SUPPORTED;
}

SLIM_API slim_int
TXMLReader_SetFeature(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_bool in_enable)
{
	slim_int err;
	err = TXMLReader_SetGetStdFeature(self, in_name, in_len, in_enable, slim_nil);
	if(err == SLIM_READER_E_OK)
		return SLIM_READER_E_OK;
	err = TXMLReader_SetGetACSFeature(self, in_name, in_len, in_enable, slim_nil);
	if(err == SLIM_READER_E_OK)
		return SLIM_READER_E_OK;
	if(self->fClass->fSetFeature)
		return (*self->fClass->fSetFeature)(self, in_name, in_len, in_enable);
	return err;
}

SLIM_API slim_int
TXMLReader_GetFeature(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_bool *out_enabled)
{
	slim_int err;
	slim_bool enabled;
	if(!out_enabled)
		out_enabled = &enabled;
	err = TXMLReader_SetGetStdFeature(self, in_name, in_len, slim_false, out_enabled);
	if(err == SLIM_READER_E_OK)
		return SLIM_READER_E_OK;
	err = TXMLReader_SetGetACSFeature(self, in_name, in_len, slim_false, out_enabled);
	if(err == SLIM_READER_E_OK)
		return SLIM_READER_E_OK;
	if(self->fClass->fSetFeature)
		return (*self->fClass->fGetFeature)(self, in_name, in_len, out_enabled);
	return err;
	
}

SLIM_API slim_int
TXMLReader_SetProperty(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_opaque in_data)
{
	slim_int err;
	err = TXMLReader_SetGetStdProperty(self, in_name, in_len, in_data, slim_nil);
	if(err == SLIM_READER_E_OK)
		return SLIM_READER_E_OK;
	err = TXMLReader_SetGetACSProperty(self, in_name, in_len, in_data, slim_nil);
	if (err == SLIM_READER_E_OK) {
		if (slim_ss_streq_cs(in_name, in_len, SLIM_T("http://access.co.jp/sax/properties/cdata-formatter")) ) {
			if (!TCDATAFormatter_InitEntityResolver((TCDATAFormatter *)in_data)) {
				/* Unset the property. */
				TXMLReader_SetGetACSProperty(self, in_name, in_len, slim_nil, slim_nil);
				return SLIM_READER_E_NOMEM;
			}
		}
		return SLIM_READER_E_OK;
	}
	if(self->fClass->fSetProperty)
		return (*self->fClass->fSetProperty)(self, in_name, in_len, in_data);
	return err;
}

SLIM_API slim_int
TXMLReader_GetProperty(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_opaque *out_data)
{
	slim_int err;
	slim_opaque data;
	if(!out_data)
		out_data = &data;
	err = TXMLReader_SetGetStdProperty(self, in_name, in_len, slim_nil, out_data);
	if(err == SLIM_READER_E_OK)
		return SLIM_READER_E_OK;
	err = TXMLReader_SetGetACSProperty(self, in_name, in_len, slim_nil, out_data);
	if(err == SLIM_READER_E_OK)
		return SLIM_READER_E_OK;
	if(self->fClass->fSetProperty)
		return (*self->fClass->fGetProperty)(self, in_name, in_len, out_data);
	return err;
}

static void
TXMLReader_StdFeature_Reset(TXMLReader_StdFeature *self)
{
	self->fStandAlone = slim_false;
	self->fNameSpaces = slim_false;
	self->fNameSpacePrefixes = slim_true;
	self->fValidation = slim_false;
	self->fLexHNDL_PEntity = slim_false;
}

static void
TXMLReader_StdProperty_Reset(TXMLReader_StdProperty *self)
{
	self->fDeclHandler = slim_nil;
	self->fLexicalHandler = slim_nil;
}

static void
TXMLReader_ACSFeature_Reset(TXMLReader_ACSFeature *self)
{
	self->fWBXML = slim_false;
	self->fIgnoreGrammerError = slim_false;
	self->fPermitInvalidReference = slim_false;
	self->fResolveInternalEntity = slim_true;
}

static void
TXMLReader_ACSProperty_Reset(TXMLReader_ACSProperty *self)
{
	self->fCallbacks = slim_nil;
	self->fCDATAFormatter = slim_nil;
}

#define TXMLReader_GetACSProperty_Callbacks(self) ((self)->fACSProperty.fCallbacks)
void
TXMLReader_NotifyEncoding(TXMLReader *self, slim_int in_charset)
{
	TXMLReaderCallbacks *callbacks = TXMLReader_GetACSProperty_Callbacks(self);
	if(callbacks && callbacks->fNotifyEncoding)
		(*callbacks->fNotifyEncoding)(callbacks, in_charset);
}

#define TXMLReader_GetACSProperty_CDATAFormatter(self) ((self)->fACSProperty.fCDATAFormatter)

static slim_int
TXMLReader_FormatCDATA(TXMLReader *self, slim_char *out_buf, slim_char *in_s, slim_int in_len, slim_int in_to_charset, slim_int in_from_charset, slim_int in_case)
{
	TCDATAFormatter *formatter = TXMLReader_GetACSProperty_CDATAFormatter(self);
	if(!formatter)
		formatter = &self->fCDATAFormatter;

	return TCDATAFormatter_FormatByCase(formatter, out_buf, in_s, in_len, in_to_charset, in_from_charset, in_case);
}

slim_int
TXMLReader_ConvertUnicode(TXMLReader *self, slim_char *out_buf, slim_int in_unicode, slim_int in_charset, slim_int in_case)
{
	TCDATAFormatter *formatter = TXMLReader_GetACSProperty_CDATAFormatter(self);

	if(!formatter)
		formatter = &self->fCDATAFormatter;

	return TCDATAFormatter_ConvertUnicodeByCase(formatter, out_buf, in_unicode, in_charset, in_case);
}

static slim_int
TXMLReader_ResolveReference(TXMLReader *self, slim_char *out_buf, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_case)
{
	TCDATAFormatter *formatter = TXMLReader_GetACSProperty_CDATAFormatter(self);

	if(!formatter)
		formatter = &self->fCDATAFormatter;

	return TCDATAFormatter_ResolveReferenceByCase(formatter, out_buf, in_s, in_len, slim_true, in_charset, in_case);
}

static slim_int
TXMLReader_HandleReference(TXMLReader *self, TxxMLTokenizer *in_tokenizer, TxxToken *in_token, TReaderInput *in_reader_input, slim_char *out_buf, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_case)
{
	TXMLReaderCallbacks *callbacks = TXMLReader_GetACSProperty_Callbacks(self);
	slim_int len, result;
	slim_bool post_ignorable;
	slim_split_ss ss[2];

	if(callbacks && callbacks->fHandleReferenceProc)
		return (*callbacks->fHandleReferenceProc)(callbacks, out_buf, in_s, in_len, in_charset, in_case);
	len = TXMLReader_ResolveReference(self, out_buf, in_s, in_len, in_charset, in_case);
	SLIM_ASSERT(len <= SLIM_XMLREADER_RESOLVE_REF_BUF_LEN);
	
	result = TXMLReader_HandleToken_HandleLeadingSpace(self, out_buf, len, &ss[0]);
	if(result != SLIM_TKHNDL_E_OK){
		return result;
	}
	post_ignorable = XMLReader_HandleToken_VerifyTrailingSpace(in_tokenizer, in_token, in_reader_input, ss);
	TXMLReader_HandleToken_VerifyBeforeAfterRoot(self, &result);
	if(result != SLIM_TKHNDL_E_OK){
		return result;
	}	
	if(ss[0].len > 0){
		result = TXMLContentHandler_Characters(self->fContentHandler, ss[0].s, 0, ss[0].len);
		if(result != SLIM_TKHNDL_E_OK)
			return result;
		else
			TXMLReader_SetState(self, SLIM_XML_SAX_STATE_Content);
	}
	if(post_ignorable && ss[1].len > 0){
		result = TXMLContentHandler_IgnorableWhitespace(self->fContentHandler, ss[1].s, 0, ss[1].len);
	}
	return result;
}

static void
TXMLReader_TidyTree(TXMLReader *self)
{
	slim_int i, depth;

	depth = TXMLReader_ElementStackDepth(self);
	for(i=0; i <= depth; i++){
		TXMLReader_PopElement(self);
	}
	if(self->fNSMapOfxml)
		TXMLReader_DeleteNSMapItem(self, self->fNSMapOfxml);
	if(self->fEmptyNSMap)
		TXMLReader_DeleteNSMapItem(self, self->fEmptyNSMap);
	TTree_Finalize(&self->fTree);
}

slim_bool
TXMLReader_Init(TXMLReader *self, TXMLReaderClass *in_class, slim_opaque in_user_data)
{
	slim_split_ss prefix_ss, uri_ss;
	/* Does not know the mode at this moment. */
	/* It is okay to set to strict mode since lower case string is used in this function. */
	slim_bool is_strict_mode = slim_true;

	self->fClass = in_class;
	self->fElementStackRoot = self->fEmptyNSMap = self->fNSMapOfxml = slim_pix_nil;
	self->fUserData = in_user_data;
	self->fFlag = SLIM_FLAG_NONE;
	self->fErrorHandler = slim_nil;
	self->fDTDHandler = slim_nil;
	self->fContentHandler = slim_nil;
	self->fException = slim_nil;
	TXMLLocator_Initialize(&self->fLocator, 0, 0, slim_nil, slim_nil);
	TXMLReader_StdFeature_Reset(&self->fStdFeature);
	TXMLReader_StdProperty_Reset(&self->fStdProperty);
	TXMLReader_ACSFeature_Reset(&self->fACSFeature);
	TXMLReader_ACSProperty_Reset(&self->fACSProperty);
	TCDATAFormatter_Init(&self->fCDATAFormatter, &self->fClass->fCDATAFormatterClass, (slim_opaque)self);
	if (!TCDATAFormatter_InitEntityResolver(&self->fCDATAFormatter))
		return slim_false;

	if (!TTree_Initialize(&self->fTree)) {
		TCDATAFormatter_TidyEntityResolver(&self->fCDATAFormatter);
		return slim_false;
	}
	self->fElementStackRoot = TTree_ZeroNewItem(&self->fTree, sizeof(TXMLReader_ElementStackRoot));
	if (!self->fElementStackRoot) {
		TCDATAFormatter_TidyEntityResolver(&self->fCDATAFormatter);
		return slim_false;
	}

	SLIM_SPLIT_SS_SET(prefix_ss, SLIM_T(""), 0);
	SLIM_SPLIT_SS_SET(uri_ss, SLIM_T(""), 0);
	self->fEmptyNSMap = TXMLReader_NewNSMapItem(self, &prefix_ss, &uri_ss, self->fElementStackRoot, is_strict_mode);
	if (!self->fEmptyNSMap){
		TCDATAFormatter_TidyEntityResolver(&self->fCDATAFormatter);
		goto err_exit;
	}
	TTree_Unchain(&self->fTree, self->fEmptyNSMap);

	SLIM_SPLIT_SS_SET(prefix_ss, SLIM_T("xml"), 3);
	SLIM_SPLIT_SS_SET(uri_ss, SLIM_T("http://www.w3.org/XML/1998/namespace"), 36);
	self->fNSMapOfxml = TXMLReader_NewNSMapItem(self, &prefix_ss, &uri_ss, self->fElementStackRoot, is_strict_mode);
	if (!self->fNSMapOfxml){
		TCDATAFormatter_TidyEntityResolver(&self->fCDATAFormatter);
		goto err_exit;
	}
	TTree_Unchain(&self->fTree, self->fNSMapOfxml);

	return slim_true;

err_exit:
	TXMLReader_TidyTree(self);
	return slim_false;
}

void
TXMLReader_Super_Tidy(TXMLReader *self)
{
	TCDATAFormatter *fmt = TXMLReader_GetACSProperty_CDATAFormatter(self);
	if (fmt) {
		TCDATAFormatter_TidyEntityResolver(fmt);
	}
	if(self->fException)
		TSAXParseException_Delete(self->fException);
	TCDATAFormatter_TidyEntityResolver(&self->fCDATAFormatter);
	TCDATAFormatter_Tidy(&self->fCDATAFormatter);
	TXMLLocator_Finalize(&self->fLocator);
	TXMLReader_TidyTree(self);
}

SLIM_API void
TXMLReader_Tidy(TXMLReader *self)
{
	if(self->fClass->fTidy)
		(*self->fClass->fTidy)(self);
	TXMLReader_Super_Tidy(self);
}


void
XMLReader_Initialize(TXMLReaderClass *in_class, XMLReader_TidyProc in_tidy, XMLReader_ParseOneProc in_parseone)
{
	in_class->fTidy = in_tidy;
	in_class->fParseOne = in_parseone;
	in_class->fSetFeature = slim_nil;
	in_class->fGetFeature = slim_nil;
	in_class->fSetProperty = slim_nil;
	in_class->fGetProperty = slim_nil;
	CDATAFormatter_Initialize(&in_class->fCDATAFormatterClass, slim_nil);
}

void
XMLReader_Finalize(TXMLReaderClass *in_class)
{
	CDATAFormatter_Finalize(&in_class->fCDATAFormatterClass);
}

/*
	TXMLReader_HandleToken_HandleLeadingSpace performs the following operations:
	- remove leading white spaces from in_str
	- write the leading white spaces to the outline tree according to the specification.
	in argument:	self, XML Reader
					in_str, text string
					in_len, length of in_str
	out argument:
					out_ss, out_ss[0] holds the text string after leading white spaces are removed.
						out_ss[1] is not to be used.
	return value:	SLIM_TKHNDL_E_OK, continue processing the text
					!SLIM_TKHNDL_E_OK, don't continue processing the text
*/
slim_int
TXMLReader_HandleToken_HandleLeadingSpace(TXMLReader *self, slim_char *in_str, slim_int in_len, slim_split_ss *out_ss)
{
	slim_int result, state;
	slim_split_ss ss[2];

	state = TXMLReader_State(self);
	SLIM_SPLIT_SS_SET(ss[0], in_str, in_len);

	if(state == SLIM_XML_SAX_STATE_StartTag || state == SLIM_XML_SAX_STATE_BeforeRoot || state == SLIM_XML_SAX_STATE_AfterRoot){
		slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_WHITE);
		if(ss[1].len > 0){
			result = TXMLContentHandler_IgnorableWhitespace(self->fContentHandler, ss[1].s, 0, ss[1].len);
			if(result != SLIM_TKHNDL_E_OK){
				return result;
			}
		}
	}
	SLIM_SPLIT_SS_SET(*out_ss, ss[0].s, ss[0].len);
	return SLIM_TKHNDL_E_OK;
}

/*
	XMLReader_HandleToken_VerifyTrailingSpace performs the following operations:
	- remove the trailing white spaces from the text string supplied by the calling function.
	- save the trailing white spaces so that the calling function can decide if trailing
	white spaces are needed according to specification.
	in argument:	in_tokenizer, pointer to the tokenizer
					in_token, pointer to the token in concern
					in_reader_input, pointer to the Reader Input
					inout_ss, inout_ss[0] holds the text string after leading white spaces are removed.
	out argument:
					inout_ss, inout_ss[0] holds the text string after trailing white spaces are removed.
						inout_ss[1] holds the trailing white spaces removed from inout_ss[0].
	return value:	slim_false, trailing white spaces do not exist.
					!slim_false, trailing white spaces exist. inout_ss[1] contains the trailing white spaces.
*/
slim_bool
XMLReader_HandleToken_VerifyTrailingSpace(TxxMLTokenizer *in_tokenizer, TxxToken *in_token, TReaderInput *in_reader_input, slim_split_ss *inout_ss)
{
	slim_int err;
	slim_bool post_ignorable = slim_false;
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], inout_ss[0].s, inout_ss[0].len);

	if(ss[0].len > 0 && slim_iswhite(ss[0].s[ss[0].len -1])){
		slim_int saved_offset, offset;
		TxxMLToken work_token;
		offset = TxxToken_ReadLen(in_token, in_reader_input);
		saved_offset = TReaderInput_Offset(in_reader_input);
		TReaderInput_Seek(in_reader_input, offset, SLIM_SEEK_CUR);
		err = TxxMLTokenizer_PeekNextToken(in_tokenizer, in_reader_input, &work_token);
		TReaderInput_Seek(in_reader_input, saved_offset, SLIM_SEEK_SET);
		if(err == SLIM_TKNZ_E_DETERMINED && work_token.fBase.fType == SLIM_xxMLTOKEN_TYPE_EndTag){
			slim_rsplbefore_span_ctype(ss, SLIM_CLIB_CTYPE_WHITE);
			SLIM_SPLIT_SS_SET(inout_ss[1], ss[1].s, ss[1].len);
			post_ignorable = slim_true;
		}
	}
	SLIM_SPLIT_SS_SET(inout_ss[0], ss[0].s, ss[0].len);
	return post_ignorable;
}

/*
	TXMLReader_HandleToken_VerifyBeforeAfterRoot performs the following operations:
	- handle text characters before and after the root element
	in argument:	self, XML Reader
	out argument:	out_result, pointer to the error code that is needed by the calling function
	return value:	slim_false, don't continue processing the text
					!slim_false, continue processing the text
*/
slim_bool
TXMLReader_HandleToken_VerifyBeforeAfterRoot(TXMLReader *self, slim_int *out_result)
{
	slim_int state;

	state = TXMLReader_State(self);
	if(state == SLIM_XML_SAX_STATE_BeforeRoot || state == SLIM_XML_SAX_STATE_AfterRoot){
		if(!TXMLReader_DoesIgnoreGrammerError(self)){
			TXMLReader_NewAndHandleSAXParseException(self, SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Document);
			*out_result = SLIM_SAXHNDL_E_PARSE;
		}else{
			SLIM_DP(("** avoid unexpected text error **"));
			*out_result = SLIM_TKHNDL_E_OK;
		}
		return slim_false;
	}
	*out_result = SLIM_TKHNDL_E_OK;
	return slim_true;
}

/* Tokenizer based XMLReader */

slim_int
TXMLTokenizeModule_ParseOne(TXMLTokenizeModule *self, TXMLReaderInput *inout_input)
{
	slim_int tokenizer_result, handler_result, read_len, result;
	TXMLReader *reader = (TXMLReader *)self->fUserData;
	TTokenizer *tokenizer = self->fTokenizer;
	TxxToken *token;

	if(!tokenizer)
		return SLIM_READER_E_GENERIC;

	if(TXMLReader_State(reader) == SLIM_XML_SAX_STATE_NONE){
		TXMLLocator_UpdateInfoByInput(&reader->fLocator, inout_input);
		TXMLContentHandler_SetDocumentLocator(reader->fContentHandler, &reader->fLocator);
		handler_result = TXMLContentHandler_StartDocument(reader->fContentHandler);
		result = XMLReader_HandlerErrorToReaderError(handler_result);
		if(result != SLIM_READER_E_OK)
			return result;
		TXMLReader_SetState(reader, SLIM_XML_SAX_STATE_BeforeRoot);
		return SLIM_XMLREADER_E_CONTINUE;
	}
			
	if( TReaderInput_Remain(&inout_input->fBase) < 1 ){
		if( TReaderInput_HasEOF(&inout_input->fBase) ){
			if(TXMLReader_ElementStackDepth(reader) > 0){
				if (!TXMLReader_DoesIgnoreGrammerError(reader)) {
					TXMLReader_NewAndHandleSAXParseException(reader, SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Element);
					return SLIM_XMLREADER_E_PARSE;
				} else {
					SLIM_DP(("** avoid unexpected EOF error **"));
				}
			}
			handler_result = TXMLContentHandler_EndDocument(reader->fContentHandler);
			result = XMLReader_HandlerErrorToReaderError(handler_result);
			if(result != SLIM_READER_E_OK)
				return result;
			TXMLReader_SetState(reader, SLIM_XML_SAX_STATE_EOF);
			return SLIM_READER_E_EOF;
		}else{
			return SLIM_READER_E_WOULDBLOCK;
		}
	}

	TTokenizer_ResetToken(tokenizer, TReaderInput_Encoding(&inout_input->fBase));
	tokenizer_result = TTokenizer_Read(tokenizer, &inout_input->fBase);
	token = TTokenizer_CurrentToken(tokenizer);
	if(!token)
		return SLIM_READER_E_GENERIC;
	read_len = TxxToken_ReadLen(token, &inout_input->fBase);
	TXMLLocator_IncrPositionWithInput(&reader->fLocator, inout_input, read_len);
	TReaderInput_Seek(&inout_input->fBase, read_len, SLIM_SEEK_CUR);
		
	switch( tokenizer_result ){
	case SLIM_TKNZ_E_DETERMINED:
		if(self->fHandleToken)
			handler_result = (*self->fHandleToken)(self, token, inout_input);
		else
			handler_result = SLIM_TKHNDL_E_NOTFOUND;
		result = XMLReader_HandlerErrorToReaderError(handler_result);
		if(result != SLIM_READER_E_OK)
			return result;
		break;
	case SLIM_TKNZ_E_TOOSHORT:
		return SLIM_READER_E_WOULDBLOCK;
	case SLIM_TKNZ_E_NOMEM:
		return SLIM_READER_E_NOMEM;
	case SLIM_TKNZ_E_INVAL:
		if(self->fHandleInvalidToken)
			(*self->fHandleInvalidToken)(self, token, inout_input);
		return SLIM_XMLREADER_E_PARSE;
	default:
		return SLIM_READER_E_GENERIC;
	}

	return SLIM_XMLREADER_E_CONTINUE;
}

static slim_int
TTextXMLReader_GetCaseCDataFormat(slim_char * in_s, slim_int in_len, slim_bool in_strict_mode) {
	if(in_strict_mode ? slim_ss_streq_ss(in_s, in_len, SLIM_SS("href")) : slim_ss_istreq_ss(in_s, in_len, SLIM_SS("href"))) {
		return SLIM_CDATAFMT_CASE_URL;
	}
	return SLIM_CDATAFMT_CASE_GENERIC;
}

/* TextXMLReader */

static slim_int
TTextXMLReader_BuildAttributes(TTextXMLReader *self, TXMLReaderInput *in_input, TXMLAttributes *out_attrs, slim_char *in_s, slim_int in_len)
{
	slim_int index, flag, errflag, errcode, nocdata_len, encoding;
	slim_char *val_s;
	TFixedString uri;
	TString buf;
	slim_split_ss ss[3], localname;
	slim_bool is_strict_mode;
	slim_int cdatafmt_case;
	
	buf = String_NewSS(slim_nil, 0);
	if(!buf)
		return SLIM_READER_E_NOMEM;

	encoding = TReaderInput_Encoding(&in_input->fBase);
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	slim_ss_zapwhite(&ss[0].s, &ss[0].len);

	flag = self->fTokenizer.fBase.fFlag;
	is_strict_mode = xxMLTokenizer_IsStrict(flag);
	while (ss[0].len > 0){
		if(xxMLTokenizer_SplitAttribute(ss, slim_true, flag, &errflag, &errcode) != SLIM_TKNZ_E_DETERMINED)
			break;
		if(is_strict_mode ? 
			(slim_ss_streq_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns")) || slim_ss_prefix_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns:"))) : 
			(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns")) || slim_ss_iprefix_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns:")))){
			continue;
		}
		cdatafmt_case = TTextXMLReader_GetCaseCDataFormat(ss[2].s, ss[2].len, is_strict_mode);	
		nocdata_len = TXMLReader_FormatCDATA(&self->fBase, slim_nil, ss[1].s, ss[1].len, encoding, encoding, cdatafmt_case);
		if(nocdata_len < 0){
			SLIM_ASSERT(nocdata_len == SLIM_E_INVAL);
			TString_Delete(buf);
			if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
				TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Reference);
				return SLIM_XMLREADER_E_PARSE;
			}else{
				SLIM_DP(("** avoid invalid entity/character reference error **"));
				return SLIM_TKHNDL_E_OK;
			}
		}
		if(!TString_SetSS(buf, slim_nil, nocdata_len)){
			TString_Delete(buf);
			return SLIM_READER_E_NOMEM;
		}
		val_s = TString_Lock(buf);
		nocdata_len = TXMLReader_FormatCDATA(&self->fBase, val_s, ss[1].s, ss[1].len, encoding, encoding, cdatafmt_case);
		SLIM_ASSERT(nocdata_len >= 0);
		SLIM_SPLIT_SS_SET(ss[1], val_s, nocdata_len);
		TXMLReader_ParseAttrQName(&self->fBase, ss[2].s, ss[2].len, is_strict_mode, &uri, &localname);
		index = TXMLAttributes_Append(out_attrs, uri, &localname, &ss[2], &ss[1]);
		TString_Unlock(buf);

		if(index < 0){
			switch (index) {
			case SLIM_XMLATTR_E_NOMEM:
				TString_Delete(buf);
				return SLIM_READER_E_NOMEM;
			case SLIM_XMLATTR_E_COLLISION:
				if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
					TString_Delete(buf);
					TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_WELLFORMEDNESS, (slim_opaque)SLIM_T("UniqueAttSpec"));
					return SLIM_XMLREADER_E_PARSE;
				}else{
					SLIM_DP(("** avoid  attribute collision error **"));
				}
				break;
			case SLIM_XMLATTR_E_INVAL:
			default:
				TString_Delete(buf);
				TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_WELLFORMEDNESS, (slim_opaque)SLIM_T(""));
				return SLIM_XMLREADER_E_PARSE;
			}
		}
	}
	TString_Delete(buf);
	return SLIM_READER_E_OK;
}

static slim_int
TTextXMLReader_StartPrefixMapping(TTextXMLReader *self, slim_char *in_attr, slim_int in_len)
{
	slim_int flag, errflag, errcode, err;
	slim_split_ss ss[3], ns_prefix;
	slim_bool is_strict_mode;

	SLIM_SPLIT_SS_SET(ss[0], in_attr, in_len);
	slim_ss_zapwhite(&ss[0].s, &ss[0].len);

	flag = self->fTokenizer.fBase.fFlag;
	is_strict_mode = xxMLTokenizer_IsStrict(flag);
	while (ss[0].len > 0){
		if(xxMLTokenizer_SplitAttribute(ss, slim_true, flag, &errflag, &errcode) != SLIM_TKNZ_E_DETERMINED)
			break;
		if(is_strict_mode ? slim_ss_streq_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns")) : slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns"))){
			ns_prefix.s = slim_nil;
			ns_prefix.len = 0;
		}else if(is_strict_mode ? slim_ss_prefix_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns:")) : slim_ss_iprefix_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns:"))){
			ns_prefix.s = ss[2].s + 6;
			ns_prefix.len = ss[2].len - 6;
		}else
			continue;
		err = TXMLReader_StartPrefixMapping(&self->fBase, &ns_prefix, &ss[1], is_strict_mode);
		if(err != SLIM_READER_E_OK)
			return err;
	}
	return SLIM_READER_E_OK;
}

static slim_int
TTextXMLReader_HandleToken_Element(TTextXMLReader *self, TxxMLToken *in_token, TXMLReaderInput *in_input, slim_bool in_is_strict_mode)
{
	slim_int result = SLIM_TKHNDL_E_OK, err;
	slim_split_ss localname, uri_ss;
	TFixedString uri = slim_nil;

	if(in_token->fBase.fType != SLIM_xxMLTOKEN_TYPE_EndTag){
		TXMLAttributes attrs;
		if(!TXMLReader_PushElement(&self->fBase, in_token->u.Tag.fName.s, in_token->u.Tag.fName.len))
			return SLIM_TKHNDL_E_NOMEM;
		err = TTextXMLReader_StartPrefixMapping(self, in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len);
		if(err != SLIM_READER_E_OK){
			if(err == SLIM_READER_E_NOMEM)
				return SLIM_TKHNDL_E_NOMEM;
			return SLIM_TKHNDL_E_GENERIC;
		}
		if(!TXMLAttributes_Initialize(&attrs))
			return SLIM_TKHNDL_E_NOMEM;
		err = TTextXMLReader_BuildAttributes(self, in_input, &attrs, in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len);
		
		if(err != SLIM_READER_E_OK){
			TXMLAttributes_Finalize(&attrs);
			if(err == SLIM_READER_E_NOMEM)
				return SLIM_TKHNDL_E_NOMEM;
			return SLIM_SAXHNDL_E_PARSE;
		}

		TXMLReader_ParseQName(&self->fBase, in_token->u.Tag.fName.s, in_token->u.Tag.fName.len, in_is_strict_mode, &uri, &localname);

		if(uri){
			SLIM_SPLIT_SS_SET(uri_ss, TFixedString_Lock(uri), TFixedString_Length(uri));
		}else{
			SLIM_SPLIT_SS_SET(uri_ss, slim_nil, 0);
		}

		result = TXMLContentHandler_StartElement(self->fBase.fContentHandler, &uri_ss, &localname, &in_token->u.Tag.fName, &attrs);
		
		if(uri)
			TFixedString_Unlock(uri);
		TXMLAttributes_Finalize(&attrs);
		if(result != SLIM_TKHNDL_E_OK)
			return result;
		TXMLReader_SetState(&self->fBase, SLIM_XML_SAX_STATE_StartTag);
	} else {
		TXMLReader_ParseQName(&self->fBase, in_token->u.Tag.fName.s, in_token->u.Tag.fName.len, in_is_strict_mode, &uri, &localname);
	}
	
	if(in_token->fBase.fType != SLIM_xxMLTOKEN_TYPE_StartTag){
		slim_bool is_match = slim_true;
		is_match = TXMLReader_DoesElementTypeMatch(&self->fBase, in_token->u.Tag.fName.s, in_token->u.Tag.fName.len, in_is_strict_mode);
		if(!is_match){
			if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
				TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_WELLFORMEDNESS, (slim_opaque)SLIM_T("ElementTypeMatch"));
				return SLIM_SAXHNDL_E_PARSE;
			}
			SLIM_DP(("** avoid mismatch close element error **"));
		}
		
		if(uri){
			SLIM_SPLIT_SS_SET(uri_ss, TFixedString_Lock(uri), TFixedString_Length(uri));
		}else{
			SLIM_SPLIT_SS_SET(uri_ss, slim_nil, 0);
		}
		result = TXMLContentHandler_EndElement(self->fBase.fContentHandler, &uri_ss, &localname, &in_token->u.Tag.fName);
		if(uri)
			TFixedString_Unlock(uri);
		if(result != SLIM_TKHNDL_E_OK)
			return result;
		
		if(is_match){		
			err = TXMLReader_EndPrefixMapping(&self->fBase);
			if(err != SLIM_READER_E_OK){
				result = (err == SLIM_READER_E_NOMEM) ? SLIM_TKHNDL_E_NOMEM : SLIM_TKHNDL_E_GENERIC;
				return result;
			}
			TXMLReader_PopElement(&self->fBase);
		}

		if(TXMLReader_ElementStackDepth(&self->fBase) == 0){
			TXMLReader_SetState(&self->fBase, SLIM_XML_SAX_STATE_AfterRoot);
		}else{
			TXMLReader_SetState(&self->fBase, SLIM_XML_SAX_STATE_EndTag);
		}
	}
	return result;
}

static slim_int
TTextXMLReader_HandleToken_Text(TTextXMLReader *self, TxxMLToken *in_token, TXMLReaderInput *in_input)
{
	slim_int result;
	slim_bool post_ignorable;
	slim_split_ss ss[2];

	result = TXMLReader_HandleToken_HandleLeadingSpace(&self->fBase, in_token->u.Text.s, in_token->u.Text.len, &ss[0]);
	if(result != SLIM_TKHNDL_E_OK){
		return result;
	}
	post_ignorable = XMLReader_HandleToken_VerifyTrailingSpace(&self->fTokenizer.fBase, &in_token->fBase, &in_input->fBase, ss);
	if(ss[0].len > 0){
		TXMLReader_HandleToken_VerifyBeforeAfterRoot(&self->fBase, &result);
		if(result != SLIM_TKHNDL_E_OK){
			return result;
		}
	
		result = TXMLContentHandler_Characters(self->fBase.fContentHandler, ss[0].s, 0, ss[0].len);	
		if(result != SLIM_TKHNDL_E_OK)
			return result;
		else
			TXMLReader_SetState(&self->fBase, SLIM_XML_SAX_STATE_Content);
	}

	if(post_ignorable && ss[1].len > 0){
		result = TXMLContentHandler_IgnorableWhitespace(self->fBase.fContentHandler, ss[1].s, 0, ss[1].len);
	}
	return result;
}

static slim_int
TTextXMLReader_HandleXMLDecl(TTextXMLReader *self, TxxMLToken *in_token, TXMLReaderInput *in_input, slim_bool in_is_strict_mode)
{
	slim_int err;
	slim_bool standalone;
	TCharSetInfo *info;
	slim_split_ss version, encoding;

/* Ugh! too strict
	if(TReaderInput_Offset(&in_input->fBase) != in_token->fBase.fWhole.len){
		TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_prolog);
		return SLIM_XMLREADER_E_PARSE;
	}
*/
	version.len = encoding.len = 0;
	standalone = slim_false;

	if(!XMLTokenizer_ParseXMLDecl(in_token->u.PI.fData.s, in_token->u.PI.fData.len, in_token->fBase.fCharSet,
				      in_is_strict_mode, &version, &encoding, &standalone)){
		if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
			TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_XMLDecl);
			return SLIM_XMLREADER_E_PARSE;
		}else{
			SLIM_DP(("** avoid invalid XML declaration error **"));
			return SLIM_READER_E_OK;
		}
	}
		

	if(standalone){
		err = TXMLReader_SetFeature(&self->fBase, SLIM_T("http://xml.org/sax/features/is-standalone"), 41, slim_true);
		if(err != SLIM_READER_E_OK)
			return err;
	}

	if(encoding.len > 0){
		info = CharSetInfo_FindSS(encoding.s, encoding.len);
		if(info && info->fBase.fID != TReaderInput_Encoding(&in_input->fBase)){
			TXMLReader_NotifyEncoding(&self->fBase, info->fBase.fID);
		}
	}
	return SLIM_READER_E_OK;
}

static slim_int
TTextXMLReader_HandleToken_CDSect(TTextXMLReader *self, TxxMLToken *in_token, TXMLReaderInput *in_input)
{
	slim_int result;
	slim_bool post_ignorable;
	slim_split_ss ss[2];

#ifdef STB_PATCHES_154
	{
		slim_int i;
		slim_bool section_has_only_spaces = slim_true;

		SLIM_SPLIT_SS_SET(ss[0], in_token->u.CDSect.s, in_token->u.CDSect.len)
		
		/* parse the CDATA section to check if it contains only spaces */
		i = ss[0].len;
		while(--i >= 0) {
			if ( !slim_isspace(ss[0].s[i]) ) {
				section_has_only_spaces = slim_false;
				break;
			}
		}
		
		if (! section_has_only_spaces) {
			result = TXMLReader_HandleToken_HandleLeadingSpace(&self->fBase, in_token->u.CDSect.s, in_token->u.CDSect.len, &ss[0]);
			if(result != SLIM_TKHNDL_E_OK){
				return result;
			}
			post_ignorable = XMLReader_HandleToken_VerifyTrailingSpace(&self->fTokenizer.fBase, &in_token->fBase, &in_input->fBase, ss);
		} else {
			/* if the CDATA section contains only spaces, don't trim the leading and trailing spaces */
			result = SLIM_TKHNDL_E_OK;
			post_ignorable = slim_false;
		}
	}
	
#else /*STB_PATCHES_154*/
	
	result = TXMLReader_HandleToken_HandleLeadingSpace(&self->fBase, in_token->u.CDSect.s, in_token->u.CDSect.len, &ss[0]);
	if(result != SLIM_TKHNDL_E_OK){
		return result;
	}
	post_ignorable = XMLReader_HandleToken_VerifyTrailingSpace(&self->fTokenizer.fBase, &in_token->fBase, &in_input->fBase, ss);
	
#endif /*STB_PATCHES_154*/

#if !defined SLIM_CONFIG_USE_HBBTV /* Ugh!: Permit null string in CDATA object */
	if(ss[0].len > 0){
#endif
		TXMLReader_HandleToken_VerifyBeforeAfterRoot(&self->fBase, &result);
		if(result != SLIM_TKHNDL_E_OK){
			return result;
		}
		
		result = TXMLContentHandler_Characters(self->fBase.fContentHandler, ss[0].s, 0, ss[0].len);
		if(result != SLIM_TKHNDL_E_OK)
			return result;
		else
			TXMLReader_SetState(&self->fBase, SLIM_XML_SAX_STATE_Content);
#if !defined SLIM_CONFIG_USE_HBBTV /* Ugh!: Permit null string in CDATA object */
	}
#endif
	
	if(post_ignorable && ss[1].len > 0){
		result = TXMLContentHandler_IgnorableWhitespace(self->fBase.fContentHandler, ss[1].s, 0, ss[1].len);
	}
	return result;
}

static slim_int
TTextXMLReader_ResolveAndHandleReference(TTextXMLReader *self, TxxMLToken *in_token, TXMLReaderInput *in_input)
{
	slim_char *ref_s;
	slim_int ref_len, ref_charset, len, formatter_case;
	slim_char buf[SLIM_XMLREADER_RESOLVE_REF_BUF_LEN];

	ref_s = in_token->u.Ref.s;
	ref_len = in_token->u.Ref.len;
	ref_charset = in_token->fBase.fCharSet;
	formatter_case = SLIM_CDATAFMT_CASE_PRESERVE;
	len = TXMLReader_ResolveReference(&self->fBase, slim_nil, ref_s, ref_len, ref_charset, formatter_case);
	if(len <= 0){
		if(TXMLReader_DoesPermitInvalidReference(&self->fBase)){
			slim_int result;
			result = TXMLContentHandler_Characters(self->fBase.fContentHandler, in_token->fBase.fWhole.s, 0, in_token->fBase.fWhole.len);
			if(result == SLIM_TKHNDL_E_OK)
				TXMLReader_SetState(&self->fBase, SLIM_XML_SAX_STATE_Content);
			return result;
		}else if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
			TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Reference);
			return SLIM_SAXHNDL_E_PARSE;
		}else{
			SLIM_DP(("** avoid invalid entity/character reference error **"));
			return SLIM_TKHNDL_E_OK;
		}
	}
	if(len > SLIM_XMLREADER_RESOLVE_REF_BUF_LEN){
		/* Ugh! */
		return SLIM_TKHNDL_E_GENERIC;
	}
	return TXMLReader_HandleReference(&self->fBase, &self->fTokenizer.fBase, &in_token->fBase, &in_input->fBase, buf, ref_s, ref_len, ref_charset, formatter_case);
}

#define TXMLReader_GetStdProperty_DeclHandler(self) ((self)->fStdProperty.fDeclHandler)

static slim_int
TTextXMLReader_HandleDTD(TTextXMLReader *self, TxxMLToken *in_token)
{
	slim_int err;
	slim_split_ss markup_decl[4];
	slim_split_ss markup_decl_value;
	slim_int tokenizer_flag, entity_flag;
	slim_bool is_strict_mode, is_system, is_public;
	TXMLDeclHandler *declhandler = TXMLReader_GetStdProperty_DeclHandler(&self->fBase);
	TCDATAFormatter *fmt = TXMLReader_GetACSProperty_CDATAFormatter(&self->fBase);
	if (!fmt)
		fmt = &self->fBase.fCDATAFormatter;

	tokenizer_flag = self->fTokenizer.fBase.fFlag;
	is_strict_mode = xxMLTokenizer_IsStrict(tokenizer_flag);

	SLIM_ASSERT(in_token->fBase.fType == SLIM_xxMLTOKEN_TYPE_DTD);

	SLIM_SPLIT_SS_SET(markup_decl[0], in_token->u.DTD.fMarkupDecl.s, in_token->u.DTD.fMarkupDecl.len);
	while (markup_decl[0].len > 0) {
		err = xxMLTokenizer_SplitMarkupDecl(&markup_decl[0], tokenizer_flag, &entity_flag);
		if (err != SLIM_TKNZ_E_DETERMINED) {
			SLIM_TRACE();
			return SLIM_TKHNDL_E_GENERIC;
		}
		if (is_strict_mode ? slim_ss_streq_ss(markup_decl[3].s, markup_decl[3].len, SLIM_T("ELEMENT"), 7) : slim_ss_istreq_ss(markup_decl[3].s, markup_decl[3].len, SLIM_T("ELEMENT"), 7)) {
			err = TXMLDeclHandler_ElementDecl(declhandler, &markup_decl[2], &markup_decl[1]);
			if (err != SLIM_TKHNDL_E_OK) {
				return err;
			}
		} else if (is_strict_mode ? slim_ss_streq_ss(markup_decl[3].s, markup_decl[3].len, SLIM_T("ATTLIST"), 7) : slim_ss_istreq_ss(markup_decl[3].s, markup_decl[3].len, SLIM_T("ATTLIST"), 7)) {
			slim_split_ss attr_def[5];
			SLIM_SPLIT_SS_SET(attr_def[0], markup_decl[1].s, markup_decl[1].len);
			while (attr_def[0].len > 0) {
				err = xxMLTokenizer_SplitAttrDef(&attr_def[0], tokenizer_flag);
				if (err != SLIM_TKNZ_E_DETERMINED) {
					SLIM_TRACE();
					return SLIM_TKHNDL_E_GENERIC;
				}
				err = TXMLDeclHandler_AttributeDecl(declhandler, &markup_decl[2], &attr_def[4], &attr_def[3], &attr_def[2], &attr_def[1]);
				if (err != SLIM_TKHNDL_E_OK) {
					return err;
				}
			}
		} else if (is_strict_mode ? slim_ss_streq_ss(markup_decl[3].s, markup_decl[3].len, SLIM_T("ENTITY"), 6) : slim_ss_istreq_ss(markup_decl[3].s, markup_decl[3].len, SLIM_T("ENTITY"), 6)) {
			if (markup_decl[1].len < 1) {
				return SLIM_TKHNDL_E_GENERIC;
			}
			is_system = (markup_decl[1].s[0] == SLIM_C('S'));
			if (!is_strict_mode && !is_system) {
				is_system = (markup_decl[1].s[0] == SLIM_C('s'));
			}
			is_public = (markup_decl[1].s[0] == SLIM_C('P'));
			if (!is_strict_mode && !is_public) {
				is_public = (markup_decl[1].s[0] == SLIM_C('p'));
			}
			if (is_system || is_public) {
				slim_bool is_notation = slim_false;
				slim_split_ss ss[2], ss2[2];
				
				SLIM_SPLIT_SS_SET(ss2[0], markup_decl[1].s, markup_decl[1].len);
				if (ss2[0].len > 5 && is_strict_mode ? slim_splboth_str(ss, SLIM_T("NDATA")) : slim_splboth_istr(ss, SLIM_T("NDATA"))) {
					is_notation = slim_true;
					SLIM_SPLIT_SS_SET(ss[0], ss2[1].s, ss2[1].len);
					slim_ss_skipwhite(&ss2[0].s, &ss2[0].len);
				} else {
					SLIM_SPLIT_SS_SET(ss[0], markup_decl[1].s, markup_decl[1].len);
				}
				err = xxMLTokenizer_SplitExternalID(ss, is_strict_mode, is_system);
				if (err != SLIM_TKNZ_E_DETERMINED){
					return SLIM_TKHNDL_E_GENERIC;
				}
				if (is_notation) {
					err = TXMLDTDHandler_UnparsedEntityDecl(self->fBase.fDTDHandler, &markup_decl[2], &ss[2], &ss[1], &ss2[0]);
				} else {
					err = TXMLDeclHandler_ExternalEntityDecl(declhandler, &markup_decl[2], &ss[2], &ss[1]);
				}
				if (err != SLIM_TKHNDL_E_OK) {
					return err;
				}
			} else {
				err = TXMLDeclHandler_InternalEntityDecl(declhandler, &markup_decl[2], &markup_decl[1]);
				if (err != SLIM_TKHNDL_E_OK) {
					return err;
				}
				if (entity_flag & SLIM_xxMLTKNZ_FLAG_MARKUPDECL_ENTITY_GEDECL) {
					if (TXMLReader_DoesResolveInternalEntity(&self->fBase)) {
						markup_decl_value = markup_decl[1];
						slim_ss_zapdquote(&markup_decl_value.s, &markup_decl_value.len);
						err = TCDATAEntityResolver_RegisterEntity(&fmt->fEntityResolver, markup_decl[2], markup_decl_value);
						if (err != SLIM_E_OK) {
							return SLIM_TKHNDL_E_GENERIC;
						}
					}
				}
			}
		} else if (is_strict_mode ? slim_ss_streq_ss(markup_decl[3].s, markup_decl[3].len, SLIM_T("NOTATION"), 8) : slim_ss_istreq_ss(markup_decl[3].s, markup_decl[3].len, SLIM_T("NOTATION"), 8)) {
			slim_split_ss ss[2];
			if (markup_decl[1].len < 1) {
				return SLIM_TKHNDL_E_GENERIC;
			}
			is_system = (markup_decl[1].s[0] == SLIM_C('S'));
			if (!is_strict_mode && !is_system) {
				is_system = (markup_decl[1].s[0] == SLIM_C('s'));
			}
			SLIM_SPLIT_SS_SET(ss[0], markup_decl[1].s, markup_decl[1].len);
			err = xxMLTokenizer_SplitExternalID(ss, is_strict_mode, is_system);
			if (err != SLIM_TKNZ_E_DETERMINED){
				return SLIM_TKHNDL_E_GENERIC;
			}
			err = TXMLDTDHandler_NotationDecl(self->fBase.fDTDHandler, &markup_decl[2], &ss[2], &ss[1]);
			if (err != SLIM_TKHNDL_E_OK) {
				return err;
			}
		}
	}

	return SLIM_TKHNDL_E_OK;
}

#define TXMLReader_GetStdProperty_LexicalHandler(self) ((self)->fStdProperty.fLexicalHandler)

slim_int
TTextXMLReader_HandleToken(TXMLTokenizeModule *in_self, TxxToken *in_token, TXMLReaderInput *in_input)
{
	slim_int err;
	TTextXMLReader *self = (TTextXMLReader *)in_self->fUserData;
	TxxMLToken *token = (TxxMLToken *)in_token;
	TXMLLexicalHandler *lexhandler = TXMLReader_GetStdProperty_LexicalHandler(&self->fBase);
	slim_bool is_strict_mode;

	switch(token->fBase.fType){
	case SLIM_xxMLTOKEN_TYPE_StartTag:
	case SLIM_xxMLTOKEN_TYPE_EndTag:
	case SLIM_xxMLTOKEN_TYPE_EmptyTag:
		is_strict_mode = xxMLTokenizer_IsStrict(self->fTokenizer.fBase.fFlag);
		return TTextXMLReader_HandleToken_Element(self, token, in_input, is_strict_mode);
	case SLIM_xxMLTOKEN_TYPE_Text:
		return TTextXMLReader_HandleToken_Text(self, token, in_input);
	case SLIM_xxMLTOKEN_TYPE_PI:
		is_strict_mode = xxMLTokenizer_IsStrict(self->fTokenizer.fBase.fFlag);
		if(is_strict_mode ? slim_ss_streq_ss(token->u.PI.fTarget.s, token->u.PI.fTarget.len, SLIM_SS("xml")) : slim_ss_istreq_ss(token->u.PI.fTarget.s, token->u.PI.fTarget.len, SLIM_SS("xml"))){
			return TTextXMLReader_HandleXMLDecl(self, token, in_input, is_strict_mode);
		}
		return TXMLContentHandler_ProcessingInstruction(self->fBase.fContentHandler, &token->u.PI.fTarget, &token->u.PI.fData);
	case SLIM_xxMLTOKEN_TYPE_Comment:
		return TXMLLexicalHandler_Comment(lexhandler, token->u.Comment.s, 0, token->u.Comment.len);
	case SLIM_xxMLTOKEN_TYPE_CDSect:
		err = TXMLLexicalHandler_StartCDATA(lexhandler);
		if(err != SLIM_TKHNDL_E_OK)
			return err;
		err = TTextXMLReader_HandleToken_CDSect(self, token, in_input);
		if(err != SLIM_TKHNDL_E_OK)
			return err;
		return TXMLLexicalHandler_EndCDATA(lexhandler);
	case SLIM_xxMLTOKEN_TYPE_Reference:
		if(token->u.Ref.s[0] != SLIM_C('#')){
			err = TXMLLexicalHandler_StartEntity(lexhandler, &token->u.Ref);
			if(err != SLIM_TKHNDL_E_OK)
				return err;
		}
		err = TTextXMLReader_ResolveAndHandleReference(self, token, in_input);
		if(err != SLIM_TKHNDL_E_OK)
			return err;
		if(token->u.Ref.s[0] != SLIM_C('#'))
			err = TXMLLexicalHandler_EndEntity(lexhandler, &token->u.Ref);
		return err;
	case SLIM_xxMLTOKEN_TYPE_DTD:
		err = TXMLLexicalHandler_StartDTD(lexhandler, &token->u.DTD.fName, &token->u.DTD.fPublic, &token->u.DTD.fSystem);
		if(err != SLIM_TKHNDL_E_OK)
			return err;
		err = TTextXMLReader_HandleDTD(self, token);
		if (err != SLIM_TKHNDL_E_OK)
			return err;
		err = TXMLLexicalHandler_EndDTD(lexhandler);
		return err;
	}
	return SLIM_TKHNDL_E_NOTFOUND;
}

static slim_int
TTextXMLReader_HandleInvalidToken(TXMLTokenizeModule *in_self, TxxToken *in_token, TXMLReaderInput *in_input)
{
	TTextXMLReader *self = (TTextXMLReader *)in_self->fUserData;
	TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_GRAMMAR,
			 (slim_opaque)TXMLTokenizer_GetErrorCode(&self->fTokenizer));
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TTextXMLReader_ParseOne(TXMLReader *in_self, TXMLReaderInput *inout_input)
{
	TTextXMLReader *self = (TTextXMLReader *)in_self;

	return TXMLTokenizeModule_ParseOne(&self->fTokenizeModule, inout_input);
}

SLIM_API slim_bool
TTextXMLReader_Init(TTextXMLReader *self, TTextXMLReaderClass *in_class, slim_opaque in_userdata)
{
	if(!TXMLReader_Init(&self->fBase, &in_class->fBase, in_userdata))
		return slim_false;
	if(!TTokenizer_Init((TTokenizer *)&self->fTokenizer, (TTokenizerClass *)in_class->fTokenizerClass)){
		TXMLReader_Super_Tidy(&self->fBase);
		return slim_false;
	}

	self->fTokenizeModule.fUserData = (slim_opaque)self;
	self->fTokenizeModule.fTokenizer = (TTokenizer *)&self->fTokenizer;
	self->fTokenizeModule.fHandleToken = TTextXMLReader_HandleToken;
	self->fTokenizeModule.fHandleInvalidToken = TTextXMLReader_HandleInvalidToken;

	return slim_true;
}

static void
TTextXMLReader_Tidy(TXMLReader *base)
{
	TTextXMLReader *self = (TTextXMLReader *)base;
	TTokenizer_Tidy((TTokenizer *)&self->fTokenizer);
}

SLIM_API void
TextXMLReader_Initialize(TTextXMLReaderClass *in_class, TXMLTokenizerClass *in_tokenizer_class)
{
	XMLReader_Initialize(&in_class->fBase, TTextXMLReader_Tidy, TTextXMLReader_ParseOne);
	in_class->fTokenizerClass = in_tokenizer_class;
}

SLIM_API void
TextXMLReader_Finalize(TTextXMLReaderClass *in_class)
{

}

/* ErrorHandler */
static slim_int
TXMLErrorHandler_Default_Error(TXMLErrorHandler *self, TSAXParseException *in_e)
{
#ifdef SLIM_SAX_DEBUG
	TString e_id = TSAXParseException_GetExceptionID(in_e);
	slim_char *str = TString_Locate(e_id);
	SLIM_DP(("ParseException: %s at %d,%d", 
		 str, TSAXParseException_GetLineNumber(in_e),
		 TSAXParseException_GetColumnNumber(in_e)
		));
	TString_Unlocate(e_id);
#endif
	return SLIM_TKHNDL_E_OK;
}

SLIM_API slim_int
TXMLErrorHandler_Warning(TXMLErrorHandler *self, TSAXParseException *in_e)
{
	if( self && self->fClass->fWarning)
		return (*self->fClass->fWarning)(self, in_e);
	return TXMLErrorHandler_Default_Error(self, in_e);
}

SLIM_API slim_int
TXMLErrorHandler_Error(TXMLErrorHandler *self, TSAXParseException *in_e)
{
	if( self && self->fClass->fError)
		return (*self->fClass->fError)(self, in_e);
	return TXMLErrorHandler_Default_Error(self, in_e);
}

SLIM_API slim_int
TXMLErrorHandler_FatalError(TXMLErrorHandler *self, TSAXParseException *in_e)
{
	if( self && self->fClass->fFatalError)
		return (*self->fClass->fFatalError)(self, in_e);
	return TXMLErrorHandler_Default_Error(self, in_e);
}

SLIM_API void
TXMLErrorHandler_Tidy(TXMLErrorHandler *self)
{
	if(self && self->fClass->fTidy)
		(*self->fClass->fTidy)(self);
}

SLIM_API void
TXMLErrorHandler_Init(TXMLErrorHandler *self, TXMLErrorHandlerClass *in_class, slim_opaque in_userdata)
{
	self->fClass = in_class;
	self->fUserData = in_userdata;
}

SLIM_API void
XMLErrorHandler_Initialize(TXMLErrorHandlerClass *in_class)
{
	in_class->fTidy = slim_nil;
	in_class->fWarning = slim_nil;
	in_class->fError = slim_nil;
	in_class->fFatalError = slim_nil;
}

SLIM_API void
XMLErrorHandler_Finalize(TXMLErrorHandlerClass *in_class)
{
}


/* ContentHandler */
static slim_int
TXMLContentHandler_Default_StartDocument(TXMLContentHandler *self)
{
#ifdef SLIM_SAX_DEBUG
	SLIM_DP(("start document"));
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLContentHandler_StartDocument(TXMLContentHandler *self)
{
	if( self && self->fClass->fStartDocument)
		return (*self->fClass->fStartDocument)(self);
	return TXMLContentHandler_Default_StartDocument(self);
	
}

static slim_int
TXMLContentHandler_Default_EndDocument(TXMLContentHandler *self)
{
#ifdef SLIM_SAX_DEBUG
	SLIM_DP(("end document"));
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLContentHandler_EndDocument(TXMLContentHandler *self)
{
	if( self && self->fClass->fEndDocument)
		return (*self->fClass->fEndDocument)(self);
	return TXMLContentHandler_Default_EndDocument(self);
	
}


static slim_int
TXMLContentHandler_Default_StartElement(TXMLContentHandler *self, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attr)
{
#ifdef SLIM_SAX_DEBUG
	slim_int i;
	TString str;
	slim_split_ss ss;
	TFixedString uri;

	SLIM_DP(("start element:"));
	str = String_NewSS(in_uri->s, in_uri->len);
	SLIM_DP(("\tNameSpace URI: %s", TString_Locate(str)));
	TString_Unlocate(str);

	TString_SetSS(str, in_localname->s, in_localname->len);
	SLIM_DP(("\tLocalName: %s", TString_Locate(str)));
	TString_Unlocate(str);

	TString_SetSS(str, in_qname->s, in_qname->len);
	SLIM_DP(("\tQName: %s", TString_Locate(str)));
	TString_Unlocate(str);

	TXMLAttributes_StartRead(in_attr);
	for( i=0; i<TXMLAttributes_GetLength(in_attr); i++){
		SLIM_DP(("\tattribute %d:", i));
		uri = TXMLAttributes_GetURI(in_attr, i);
		if(uri){
			SLIM_DP(("\t\tNameSpace URI: %s", TFixedString_Locate(uri)));
			TFixedString_Unlocate(uri);
		}
		if(TXMLAttributes_GetLocalName(in_attr, i, &ss.s, &ss.len)){
			TString_SetSS(str, ss.s, ss.len);
			SLIM_DP(("\t\tLocalName: %s", TString_Locate(str)));
			TString_Unlocate(str);
		}
		if(TXMLAttributes_GetQName(in_attr, i, &ss.s, &ss.len)){
			TString_SetSS(str, ss.s, ss.len);
			SLIM_DP(("\t\tQName: %s", TString_Locate(str)));
			TString_Unlocate(str);
		}
		if(TXMLAttributes_GetValue(in_attr, i, &ss.s, &ss.len)){
			TString_SetSS(str, ss.s, ss.len);
			SLIM_DP(("\t\tValue: %s", TString_Locate(str)));
			TString_Unlocate(str);
		}
	}
	TXMLAttributes_EndRead(in_attr);
	TString_Delete(str);
#endif 
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLContentHandler_StartElement(TXMLContentHandler *self, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attr)
{
	if( self && self->fClass->fStartElement)
		return (*self->fClass->fStartElement)(self, in_uri, in_localname, in_qname, in_attr);
	return TXMLContentHandler_Default_StartElement(self, in_uri, in_localname, in_qname, in_attr);
}

static slim_int
TXMLContentHandler_Default_EndElement(TXMLContentHandler *self, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname)
{
#ifdef SLIM_SAX_DEBUG
	TString str;

	SLIM_DP(("end element:"));
	str = String_NewSS(in_uri->s, in_uri->len);
	SLIM_DP(("\tNameSpace URI: %s", TString_Locate(str)));
	TString_Unlocate(str);

	TString_SetSS(str, in_localname->s, in_localname->len);
	SLIM_DP(("\tLocalName: %s", TString_Locate(str)));
	TString_Unlocate(str);

	TString_SetSS(str, in_qname->s, in_qname->len);
	SLIM_DP(("\tQName: %s", TString_Locate(str)));
	TString_Unlocate(str);

	TString_Delete(str);
#endif 
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLContentHandler_EndElement(TXMLContentHandler *self, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname)
{
	if( self && self->fClass->fEndElement)
		return (*self->fClass->fEndElement)(self, in_uri, in_localname, in_qname);
	return TXMLContentHandler_Default_EndElement(self, in_uri, in_localname, in_qname);
}

slim_int
TXMLContentHandler_Default_Characters(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
#ifdef SLIM_SAX_DEBUG
	TString str;
	str = String_NewSS(in_str + in_off, in_len);
	SLIM_DP(("characters: %s", TString_Locate(str)));
	TString_Unlocate(str);
	TString_Delete(str);
#endif 
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLContentHandler_Characters(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	if( self && self->fClass->fCharacters)
		return (*self->fClass->fCharacters)(self, in_str, in_off, in_len);
	return TXMLContentHandler_Default_Characters(self, in_str, in_off, in_len);
}

static slim_int
TXMLContentHandler_Default_IgnorableWhitespace(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
#ifdef SLIM_SAX_DEBUG
	SLIM_DP(("ignorable whitespace:"));
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLContentHandler_IgnorableWhitespace(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	if( self && self->fClass->fIgnorableWhitespace)
		return (*self->fClass->fIgnorableWhitespace)(self, in_str, in_off, in_len);
	return TXMLContentHandler_Default_IgnorableWhitespace(self, in_str, in_off, in_len);
	
}

static slim_int
TXMLContentHandler_Default_ProcessingInstruction(TXMLContentHandler *self, slim_split_ss *in_target, slim_split_ss *in_data )
{
#ifdef SLIM_SAX_DEBUG
	TString str, data;
	str = String_NewSS(in_target->s, in_target->len);
	data = String_NewSS(in_data->s, in_data->len);
	SLIM_DP(("PI: target = %s, data = %s", TString_Locate(str), TString_Locate(data)));
	TString_Unlocate(str);
	TString_Unlocate(data);
	TString_Delete(str);
	TString_Delete(data);
#endif 
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLContentHandler_ProcessingInstruction(TXMLContentHandler *self, slim_split_ss *in_target, slim_split_ss *in_data )
{
	if( self && self->fClass->fProcessingInstruction)
		return (*self->fClass->fProcessingInstruction)(self, in_target, in_data);
	return TXMLContentHandler_Default_ProcessingInstruction(self, in_target, in_data);
	
}

static slim_int
TXMLContentHandler_Default_StartPrefixMapping(TXMLContentHandler *self, slim_split_ss *in_prefix, slim_split_ss *in_uri, slim_bool in_is_strict_mode)
{
#ifdef SLIM_SAX_DEBUG
	TString str;
	SLIM_DP(("start prefix mapping:"));
	str = String_NewSS(in_prefix->s, in_prefix->len);
	SLIM_DP(("\nprefix = %s", TString_Locate(str)));
	TString_Unlocate(str);
	TString_SetSS(str, in_uri->s, in_uri->len);
	SLIM_DP(("\nuri = %s", TString_Locate(str)));
	TString_Unlocate(str);
	TString_Delete(str);
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLContentHandler_StartPrefixMapping(TXMLContentHandler *self, slim_split_ss *in_prefix, slim_split_ss *in_uri, slim_bool in_is_strict_mode)
{
	if( self && self->fClass->fStartPrefixMapping)
		return (*self->fClass->fStartPrefixMapping)(self, in_prefix, in_uri, in_is_strict_mode);
	return TXMLContentHandler_Default_StartPrefixMapping(self, in_prefix, in_uri, in_is_strict_mode);
}

static slim_int
TXMLContentHandler_Default_EndPrefixMapping(TXMLContentHandler *self, slim_split_ss *in_prefix)
{
#ifdef SLIM_SAX_DEBUG
	TString str;
	SLIM_DP(("end prefix mapping:"));
	str = String_NewSS(in_prefix->s, in_prefix->len);
	SLIM_DP(("\nprefix = %s", TString_Locate(str)));
	TString_Unlocate(str);
	TString_Delete(str);
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLContentHandler_EndPrefixMapping(TXMLContentHandler *self, slim_split_ss *in_prefix)
{
	if( self && self->fClass->fEndPrefixMapping)
		return (*self->fClass->fEndPrefixMapping)(self, in_prefix);
	return TXMLContentHandler_Default_EndPrefixMapping(self, in_prefix);
}

static slim_int
TXMLContentHandler_Default_SkippedEntity(TXMLContentHandler *self, slim_split_ss *in_name)
{
#ifdef SLIM_SAX_DEBUG
	TString name;
	name = String_NewSS(in_name->s, in_name->len);
	SLIM_DP(("skipped entity: %s", TString_Locate(name)));
	TString_Unlocate(name);
	TString_Delete(name);
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLContentHandler_SkippedEntity(TXMLContentHandler *self, slim_split_ss *in_name)
{
	if( self && self->fClass->fSkippedEntity)
		return (*self->fClass->fSkippedEntity)(self, in_name);
	return TXMLContentHandler_Default_SkippedEntity(self, in_name);
	
}

void
TXMLContentHandler_SetDocumentLocator(TXMLContentHandler *self, TXMLLocator *in_locator)
{
	if(self && self->fClass->fSetDocumentLocator)
		(*self->fClass->fSetDocumentLocator)(self, in_locator);
}

SLIM_API void
TXMLContentHandler_Tidy(TXMLContentHandler *self)
{
	if(self && self->fClass->fTidy)
		(*self->fClass->fTidy)(self);
}

SLIM_API void
TXMLContentHandler_Init(TXMLContentHandler *self, TXMLContentHandlerClass *in_class, slim_opaque in_userdata)
{
	self->fClass = in_class;
	self->fUserData = in_userdata;
}

SLIM_API void
XMLContentHandler_Initialize(TXMLContentHandlerClass *in_class)
{
	in_class->fTidy = slim_nil;
	in_class->fStartDocument = slim_nil;
	in_class->fEndDocument = slim_nil;
	in_class->fStartElement = slim_nil;
	in_class->fEndElement = slim_nil;
	in_class->fCharacters = slim_nil;
	in_class->fIgnorableWhitespace = slim_nil;
	in_class->fProcessingInstruction = slim_nil;
	in_class->fSkippedEntity = slim_nil;
	in_class->fStartPrefixMapping = slim_nil;
	in_class->fEndPrefixMapping = slim_nil;
	in_class->fSetDocumentLocator = slim_nil;
}

SLIM_API void
XMLContentHandler_Finalize(TXMLContentHandlerClass *in_class)
{

}

/* DTDHandler */
static slim_int
TXMLDTDHandler_Default_NotationDecl(TXMLDTDHandler *self, slim_split_ss *in_name, slim_split_ss *in_pubid, slim_split_ss *in_sysid)
{
#ifdef SLIM_SAX_DEBUG
	SLIM_DPW(("notation decl: name = %.*s", in_name->len, in_name->s));
	SLIM_DPW((" pubid = %.*s", in_pubid->len, in_pubid->s));
	SLIM_DP((" sysid = %.*s", in_sysid->len, in_sysid->s));
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLDTDHandler_NotationDecl(TXMLDTDHandler *self, slim_split_ss *in_name, slim_split_ss *in_pubid, slim_split_ss *in_sysid)
{
	if( self && self->fClass->fNotationDecl)
		return (*self->fClass->fNotationDecl)(self, in_name, in_pubid, in_sysid);
	return TXMLDTDHandler_Default_NotationDecl(self, in_name, in_pubid, in_sysid);
}

static slim_int
TXMLDTDHandler_Default_UnparsedEntityDecl(TXMLDTDHandler *self, slim_split_ss *in_name, slim_split_ss *in_pubid, slim_split_ss *in_sysid, slim_split_ss *in_notation)
{
#ifdef SLIM_SAX_DEBUG
	SLIM_DPW(("unparsed entity decl: name = %.*s", in_name->len, in_name->s));
	SLIM_DPW((" pubid = %.*s", in_pubid->len, in_pubid->s));
	SLIM_DPW((" sysid = %.*s", in_sysid->len, in_sysid->s));
	SLIM_DP((" notation = %.*s", in_notation->len, in_notation->s));
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLDTDHandler_UnparsedEntityDecl(TXMLDTDHandler *self, slim_split_ss *in_name, slim_split_ss *in_pubid, slim_split_ss *in_sysid, slim_split_ss *in_notation)
{
	if( self && self->fClass->fUnparsedEntityDecl)
		return (*self->fClass->fUnparsedEntityDecl)(self, in_name, in_pubid, in_sysid, in_notation);
	return TXMLDTDHandler_Default_UnparsedEntityDecl(self, in_name, in_pubid, in_sysid, in_notation);
}

SLIM_API void
TXMLDTDHandler_Tidy(TXMLDTDHandler *self)
{
	if(self && self->fClass->fTidy)
		(*self->fClass->fTidy)(self);
}

SLIM_API void
TXMLDTDHandler_Init(TXMLDTDHandler *self, TXMLDTDHandlerClass *in_class, slim_opaque in_userdata)
{
	self->fClass = in_class;
	self->fUserData = in_userdata;
}

SLIM_API void
XMLDTDHandler_Initialize(TXMLDTDHandlerClass *in_class)
{
	in_class->fTidy = slim_nil;
	in_class->fNotationDecl = slim_nil;
	in_class->fUnparsedEntityDecl = slim_nil;
}

SLIM_API void
XMLDTDHandler_Finalize(TXMLDTDHandlerClass *in_class)
{

}

/* LexicalHandler */
static slim_int
TXMLLexicalHandler_Default_Comment(TXMLLexicalHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
#ifdef SLIM_SAX_DEBUG
	TString str;
	str = String_NewSS(in_str + in_off, in_len);
	SLIM_DP(("comment: %s", TString_Locate(str)));
	TString_Unlocate(str);
	TString_Delete(str);
#endif 
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLLexicalHandler_Comment(TXMLLexicalHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	if( self && self->fClass->fComment)
		return (*self->fClass->fComment)(self, in_str, in_off, in_len);
	return TXMLLexicalHandler_Default_Comment(self, in_str, in_off, in_len);
	
}

static slim_int
TXMLLexicalHandler_Default_StartCDATA(TXMLLexicalHandler *self)
{
#ifdef SLIM_SAX_DEBUG
	SLIM_DP(("start CDATA section"));
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLLexicalHandler_StartCDATA(TXMLLexicalHandler *self)
{
	if( self && self->fClass->fStartCDATA)
		return (*self->fClass->fStartCDATA)(self);
	return TXMLLexicalHandler_Default_StartCDATA(self);
	
}

static slim_int
TXMLLexicalHandler_Default_EndCDATA(TXMLLexicalHandler *self)
{
#ifdef SLIM_SAX_DEBUG
	SLIM_DP(("end CDATA section"));
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLLexicalHandler_EndCDATA(TXMLLexicalHandler *self)
{
	if( self && self->fClass->fEndCDATA)
		return (*self->fClass->fEndCDATA)(self);
	return TXMLLexicalHandler_Default_EndCDATA(self);
	
}

static slim_int
TXMLLexicalHandler_Default_StartDTD(TXMLLexicalHandler *self, slim_split_ss *in_name, slim_split_ss *in_pubid, slim_split_ss *in_sysid)
{
#ifdef SLIM_SAX_DEBUG
	TString name, pubid, sysid;
	name = String_NewSS(in_name->s, in_name->len);
	pubid = String_NewSS(in_pubid->s, in_pubid->len);
	sysid = String_NewSS(in_sysid->s, in_sysid->len);
	SLIM_DP(("start DTD decl: name = %s, pubid = %s, sysid = %s", TString_Locate(name), TString_Locate(pubid), TString_Locate(sysid)));
	TString_Unlocate(name);
	TString_Unlocate(pubid);
	TString_Unlocate(sysid);
	TString_Delete(name);
	TString_Delete(pubid);
	TString_Delete(sysid);
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLLexicalHandler_StartDTD(TXMLLexicalHandler *self, slim_split_ss *in_name, slim_split_ss *in_pubid, slim_split_ss *in_sysid)
{
	if( self && self->fClass->fStartDTD)
		return (*self->fClass->fStartDTD)(self, in_name, in_pubid, in_sysid);
	return TXMLLexicalHandler_Default_StartDTD(self, in_name, in_pubid, in_sysid);
	
}

static slim_int
TXMLLexicalHandler_Default_EndDTD(TXMLLexicalHandler *self)
{
#ifdef SLIM_SAX_DEBUG
	SLIM_DP(("end DTD decl"));
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLLexicalHandler_EndDTD(TXMLLexicalHandler *self)
{
	if( self && self->fClass->fEndDTD)
		return (*self->fClass->fEndDTD)(self);
	return TXMLLexicalHandler_Default_EndDTD(self);
	
}

static slim_int
TXMLLexicalHandler_Default_StartEntity(TXMLLexicalHandler *self, slim_split_ss *in_name)
{
#ifdef SLIM_SAX_DEBUG
	TString str;
	SLIM_DP(("start entity:"));
	str = String_NewSS(in_name->s, in_name->len);
	if(str){
		SLIM_DP(("\tname = %s", TString_Locate(str)));
		TString_Unlocate(str);
		TString_Delete(str);
	}
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLLexicalHandler_StartEntity(TXMLLexicalHandler *self, slim_split_ss *in_name)
{
	if( self && self->fClass->fStartEntity)
		return (*self->fClass->fStartEntity)(self, in_name);
	return TXMLLexicalHandler_Default_StartEntity(self, in_name);
}

static slim_int
TXMLLexicalHandler_Default_EndEntity(TXMLLexicalHandler *self, slim_split_ss *in_name)
{
#ifdef SLIM_SAX_DEBUG
	TString str;
	SLIM_DP(("end entity:"));
	str = String_NewSS(in_name->s, in_name->len);
	if(str){
		SLIM_DP(("\tname = %s", TString_Locate(str)));
		TString_Unlocate(str);
		TString_Delete(str);
	}
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLLexicalHandler_EndEntity(TXMLLexicalHandler *self, slim_split_ss *in_name)
{
	if( self && self->fClass->fEndEntity)
		return (*self->fClass->fEndEntity)(self, in_name);
	return TXMLLexicalHandler_Default_EndEntity(self, in_name);
}

SLIM_API void
TXMLLexicalHandler_Tidy(TXMLLexicalHandler *self)
{
	if(self && self->fClass->fTidy)
		(*self->fClass->fTidy)(self);
}

SLIM_API void
TXMLLexicalHandler_Init(TXMLLexicalHandler *self, TXMLLexicalHandlerClass *in_class, slim_opaque in_userdata)
{
	self->fClass = in_class;
	self->fUserData = in_userdata;
}

SLIM_API void
XMLLexicalHandler_Initialize(TXMLLexicalHandlerClass *in_class)
{
	in_class->fTidy = slim_nil;
	in_class->fComment = slim_nil;
	in_class->fStartCDATA = slim_nil;
	in_class->fEndCDATA = slim_nil;
	in_class->fStartDTD = slim_nil;
	in_class->fEndDTD = slim_nil;
	in_class->fStartEntity = slim_nil;
	in_class->fEndEntity = slim_nil;
}

SLIM_API void
XMLLexicalHandler_Finalize(TXMLLexicalHandlerClass *in_class)
{

}

/* Declandler */
static slim_int
TXMLDeclHandler_Default_AttributeDecl(TXMLDeclHandler *self, slim_split_ss *in_elem_name, slim_split_ss *in_attr_name, slim_split_ss *in_type, slim_split_ss *in_mode, slim_split_ss *in_value)
{
#ifdef SLIM_SAX_DEBUG
	SLIM_DPW(("attribute decl: elem_name = %.*s", in_elem_name->len, in_elem_name->s));
	SLIM_DP((" attr_name = %.*s",in_attr_name->len, in_attr_name->s));

	if (in_type->s) {
		SLIM_DP(("\ttype = %.*s", in_type->len, in_type->s));
	}
	if (in_mode->s) {
		SLIM_DP(("\tmode = %.*s", in_mode->len, in_mode->s));
	}
	if (in_value->s) {
		SLIM_DP(("\tvalue = %.*s", in_value->len,  in_value->s));
	}
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLDeclHandler_AttributeDecl(TXMLDeclHandler *self, slim_split_ss *in_elem_name, slim_split_ss *in_attr_name, slim_split_ss *in_type, slim_split_ss *in_mode, slim_split_ss *in_value)
{
	if (self && self->fClass->fAttributeDecl)
		return (*self->fClass->fAttributeDecl)(self, in_elem_name, in_attr_name, in_type, in_mode, in_value);
	return TXMLDeclHandler_Default_AttributeDecl(self, in_elem_name, in_attr_name, in_type, in_mode, in_value);
}

static slim_int
TXMLDeclHandler_Default_ElementDecl(TXMLDeclHandler *self, slim_split_ss *in_name, slim_split_ss *in_model)
{
#ifdef SLIM_SAX_DEBUG
	SLIM_DPW(("element decl: name = %.*s", in_name->len, in_name->s));
	SLIM_DP((" model = %.*s", in_model->len, in_model->s));
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLDeclHandler_ElementDecl(TXMLDeclHandler *self, slim_split_ss *in_name, slim_split_ss *in_model)
{
	if (self && self->fClass->fElementDecl)
		return (*self->fClass->fElementDecl)(self, in_name, in_model);
	return TXMLDeclHandler_Default_ElementDecl(self, in_name, in_model);
}

static slim_int
TXMLDeclHandler_Default_ExternalEntityDecl(TXMLDeclHandler *self, slim_split_ss *in_name, slim_split_ss *in_pub_id, slim_split_ss *in_sys_id)
{
#ifdef SLIM_SAX_DEBUG
	SLIM_DPW(("external decl: name = %.*s", in_name->len, in_name->s));
	SLIM_DPW((" pubid = %.*s", in_pub_id->len, in_pub_id->s));
	SLIM_DP((" sysid = %.*s", in_sys_id->len, in_sys_id->s));
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLDeclHandler_ExternalEntityDecl(TXMLDeclHandler *self, slim_split_ss *in_name, slim_split_ss *in_pub_id, slim_split_ss *in_sys_id)
{
	if (self && self->fClass->fExternalEntityDecl)
		return (*self->fClass->fExternalEntityDecl)(self, in_name, in_pub_id, in_sys_id);
	return TXMLDeclHandler_Default_ExternalEntityDecl(self, in_name, in_pub_id, in_sys_id);
}

static slim_int
TXMLDeclHandler_Default_InternalEntityDecl(TXMLDeclHandler *self, slim_split_ss *in_name, slim_split_ss *in_value)
{
#ifdef SLIM_SAX_DEBUG
	SLIM_DPW(("internal entity decl: name = %.*s", in_name->len, in_name->s));
	SLIM_DP((" value = %.*s", in_value->len, in_value->s));
#endif
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLDeclHandler_InternalEntityDecl(TXMLDeclHandler *self, slim_split_ss *in_name, slim_split_ss *in_value)
{
	if (self && self->fClass->fInternalEntityDecl)
		return (*self->fClass->fInternalEntityDecl)(self, in_name, in_value);
	return TXMLDeclHandler_Default_InternalEntityDecl(self, in_name, in_value);
}

SLIM_API void
TXMLDeclHandler_Tidy(TXMLDeclHandler *self)
{
	if (self && self->fClass->fTidy)
		(*self->fClass->fTidy)(self);
}

SLIM_API void
TXMLDeclHandler_Init(TXMLDeclHandler *self, TXMLDeclHandlerClass *in_class, slim_opaque in_userdata)
{
	self->fClass = in_class;
	self->fUserData = in_userdata;
}

SLIM_API void
XMLDeclHandler_Initialize(TXMLDeclHandlerClass *in_class)
{
	in_class->fTidy = slim_nil;
	in_class->fAttributeDecl = slim_nil;
	in_class->fElementDecl = slim_nil;
	in_class->fExternalEntityDecl = slim_nil;
	in_class->fInternalEntityDecl = slim_nil;
}

SLIM_API void
XMLDeclHandler_Finalize(TXMLDeclHandlerClass *in_class)
{

}

