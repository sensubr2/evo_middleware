/*
	slim_xml_writer.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libxml.h>

#ifdef SLIM_CONFIG_USE_XML_WRITER

/*
 * private macro
 */

/*
 * return after trace:
 * be careful! that this macro contains "return".
 */
#define SLIM_XMLW_TRACE_RETURN(err) { SLIM_XMLW_TRACE(); return (err); }

/*********************************************************************
 *
 * TXMLWStringOutput implementation
 *
 *********************************************************************/
static slim_bool
iTXMLWStringOutput_Init(iTXMLWStringOutput *self)
{
	slim_bool ok;

	ok = TLinearArray_Initialize(&self->fString, sizeof(slim_char));
	if (!ok) {
		SLIM_XMLW_TRACE();
		return slim_false;
	}
	self->fCharset = SLIM_CHARSET_US_ASCII;
	
	return slim_true;
}

static void
iTXMLWStringOutput_Tidy(iTXMLWStringOutput *self)
{
	TLinearArray_Finalize(&self->fString);
}

static slim_int
iTXMLWStringOutput_WriteSS(iTXMLWStringOutput *iself, slim_char *in_s, slim_int in_len)
{
	slim_bool ok;
	slim_int len;
	slim_char* buf;

	SLIM_ASSERT(sizeof(slim_char) == TLinearArray_ItemSize(&(iself->fString)));

	/* make buffer capable */
	len = TLinearArray_Length(&(iself->fString));
	ok = TLinearArray_SetLength(&(iself->fString), len+in_len);
	if (!ok) {
		SLIM_XMLW_TRACE();
		return SLIM_E_NOMEM;
	}

	/* copy string : note that the string is NOT null terminated */
	buf  = TLinearArray_LockBuffer(&(iself->fString));
	slim_memcpy(buf + len, in_s, in_len);
	TLinearArray_UnlockBuffer(&(iself->fString));

	return SLIM_E_OK;
}


SLIM_API TXMLWStringOutput
XMLWStringOutput_New(void)
{
	slim_bool ok;
	slim_handle self;
	iTXMLWStringOutput *iself;

	self = slim_handle_alloc(sizeof(iTXMLWStringOutput));
	if (!self) {
		SLIM_XMLW_TRACE();		
		return slim_nil;
	}

	iself = TXMLWStringOutput_Lock(self);
	ok = iTXMLWStringOutput_Init(iself);
	TXMLWStringOutput_Unlock(self);

	if (!ok) {
		SLIM_XMLW_TRACE();
		slim_handle_free(self);
		return slim_nil;
	}

	return (TXMLWStringOutput)self;
}

SLIM_API void
TXMLWStringOutput_Delete(TXMLWStringOutput self)
{
	iTXMLWStringOutput *iself;

	iself = TXMLWStringOutput_Lock(self);
	iTXMLWStringOutput_Tidy(iself);
	TXMLWStringOutput_Unlock(self);
	slim_handle_free((slim_handle)self);
}

SLIM_API void
TXMLWStringOutput_SetCharset(TXMLWStringOutput self, slim_int in_charset)
{
	iTXMLWStringOutput *iself;

	iself = TXMLWStringOutput_Lock(self);
	iself->fCharset = in_charset;
	TXMLWStringOutput_Unlock(self);
}

static slim_int
TXMLWStringOutput_GetCharset(TXMLWStringOutput self)
{
	iTXMLWStringOutput *iself;
	slim_int charset;

	iself = TXMLWStringOutput_Lock(self);
	charset = iself->fCharset;
	TXMLWStringOutput_Unlock(self);

	return charset;
}

SLIM_API slim_int
TXMLWStringOutput_WriteSS(TXMLWStringOutput self, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	iTXMLWStringOutput *iself;
	
	iself = TXMLWStringOutput_Lock(self);
	err = iTXMLWStringOutput_WriteSS(iself, in_s, in_len);
	TXMLWStringOutput_Unlock(self);

	SLIM_XMLW_TRACE_IF(SLIM_E_OK != err);
	return err;
}

SLIM_API slim_int
TXMLWStringOutput_WriteTS(TXMLWStringOutput self, TString in_ts)
{
	slim_int err;
	slim_char* s;
	
	s = TString_Lock(in_ts);
	err = TXMLWStringOutput_WriteSS(self, s, TString_Length(in_ts));
	TString_Unlock(in_ts);

	SLIM_XMLW_TRACE_IF(SLIM_E_OK != err);
	return err;
}

SLIM_API slim_int
TXMLWStringOutput_WriteFS(TXMLWStringOutput self, TFixedString in_fs)
{
	slim_int err;
	slim_char* s;
	
	s = TFixedString_Lock(in_fs);
	err = TXMLWStringOutput_WriteSS(self, s, TFixedString_Length(in_fs));
	TFixedString_Unlock(in_fs);

	SLIM_XMLW_TRACE_IF(SLIM_E_OK != err);
	return err;
}


SLIM_API void
TXMLWStringOutput_LockString(TXMLWStringOutput self, slim_char **out_s, slim_int *out_len)
{
	iTXMLWStringOutput *iself;
	
	iself = TXMLWStringOutput_Lock(self);
	*out_s = TLinearArray_LockBuffer(&(iself->fString));
	*out_len = TLinearArray_Length(&(iself->fString));

	TXMLWStringOutput_Unlock(self);
}

SLIM_API void
TXMLWStringOutput_UnlockString(TXMLWStringOutput self)
{
	iTXMLWStringOutput *iself;
	
	iself = TXMLWStringOutput_Lock(self);
	TLinearArray_UnlockBuffer(&(iself->fString));
	TXMLWStringOutput_Unlock(self);
}

SLIM_API void
TXMLWStringOutput_Consume(TXMLWStringOutput self, slim_int *out_length)
{
	iTXMLWStringOutput *iself;
	
	iself = TXMLWStringOutput_Lock(self);
	*out_length = TLinearArray_Length(&(iself->fString));
	TLinearArray_MakeEmpty(&(iself->fString));
	TXMLWStringOutput_Unlock(self);
}

/*********************************************************************
 *
 * TXMLWAttributeItem implementation
 *
 *********************************************************************/

slim_bool
TXMLWAttributeItem_InitSS(TXMLWAttributeItem* self, slim_char* in_name, slim_int in_name_len, slim_char* in_val, slim_int in_val_len, slim_char* in_nsuri, slim_int in_nsuri_len)
 {

	/*
	 * TBD: handle nsuri
	 */

	self->fName  = FixedString_NewSS(in_name, in_name_len);
	if (!self->fName) {
		SLIM_XMLW_TRACE();
		return slim_false;
	}

	self->fValue = String_NewSS(in_val, in_val_len);
	if (!self->fValue) {
		TString_Delete(self->fName);
		SLIM_XMLW_TRACE();
		return slim_false;
	}

	if (in_nsuri) {
		self->fNamespace = FixedString_NewSS(in_nsuri, in_nsuri_len);
		if (!self->fNamespace) {
			SLIM_XMLW_TRACE();
			TFixedString_Delete(self->fName);
			TString_Delete(self->fValue);
			return slim_false;
		}
	} else {
		self->fNamespace = slim_nil;
	}


	return slim_true;
}

void
TXMLWAttributeItem_Tidy(TXMLWAttributeItem* self)
{
	if (self->fNamespace) {
		TFixedString_Delete(self->fNamespace);
	}

	TFixedString_Delete(self->fName);
	TString_Delete(self->fValue);

}


/*********************************************************************
 *
 * TXMLWNamespaceDeclItem implementation
 *
 *********************************************************************/

slim_bool
TXMLWNamespaceDeclItem_InitSS(TXMLWNamespaceDeclItem* self, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_nsprefix, slim_int in_nsprefix_len)
{
	self->fURI = FixedString_NewSS(in_nsuri, in_nsuri_len);
	if (!self->fURI) {
		SLIM_XMLW_TRACE();
		return slim_false;
	}

	if (in_nsprefix) {
		self->fPrefix = String_NewSS(in_nsprefix, in_nsprefix_len);
		if (!self->fPrefix) {
			SLIM_XMLW_TRACE();
			TFixedString_Delete(self->fURI);
			return slim_false;
		}
	} else {
		self->fPrefix = slim_nil;
	}

	return slim_true;
}


void
TXMLWNamespaceDeclItem_Tidy(TXMLWNamespaceDeclItem* self)
{
	TFixedString_Delete(self->fURI);
	if (self->fPrefix) {
		TString_Delete(self->fPrefix);
	}
}


/*********************************************************************
 *
 * TXMLWElementItem implementation
 *
 *********************************************************************/

slim_bool
TXMLWElementItem_InitSS(TXMLWElementItem* self, TTree* in_tree, slim_char* in_name, slim_int in_name_len, slim_char* in_nsuri, slim_int in_nsuri_len)
{
	self->fName = FixedString_NewSS(in_name, in_name_len);
	if (!self->fName) {
		SLIM_XMLW_TRACE();
		return slim_false;
	}


	if (in_nsuri) { /* in_ns is optional */
		self->fNamespace = FixedString_NewSS(in_nsuri, in_nsuri_len);
		if (!self->fNamespace) {
			SLIM_XMLW_TRACE();
			TFixedString_Delete(self->fName);
			return slim_false;
		}
	} else {
		self->fNamespace = slim_nil;
	}
	

	self->fAttrList = TTree_NewItem(in_tree, 1);
	if (!self->fAttrList) {
		SLIM_XMLW_TRACE();
		TFixedString_Delete(self->fName);
		if (self->fNamespace) {
			TFixedString_Delete(self->fNamespace);
		}
		return slim_false;
	}

	self->fNSDeclList = TTree_NewItem(in_tree, 1);
	if (!self->fNSDeclList) {
		SLIM_XMLW_TRACE();
		TTree_Remove(in_tree, self->fAttrList);
		TFixedString_Delete(self->fName);
		if (self->fNamespace) {
			TFixedString_Delete(self->fNamespace);
		}
		return slim_false;
	}

	return slim_true;
}

static void
TXMLWElementItem_ListTidy(TXMLWElementItem* self, TTree* in_tree)
{
	slim_pix pix;
	TXMLWAttributeItem* attr;
	TXMLWNamespaceDeclItem* decl;

	pix = TTree_FirstChild(in_tree, self->fAttrList);
	while (pix) {
		attr = TTree_LockItem(in_tree, pix);
		TXMLWAttributeItem_Tidy(attr);
		TTree_UnlockItem(in_tree, pix);
		TTree_Remove(in_tree, pix);
		pix = TTree_FirstChild(in_tree, self->fAttrList);
	}
	TTree_Remove(in_tree, self->fAttrList);
	self->fAttrList = slim_pix_nil;

	pix = TTree_FirstChild(in_tree, self->fNSDeclList);
	while (pix) {
		decl = TTree_LockItem(in_tree, pix);
		TXMLWNamespaceDeclItem_Tidy(decl);
		TTree_UnlockItem(in_tree, pix);
		TTree_Remove(in_tree, pix);
		pix = TTree_FirstChild(in_tree, self->fNSDeclList);
	}
	TTree_Remove(in_tree, self->fNSDeclList);
	self->fNSDeclList = slim_pix_nil;
}

static void
TXMLWElementItem_Tidy(TXMLWElementItem* self, TTree* in_tree)
{
	if (self->fAttrList) {
		TXMLWElementItem_ListTidy(self, in_tree);
	}
	if(self->fNamespace) {
		TFixedString_Delete(self->fNamespace);
	}
	TFixedString_Delete(self->fName);
}

/*********************************************************************
 *
 * TXMLWStack implementation
 *
 *********************************************************************/

slim_bool
TXMLWStack_Init(TXMLWStack* self)
{
	slim_bool ok;

	ok = TTree_Initialize(&(self->fTree));
	if (!ok) {
		SLIM_XMLW_TRACE();
		return slim_false;
	}

	self->fStack = TTree_NewItem(&(self->fTree), 1);
	if (!self->fStack) {
		SLIM_XMLW_TRACE();
		TTree_Finalize(&(self->fTree));
		return slim_false;
	}
	
	return slim_true;
}

void
TXMLWStack_Tidy(TXMLWStack* self)
{

	while (TXMLWStack_HasItem(self)) {
		TXMLWStack_Pop(self);
	}

	TTree_Remove(&(self->fTree), self->fStack); /* be gentle */
	TTree_Finalize(&(self->fTree));
}

slim_bool
TXMLWStack_HasItem(TXMLWStack* self)
{
	return (slim_pix_nil != TTree_FirstChild(&(self->fTree), self->fStack));
}

static slim_pix
TXMLWStack_Top(TXMLWStack* self)
{
	SLIM_ASSERT(TXMLWStack_HasItem(self));
	return TTree_LastChild(&(self->fTree), self->fStack);
}

static slim_pix
TXMLWStack_PeekPrev(TXMLWStack* self, slim_pix in_pix)
{
	SLIM_ASSERT(in_pix != slim_pix_nil);
	return TTree_Prev(&(self->fTree), in_pix);
}

#define  TXMLWStack_LockItem(self, pix) ((TXMLWElementItem*)TTree_LockItem(&((self)->fTree), (pix)))
#define  TXMLWStack_UnlockItem(self, pix) TTree_UnlockItem(&((self)->fTree), (pix))
#define  TXMLWStack_LockTopItem(self) TXMLWStack_LockItem((self), TXMLWStack_Top(self))
#define  TXMLWStack_UnlockTopItem(self) TXMLWStack_UnlockItem((self), TXMLWStack_Top(self))

TFixedString
TXMLWStack_ElementName(TXMLWStack* self)
{
	TFixedString ret;
	TXMLWElementItem* item;

	item = TXMLWStack_LockTopItem(self);
	ret = item->fName;
	TXMLWStack_UnlockTopItem(self);

	return ret;
}

TFixedString
TXMLWStack_ElementNamespace(TXMLWStack* self)
{
	TFixedString ret;
	TXMLWElementItem* item;

	item = TXMLWStack_LockTopItem(self);
	ret = item->fNamespace;
	TXMLWStack_UnlockTopItem(self);

	SLIM_ASSERT(ret);
	return ret;
}

static slim_pix
TXMLWStack_AttrList(TXMLWStack* self)
{
	slim_pix ret;
	TXMLWElementItem* item;

	item = TXMLWStack_LockTopItem(self);
	ret = item->fAttrList;
	TXMLWStack_UnlockTopItem(self);

	return ret;
}

static slim_pix
TXMLWStack_NSDeclList(TXMLWStack* self)
{
	slim_pix ret;
	TXMLWElementItem* item;

	item = TXMLWStack_LockTopItem(self);
	ret = item->fNSDeclList;
	TXMLWStack_UnlockTopItem(self);

	return ret;
}

slim_pix
TXMLWStack_FirstNSDecl(TXMLWStack* self)
{
	slim_pix pix;

	pix = TXMLWStack_NSDeclList(self);
	SLIM_ASSERT(pix != slim_pix_nil);

	return TTree_FirstChild(&(self->fTree), pix);
}

slim_pix
TXMLWStack_FirstAttr(TXMLWStack* self)
{
	slim_pix pix;

	pix = TXMLWStack_AttrList(self);
	SLIM_ASSERT(pix != slim_pix_nil);

	return TTree_FirstChild(&(self->fTree), pix);
}

slim_int
TXMLWStack_PushSS(TXMLWStack* self, slim_char* in_name, slim_int in_name_len, slim_char* in_nsuri, slim_int in_nsuri_len)
{
	slim_bool ok;
	slim_pix pix;
	TXMLWElementItem* item;
	
	/*
	 * TBD: handle in_ns
     */

	pix = TTree_NewItem(&(self->fTree), sizeof(TXMLWElementItem));
	if (!pix) {
		SLIM_XMLW_TRACE();
		return SLIM_E_NOMEM;
	}

	item = TXMLWStack_LockItem(self, pix);
	ok = TXMLWElementItem_InitSS(item, &(self->fTree), in_name, in_name_len, in_nsuri, in_nsuri_len);
	TXMLWStack_UnlockItem(self, pix);
	if (!ok) {
		SLIM_XMLW_TRACE();
		TTree_Remove(&(self->fTree), pix);
		return SLIM_E_NOMEM;
	}

	TTree_ChainChildLast(&(self->fTree), self->fStack, pix);

	return SLIM_E_OK;
}

void
TXMLWStack_Pop(TXMLWStack* self)
{
	slim_pix pix;
	TXMLWElementItem* item;

	SLIM_ASSERT(TXMLWStack_HasItem(self));

	pix = TXMLWStack_Top(self);
	item = TXMLWStack_LockItem(self, pix);
	TXMLWElementItem_Tidy(item, &(self->fTree));
	TXMLWStack_UnlockItem(self, pix);
	TTree_Remove(&(self->fTree), pix);
}

static slim_pix
TXMLWStack_ElementItemFirstNSDecl(TXMLWStack* self, slim_pix in_item_pix)
{
	TXMLWElementItem *item;
	slim_pix nsdecl_pix;

	item = TXMLWStack_LockItem(self, in_item_pix);
	nsdecl_pix = TTree_FirstChild(&(self->fTree), item->fNSDeclList);
	TXMLWStack_UnlockItem(self, in_item_pix);

	return nsdecl_pix;
}

static slim_int
TXMLWStack_ElementItemLookupNSPrefix(TXMLWStack* self, slim_pix in_nsdecl_pix, TFixedString in_nsuri, TString *out_nsprefix)
{
	slim_pix nsdecl_pix;
	TXMLWNamespaceDeclItem *nsdecl;
	TFixedString item_uri;

	nsdecl_pix = in_nsdecl_pix;
	while (nsdecl_pix) {
		nsdecl = TXMLWStack_LockNSDecl(self, nsdecl_pix);
		item_uri = TXMLWNamespaceDeclItem_URI(nsdecl);
		if (TFixedString_EqualFS(in_nsuri, item_uri)) {
			*out_nsprefix = TXMLWNamespaceDeclItem_Prefix(nsdecl);
			TXMLWStack_UnlockNSDecl(self, nsdecl_pix);
			return SLIM_E_OK;
		}
		TXMLWStack_UnlockNSDecl(self, nsdecl_pix);
		nsdecl_pix = TXMLWStack_NextNSDecl(self, nsdecl_pix);
	}

	*out_nsprefix = slim_nil;
	return SLIM_E_NOTFOUND;
}

static slim_int
TXMLWStack_LookupNSPrefix(TXMLWStack* self, TFixedString in_nsuri, TString *out_nsprefix)
{
	slim_pix nsdecl_pix;
	slim_pix item_pix;
	slim_int err;
	SLIM_ASSERT(TXMLWStack_HasItem(self));

	err = SLIM_E_NOTFOUND;
	item_pix = TXMLWStack_Top(self);
	while (item_pix) {
		nsdecl_pix = TXMLWStack_ElementItemFirstNSDecl(self, item_pix);
		err = TXMLWStack_ElementItemLookupNSPrefix(self, nsdecl_pix, in_nsuri, out_nsprefix);
		if (err == SLIM_E_OK) {
			return SLIM_E_OK;
		}
		item_pix = TXMLWStack_PeekPrev(self, item_pix);
	}
	*out_nsprefix = slim_nil;
	return SLIM_E_NOTFOUND;
}

slim_int
TXMLWStack_AppendAttrSS(TXMLWStack* self, slim_char* in_name, slim_int in_name_len, slim_char* in_val, slim_int in_val_len, slim_char* in_nsuri, slim_int in_nsuri_len)
{
	slim_bool ok;
	slim_pix pix;
	TXMLWAttributeItem* item;

	pix = TTree_NewItem(&(self->fTree), sizeof(TXMLWAttributeItem));
	if (!pix) {
		SLIM_XMLW_TRACE();
		return SLIM_E_NOMEM;
	}

	item = TTree_LockItem(&(self->fTree), pix);
	ok = TXMLWAttributeItem_InitSS(item, in_name, in_name_len, in_val, in_val_len, in_nsuri, in_nsuri_len);
	TTree_UnlockItem(&(self->fTree), pix);
	if (!ok) {
		SLIM_XMLW_TRACE();
		TTree_Remove(&(self->fTree), pix);
		return SLIM_E_NOMEM;
	}

	TTree_ChainChildLast(&(self->fTree), TXMLWStack_AttrList(self), pix);

	return SLIM_E_OK;
}

static slim_bool
XMLWriter_IsValidNSDeclSS(slim_char* in_nsuri, slim_int in_nsuri_len, slim_char *in_nsprefix, slim_int in_nsprefix_len)
{
	if (!in_nsuri) {
		return slim_false;
	}
	if (in_nsprefix && in_nsprefix_len == 0) {
		return slim_false;
	}
	if (in_nsuri_len == 0 && in_nsprefix) {
		return slim_false;
	}

	return slim_true;
}

static slim_bool
TXMLWStack_IsRegisteredNSURI(TXMLWStack* self, TFixedString in_nsuri)
{
	slim_pix nsdecl_pix;
	slim_pix item_pix;
	slim_bool found;
	slim_int err;
	TString found_nsprefix;

	if (!TXMLWStack_HasItem(self)) {
		return slim_false;
	}

	found = slim_false;
	item_pix = TXMLWStack_Top(self);
	if (item_pix) {
		nsdecl_pix = TXMLWStack_ElementItemFirstNSDecl(self, item_pix);
		err = TXMLWStack_ElementItemLookupNSPrefix(self, nsdecl_pix, in_nsuri, &found_nsprefix);
		if (err == SLIM_E_OK) {
			found = slim_true;
		}
	}

	return found;
}

static slim_int
TXMLWStack_ElementItemLookupNSURI(TXMLWStack* self, slim_pix in_nsdecl_pix, TString in_nsprefix, TFixedString *out_nsuri)
{
	slim_pix nsdecl_pix;
	TXMLWNamespaceDeclItem *nsdecl;
	TString item_prefix;

	nsdecl_pix = in_nsdecl_pix;
	while (nsdecl_pix) {
		nsdecl = TXMLWStack_LockNSDecl(self, nsdecl_pix);
		item_prefix = TXMLWNamespaceDeclItem_Prefix(nsdecl);
		if (in_nsprefix == slim_nil && item_prefix == slim_nil) {
			*out_nsuri = TXMLWNamespaceDeclItem_URI(nsdecl);
			TXMLWStack_UnlockNSDecl(self, nsdecl_pix);
			return SLIM_E_OK;
		}
		if (in_nsprefix != slim_nil && item_prefix != slim_nil) {
			if (TString_EqualTS(in_nsprefix, item_prefix)) {
				*out_nsuri = TXMLWNamespaceDeclItem_URI(nsdecl);
				TXMLWStack_UnlockNSDecl(self, nsdecl_pix);
				return SLIM_E_OK;
			}
		}
		TXMLWStack_UnlockNSDecl(self, nsdecl_pix);
		nsdecl_pix = TXMLWStack_NextNSDecl(self, nsdecl_pix);
	}

	*out_nsuri = slim_nil;
	return SLIM_E_NOTFOUND;
}

static slim_int
TXMLWStack_LookupNSURI(TXMLWStack* self, TString in_nsprefix, TFixedString *out_nsuri)
{
	slim_pix nsdecl_pix;
	slim_pix item_pix;
	slim_int err;
	TFixedString found_nsuri;
	SLIM_ASSERT(TXMLWStack_HasItem(self));

	err = SLIM_E_NOTFOUND;
	item_pix = TXMLWStack_Top(self);
	while (item_pix) {
		nsdecl_pix = TXMLWStack_ElementItemFirstNSDecl(self, item_pix);
		err = TXMLWStack_ElementItemLookupNSURI(self, nsdecl_pix, in_nsprefix, &found_nsuri);
		if (err == SLIM_E_OK) {
			*out_nsuri = found_nsuri;
			return SLIM_E_OK;
		}
		item_pix = TXMLWStack_PeekPrev(self, item_pix);
	}
	*out_nsuri = slim_nil;
	return SLIM_E_NOTFOUND;
}

static slim_bool
TXMLWStack_IsRegisteredNSPrefix(TXMLWStack* self, TString in_nsprefix)
{
	slim_pix nsdecl_pix;
	slim_pix item_pix;
	slim_bool found;
	slim_int err;
	TFixedString found_nsuri;

	if (!TXMLWStack_HasItem(self)) {
		return slim_false;
	}

	found = slim_false;
	item_pix = TXMLWStack_Top(self);
	if (item_pix) {
		nsdecl_pix = TXMLWStack_ElementItemFirstNSDecl(self, item_pix);
		err = TXMLWStack_ElementItemLookupNSURI(self, nsdecl_pix, in_nsprefix, &found_nsuri);
		if (err == SLIM_E_OK) {
			found = slim_true;
		}
	}

	return found;
}

slim_int
TXMLWStack_AppendNSDeclSS(TXMLWStack* self, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_nsprefix, slim_int in_nsprefix_len, slim_int in_charset)
{
	slim_bool ok;
	slim_pix pix;
	TXMLWNamespaceDeclItem* item;
	TFixedString nsuri;
	TString nsprefix;

	/*
	 * TBD: check unique constraint
	 */
	ok = XMLWriter_IsValidNSDeclSS(in_nsuri, in_nsuri_len, in_nsprefix, in_nsprefix_len);
	if (!ok) {
		SLIM_XMLW_TRACE();
		return SLIM_E_INVAL;
	}
	if (in_nsprefix) {
		if (!XMLWriter_IsValidNameSS(in_nsprefix, in_nsprefix_len, in_charset)) {
			SLIM_XMLW_TRACE();
			return SLIM_E_INVAL;
		}
	}

	nsuri = FixedString_NewSS(in_nsuri, in_nsuri_len);
	if (!nsuri) {
		SLIM_XMLW_TRACE();
		return SLIM_E_NOMEM;
	}
	if (TXMLWStack_IsRegisteredNSURI(self, nsuri)) {
		TFixedString_Delete(nsuri);
		SLIM_XMLW_TRACE();
		return SLIM_E_INVAL;
	}
	TFixedString_Delete(nsuri);

	nsprefix = String_NewSS(in_nsprefix, in_nsprefix_len);
	if (!nsprefix) {
		SLIM_XMLW_TRACE();
		return SLIM_E_NOMEM;
	}
	if (TXMLWStack_IsRegisteredNSPrefix(self, nsprefix)) {
		TString_Delete(nsprefix);
		SLIM_XMLW_TRACE();
		return SLIM_E_INVAL;
	}
	TString_Delete(nsprefix);

	pix = TTree_NewItem(&(self->fTree), sizeof(TXMLWNamespaceDeclItem));
	if (!pix) {
		SLIM_XMLW_TRACE();
		return SLIM_E_NOMEM;
	}

	item = TTree_LockItem(&(self->fTree), pix);
	ok = TXMLWNamespaceDeclItem_InitSS(item, in_nsuri, in_nsuri_len, in_nsprefix, in_nsprefix_len);
	TTree_UnlockItem(&(self->fTree), pix);
	if (!ok) {
		SLIM_XMLW_TRACE();
		return SLIM_E_NOMEM;
	}
	
	TTree_ChainChildLast(&(self->fTree), TXMLWStack_NSDeclList(self), pix);

	return SLIM_E_OK;
}


/*********************************************************************
 *
 * TXMLWriter implementation
 *
 *********************************************************************/

enum {
	SLIM_XMLWRITER_STATE_START,
	SLIM_XMLWRITER_STATE_DOCUMENT_START,
	SLIM_XMLWRITER_STATE_DOCUMENT_END,
	SLIM_XMLWRITER_STATE_ELEMENT_START,
	SLIM_XMLWRITER_STATE_ELEMENT_END,
	SLIM_XMLWRITER_STATE_TEXT,
	SLIM_XMLWRITER_STATE_ROOT_END,
	SLIM_XMLWRITER_STATE_ERROR,
	SLIM_XMLWRITER_STATE_END/*,*/
#ifdef STB_PATCHES_131
	/* Illegal comma above commented because some compiler treat it as an error */
#endif
};

struct iTXMLWriter_ {
	slim_int fState;
	slim_int fLastError;
	slim_int fCharset;
	TXMLWStringOutput fOutput;
	TXMLWStack fStack;
};
typedef struct iTXMLWriter_ iTXMLWriter;

#define TXMLWriter_Lock(self) ((iTXMLWriter*)slim_handle_lock((slim_handle)(self)))
#define TXMLWriter_Unlock(self) slim_handle_unlock((slim_handle)(self))

/*
 * real code is put on iXXXX_XXX() to ease future improvement.
 * introducing class object can give overwrite to these method easily.
 */

static slim_bool
iTXMLWriter_Init(iTXMLWriter* iself, slim_int in_charset, TXMLWStringOutput in_output)
{
	slim_bool ok;

	iself->fCharset = in_charset;
	iself->fOutput = in_output;
	iself->fState = SLIM_XMLWRITER_STATE_START;
	ok = TXMLWStack_Init(&(iself->fStack));
	if (!ok) {
		SLIM_XMLW_TRACE();
		return slim_false;
	}

	return slim_true;
}

static void
iTXMLWriter_Tidy(iTXMLWriter* iself)
{
	TXMLWStack_Tidy(&(iself->fStack));
}

#define iTXMLWriter_LastError(iself) ((iself)->fLastError)
#define iTXMLWriter_State(iself) ((iself)->fState)

static void
iTXMLWriter_SetState(iTXMLWriter* iself, slim_int in_state)
{
	iself->fState = in_state;
}

static void
iTXMLWriter_SetLastError(iTXMLWriter* iself, slim_int in_code)
{
	iself->fLastError = in_code;
	iTXMLWriter_SetState(iself, SLIM_XMLWRITER_STATE_ERROR);
}

static slim_bool XMLWriter_IsValidValueI18NChar(TI18NChar *in_i18nch);
slim_int
TXMLWStringOutput_WriteEscapeSS(TXMLWStringOutput self, slim_char* in_s, slim_int in_len)
{
	slim_int err;
	TI18NString src_str;
	TI18NStringIterator itr;
	TI18NChar *one_char;
	slim_int output_charset;

	
	SLIM_ASSERT(in_s != slim_nil && in_len >= 0);

	output_charset = TXMLWStringOutput_GetCharset(self);
	TI18NString_Init(&src_str, in_s, in_len, output_charset);
	TI18NString_Head(&src_str, &itr);

	while (!TI18NStringIterator_IsEnd(&itr)) {
		one_char = TI18NStringIterator_CurChar(&itr);
		if (one_char->fBytes == 1) {
			if (!XMLWriter_IsValidValueI18NChar(one_char)) {
				SLIM_XMLW_TRACE();
				return SLIM_E_INVAL;
			} else if (one_char->fChar[0] == SLIM_C('&')) {
				err = TXMLWStringOutput_WriteCS(self, SLIM_T("&amp;"));
			} else if (one_char->fChar[0] == SLIM_C('<')) {
				err = TXMLWStringOutput_WriteCS(self, SLIM_T("&lt;"));
			} else if (one_char->fChar[0] == SLIM_C('>')) {
				err = TXMLWStringOutput_WriteCS(self, SLIM_T("&gt;"));
			} else if (one_char->fChar[0] == SLIM_C('\'')) {
				err = TXMLWStringOutput_WriteCS(self, SLIM_T("&apos;"));
			} else if (one_char->fChar[0] == SLIM_C('"')) {
				err = TXMLWStringOutput_WriteCS(self, SLIM_T("&quot;"));
			} else {
				err = TXMLWStringOutput_WriteSS(self, one_char->fChar, 1);
			}
		} else {
			err = TXMLWStringOutput_WriteSS(self, one_char->fChar, one_char->fBytes);
		}

		if (err != SLIM_E_OK) {
			SLIM_XMLW_TRACE();
			return SLIM_E_NOMEM;
		}
		TI18NStringIterator_Next(&itr);
	}

	return SLIM_E_OK;
}

static slim_int
TXMLWStringOutput_WriteQuotedSS(TXMLWStringOutput self, slim_char* in_s, slim_int in_len)
{
	slim_int err;

	err = TXMLWStringOutput_WriteSS(self, SLIM_T("\""), 1);
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = TXMLWStringOutput_WriteEscapeSS(self, in_s, in_len);
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = TXMLWStringOutput_WriteSS(self, SLIM_T("\""), 1);
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);

	return SLIM_E_OK;
}

static slim_int
TXMLWStringOutput_WriteQuotedTS(TXMLWStringOutput self, TString in_ts)
{
	slim_int err;
	slim_char* s;

	s = TString_Lock(in_ts);
	err = TXMLWStringOutput_WriteQuotedSS(self, s, TString_Length(in_ts));
	TString_Unlock(in_ts);
	
	return err;
}

static slim_int
TXMLWStringOutput_WriteQuotedFS(TXMLWStringOutput self, TFixedString in_fs)
{
	slim_int err;
	slim_char* s;

	s = TFixedString_Lock(in_fs);
	err = TXMLWStringOutput_WriteQuotedSS(self, s, TFixedString_Length(in_fs));
	TFixedString_Unlock(in_fs);
	
	return err;
}

static slim_int
iTXMLWriter_WriteXMLDecl(iTXMLWriter* iself)
{
	slim_int err;
	slim_char* chset_s;
	slim_int chset_len;

	/* see
	 * http://www.w3.org/TR/REC-xml/#NT-XMLDecl 
	 */

#if SLIM_VERSION_MAJOR == (3) && SLIM_VERSION_MINOR == (2) /* workaround for nf32 */
   	chset_s = CharSetInfo_GetItem(iself->fCharset)->fBase.fName;
	chset_len = slim_strlen(chset_s);
#else
	chset_s = CharSetInfo_GetItemName(iself->fCharset);
	chset_len = CharSetInfo_GetItemNameLen(iself->fCharset);
#endif

	err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T("<?xml"));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T(" version=\"1.0\""));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T(" encoding="));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = TXMLWStringOutput_WriteQuotedSS(iself->fOutput, chset_s,  chset_len);
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T("?>"));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);

	return SLIM_E_OK;
}

static slim_int
iTXMLWriter_WriteNSDecl(iTXMLWriter* iself, TXMLWNamespaceDeclItem* in_item)
{
	slim_int err;
	TString prefix;

	prefix = TXMLWNamespaceDeclItem_Prefix(in_item);
	if (prefix) {
		err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T(" xmlns:"));
		if (SLIM_E_OK != err)
			SLIM_XMLW_TRACE_RETURN(err);
		err = TXMLWStringOutput_WriteTS(iself->fOutput, prefix);
		if (SLIM_E_OK != err)
			SLIM_XMLW_TRACE_RETURN(err);
		err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T("="));
		if (SLIM_E_OK != err)
			SLIM_XMLW_TRACE_RETURN(err);
	} else {
		err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T(" xmlns="));
		if (SLIM_E_OK != err)
			SLIM_XMLW_TRACE_RETURN(err);
	}

	err = TXMLWStringOutput_WriteQuotedFS(iself->fOutput, TXMLWNamespaceDeclItem_URI(in_item));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);

	return SLIM_E_OK;
}

#define XMLWRITER_CDATA_TERMINATOR SLIM_T("]]>")
#define XMLWRITER_CDATA_TERMLEN 3
slim_bool
XMLWriter_IsValidCDataSS(slim_char* in_s, slim_int in_len, slim_int in_charset)
{
	slim_int i;
	slim_int len;

	/*
	 * see
	 * http://www.w3.org/TR/2000/REC-xml-20001006#sec-cdata-sect
	 */

	SLIM_ASSERT(in_s != slim_nil && in_len >= 0);

	len = in_len - XMLWRITER_CDATA_TERMLEN;
	for (i = 0; i <= len; i++) {
		if (slim_ss_streq_cs(in_s+i, XMLWRITER_CDATA_TERMLEN, XMLWRITER_CDATA_TERMINATOR)) {
			return slim_false;
		}
	}
	return slim_true;
}

static slim_bool
XMLWriter_IsLetter(slim_char ch)
{
	return slim_isalpha(ch);
}

static slim_bool
XMLWriter_IsDigit(slim_char ch)
{
	return slim_isdigit(ch);
}

static slim_bool
XMLWriter_IsValidFirstI18NChar(TI18NChar *in_i18nch)
{
	slim_char ch;

	if (in_i18nch->fBytes != 1) {
		return slim_false;
	}
	ch = in_i18nch->fChar[0];
	return (XMLWriter_IsLetter(ch) || ch == SLIM_C('_'));
}

static slim_bool
XMLWriter_IsValidNameI18NChar(TI18NChar *in_i18nch)
{
	slim_char ch;

	if (in_i18nch->fBytes != 1) {
		return slim_false;
	}
	ch = in_i18nch->fChar[0];
	return (XMLWriter_IsLetter(ch) || XMLWriter_IsDigit(ch) ||
			ch == SLIM_C('.') || ch == SLIM_C('_') || ch == SLIM_C('-'));
}

slim_bool
XMLWriter_IsValidNameSS(slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	TI18NString src_str;
	TI18NStringIterator itr;
	TI18NChar *one_char;

	/*
	 * see
	 * http://www.w3.org/TR/2000/REC-xml-20001006#sec-common-syn
	 *
	 * Character that can be used for element and attribute's name
	 * - The first character: Alphabet (A-Z,a-z), '_'.
	 * - Since the second character: Alphabet (A-Z,a-z), Arabic numeral (0-9), '-', '_', '.'. 
	 *
	 *
	 * Quotation from XML specification of W3C
	 * > Names beginning with the string "xml", or any string which would
	 * > match (('X'|'x') ('M'|'m') ('L'|'l')), are reserved for
	 * > standardization in this or future versions of this specification.
	 *
	 * This function doesn't check it.
	 */

	SLIM_ASSERT(in_s != slim_nil && in_len >= 0);

	TI18NString_Init(&src_str, in_s, in_len, in_charset);
	TI18NString_Head(&src_str, &itr);

	if (TI18NStringIterator_IsEnd(&itr)) {
		return slim_false;
	}
	one_char = TI18NStringIterator_CurChar(&itr);
	if (!XMLWriter_IsValidFirstI18NChar(one_char)) {
		return slim_false;
	}
	TI18NStringIterator_Next(&itr);

	while (!TI18NStringIterator_IsEnd(&itr)) {
		one_char = TI18NStringIterator_CurChar(&itr);
		if (!XMLWriter_IsValidNameI18NChar(one_char)) {
			return slim_false;
		}
		TI18NStringIterator_Next(&itr);
	}

	return slim_true;
}

static slim_bool
XMLWriter_IsValidValueI18NChar(TI18NChar *in_i18nch)
{
	slim_char ch;

	if (in_i18nch->fBytes != 1) {
		return slim_true;
	}
	ch = in_i18nch->fChar[0];
	if (ch >= SLIM_C('\0') && ch < SLIM_C(' ')) {
		if (ch == SLIM_C('\t') || ch == SLIM_C('\r') || ch == SLIM_C('\n')) {
			return slim_true;
		}
		return slim_false;
	}
	
	return slim_true;
}

slim_bool
XMLWriter_IsValidValueSS(slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	TI18NString src_str;
	TI18NStringIterator itr;
	TI18NChar *one_char;

	SLIM_ASSERT(in_s != slim_nil && in_len >= 0);

	TI18NString_Init(&src_str, in_s, in_len, in_charset);
	TI18NString_Head(&src_str, &itr);

	while (!TI18NStringIterator_IsEnd(&itr)) {
		one_char = TI18NStringIterator_CurChar(&itr);
		if (!XMLWriter_IsValidValueI18NChar(one_char)) {
			return slim_false;
		}
		TI18NStringIterator_Next(&itr);
	}

	return slim_true;
}

slim_bool
XMLWriter_IsValidNameCS(slim_char *in_s, slim_int in_charset)
{
	return XMLWriter_IsValidNameSS(in_s, slim_strlen(in_s), in_charset);
}

static slim_bool
TXMLWriter_IsXMLNamespaceFS(TFixedString in_nsuri)
{
	if (in_nsuri == slim_nil)
		return slim_false;
	return TFixedString_EqualCS(in_nsuri, SLIM_T("http://www.w3.org/XML/1998/namespace"));
}

static slim_int
iTXMLWriter_WriteNSPrefix(iTXMLWriter* iself, TFixedString in_nsuri)
{
	slim_int err;
	TString found_prefix;
	TFixedString found_uri;

	if (in_nsuri == slim_nil)
		return SLIM_E_OK;
	if (TFixedString_Length(in_nsuri) == 0)
		return SLIM_E_OK;
	if (TXMLWriter_IsXMLNamespaceFS(in_nsuri)) {
		err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T("xml:"));
		if (SLIM_E_OK != err)
			SLIM_XMLW_TRACE_RETURN(err);
		return SLIM_E_OK;
	}

	err = TXMLWStack_LookupNSPrefix(&(iself->fStack), in_nsuri, &found_prefix);
	if (err != SLIM_E_OK) {
		SLIM_XMLW_TRACE();
		return SLIM_E_INVAL;
	}
	err = TXMLWStack_LookupNSURI(&(iself->fStack), found_prefix, &found_uri);
	if (err != SLIM_E_OK) {
		SLIM_XMLW_TRACE();
		return SLIM_E_INVAL;
	}
	if (!TFixedString_EqualFS(in_nsuri, found_uri)) {
		SLIM_XMLW_TRACE();
		return SLIM_E_INVAL;
	}
	if (found_prefix) {
		err = TXMLWStringOutput_WriteTS(iself->fOutput, found_prefix);
		if (SLIM_E_OK != err) {
			SLIM_XMLW_TRACE_RETURN(err);
		}
		err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T(":"));
		if (SLIM_E_OK != err) {
			SLIM_XMLW_TRACE_RETURN(err);
		}
	}
	return SLIM_E_OK;
}

static slim_int
iTXMLWriter_WriteAttr(iTXMLWriter* iself, TXMLWAttributeItem* in_item)
{
	slim_int err;

	/*
	 * TBD: write appropriate namespace prefix
	 */

	err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T(" "));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = iTXMLWriter_WriteNSPrefix(iself, TXMLWAttributeItem_Namespace(in_item));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = TXMLWStringOutput_WriteFS(iself->fOutput, TXMLWAttributeItem_Name(in_item));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T("="));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = TXMLWStringOutput_WriteQuotedTS(iself->fOutput, TXMLWAttributeItem_Value(in_item));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);

	return SLIM_E_OK;
}

static slim_int
iTXMLWriter_WriteStartElement(iTXMLWriter* iself)
{
	slim_int err;
	slim_pix pix;
	TXMLWAttributeItem* attr;
	TXMLWNamespaceDeclItem* nsdecl;
	TFixedString nsuri;
	TFixedString found_nsuri;
	
	if (TXMLWStack_HasItem(&(iself->fStack))) {
		nsuri = TXMLWStack_ElementNamespace(&(iself->fStack));
		if (TFixedString_EqualCS(nsuri, SLIM_XMLWRITER_NS_EMPTY_T)) {
			err = TXMLWStack_LookupNSURI(&(iself->fStack), slim_nil, &found_nsuri);
			if (SLIM_E_OK == err) {
				if (!TFixedString_EqualCS(found_nsuri, SLIM_XMLWRITER_NS_EMPTY_T)) {
					/* empty namespace element was used in the scope of default namespace */
					/* please declare enpty namespace */
					SLIM_XMLW_TRACE();
					return SLIM_E_INVAL;
				}
			}
		}
	}

	/* open */
	err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T("<"));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = iTXMLWriter_WriteNSPrefix(iself, TXMLWStack_ElementNamespace(&(iself->fStack)));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = TXMLWStringOutput_WriteFS(iself->fOutput, TXMLWStack_ElementName(&(iself->fStack)));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);

	/* put namespace declarations first */
	pix = TXMLWStack_FirstNSDecl(&(iself->fStack));
	while (pix) {
		nsdecl = TXMLWStack_LockNSDecl(&(iself->fStack), pix);
		err = iTXMLWriter_WriteNSDecl(iself, nsdecl);
		TXMLWStack_UnlockNSDecl(&(iself->fStack), pix);
		if (SLIM_E_OK != err)
			SLIM_XMLW_TRACE_RETURN(err);
		pix = TXMLWStack_NextNSDecl(&(iself->fStack), pix);
	}

	/* put attributes */
	pix = TXMLWStack_FirstAttr(&(iself->fStack));
	while (pix) {
		attr = TXMLWStack_LockAttr(&(iself->fStack), pix);
		err = iTXMLWriter_WriteAttr(iself, attr);
		TXMLWStack_UnlockAttr(&(iself->fStack), pix);
		if (SLIM_E_OK != err)
			SLIM_XMLW_TRACE_RETURN(err);
		pix = TXMLWStack_NextAttr(&(iself->fStack), pix);
	}

	/* close */
	err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T(">"));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);

	return SLIM_E_OK;
}

static slim_int
iTXMLWriter_WriteEndElement(iTXMLWriter* iself)
{
	slim_int err;

	/*
	 * TBD: handle namespace prefix
	 */
	err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T("</"));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = iTXMLWriter_WriteNSPrefix(iself, TXMLWStack_ElementNamespace(&(iself->fStack)));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = TXMLWStringOutput_WriteFS(iself->fOutput, TXMLWStack_ElementName(&(iself->fStack)));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T(">"));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);

	return SLIM_E_OK;
}

static slim_int
iTXMLWriter_WriteText(iTXMLWriter* iself, slim_char* in_s, slim_int in_len)
{
	slim_int err;

	err = TXMLWStringOutput_WriteEscapeSS(iself->fOutput, in_s, in_len);
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);

	return SLIM_E_OK;
}

static slim_int
iTXMLWriter_WriteCData(iTXMLWriter* iself, slim_char* in_s, slim_int in_len)
{
	slim_int err;


	err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T("<![CDATA["));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = TXMLWStringOutput_WriteSS(iself->fOutput, in_s, in_len);
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);
	err = TXMLWStringOutput_WriteCS(iself->fOutput, SLIM_T("]]>"));
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);

	return SLIM_E_OK;
}

static slim_int
iTXMLWriter_FlushStartElement(iTXMLWriter* iself)
{
	slim_int err;

	err = iTXMLWriter_WriteStartElement(iself);
	if (SLIM_E_OK != err)
		SLIM_XMLW_TRACE_RETURN(err);

	return SLIM_E_OK;
}


static slim_int
iTXMLWriter_StartDocument(iTXMLWriter* iself, slim_bool in_canonical)
{
	slim_int err;

	switch (iTXMLWriter_State(iself)) {
	case SLIM_XMLWRITER_STATE_START:
		break;
	default:
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, SLIM_E_INVAL);
		return SLIM_E_INVAL;
	}

	if (!in_canonical) {
		err = iTXMLWriter_WriteXMLDecl(iself);
		if (SLIM_E_OK != err) {
			SLIM_XMLW_TRACE();
			iTXMLWriter_SetLastError(iself, err);
			return err;
		}
	}
	iTXMLWriter_SetState(iself, SLIM_XMLWRITER_STATE_DOCUMENT_START);

	return SLIM_E_OK;
}

slim_int
TXMLWriter_StartDocumentwithcanonical(TXMLWriter self)
{
	slim_int err;
	iTXMLWriter *iself;
	
	iself = TXMLWriter_Lock(self);
	err = iTXMLWriter_StartDocument(iself, slim_true);
	TXMLWriter_Unlock(self);
	
	return err;
}

static slim_int
iTXMLWriter_EndDocument(iTXMLWriter* iself)
{

	switch (iTXMLWriter_State(iself)) {
	case SLIM_XMLWRITER_STATE_ROOT_END:
		break;
	default:
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, SLIM_E_INVAL);
		return SLIM_E_INVAL;
	}

	SLIM_ASSERT (!TXMLWStack_HasItem(&(iself->fStack)));
	iTXMLWriter_SetState(iself, SLIM_XMLWRITER_STATE_DOCUMENT_END);

	return SLIM_E_OK;
}

static slim_int
iTXMLWriter_StartElementSS(iTXMLWriter* iself, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_s, slim_int in_len)
{
	slim_int err;
	slim_int output_charset;

	SLIM_ASSERT(in_nsuri != slim_nil);

	switch (iTXMLWriter_State(iself)) {
	case SLIM_XMLWRITER_STATE_DOCUMENT_START:
	case SLIM_XMLWRITER_STATE_ELEMENT_END:
	case SLIM_XMLWRITER_STATE_TEXT:
		break;
	case SLIM_XMLWRITER_STATE_ELEMENT_START:
		err = iTXMLWriter_FlushStartElement(iself);
		if (SLIM_E_OK != err) {
			SLIM_XMLW_TRACE();
			iTXMLWriter_SetLastError(iself, err);
			return err;
		}
		break;
	default:
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, SLIM_E_INVAL);
		return SLIM_E_INVAL;
	}

	/*
	 * TBD: check uri are valid
	 */
	output_charset = TXMLWStringOutput_GetCharset(iself->fOutput);
	if (!XMLWriter_IsValidNameSS(in_s, in_len, output_charset)) {
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, SLIM_E_INVAL);
		return SLIM_E_INVAL;
	}
	err = TXMLWStack_PushSS(&(iself->fStack), in_s, in_len, in_nsuri, in_nsuri_len);
	if (SLIM_E_OK != err) {
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, err);
		return err;
	}

	iTXMLWriter_SetState(iself, SLIM_XMLWRITER_STATE_ELEMENT_START);

	return SLIM_E_OK;
}

static slim_int
iTXMLWriter_EndElement(iTXMLWriter* iself)
{
	slim_int err;

	switch (iTXMLWriter_State(iself)) {
	case SLIM_XMLWRITER_STATE_ELEMENT_END:
	case SLIM_XMLWRITER_STATE_TEXT:
		break;
	case SLIM_XMLWRITER_STATE_ELEMENT_START:
		err = iTXMLWriter_FlushStartElement(iself);
		if (SLIM_E_OK != err)
			SLIM_XMLW_TRACE_RETURN(err);
		break;
	default:
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, SLIM_E_INVAL);
		return SLIM_E_INVAL;
	}

	/* no associated element started */
	if (!TXMLWStack_HasItem(&(iself->fStack))) {
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, SLIM_E_INVAL);
		return SLIM_E_INVAL;
	}

	err = iTXMLWriter_WriteEndElement(iself);
	if (SLIM_E_OK != err) {
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, err);
		return err;
	}

	TXMLWStack_Pop(&(iself->fStack));

	if (TXMLWStack_HasItem(&(iself->fStack))) {
		iTXMLWriter_SetState(iself, SLIM_XMLWRITER_STATE_ELEMENT_END);
	} else {
		iTXMLWriter_SetState(iself, SLIM_XMLWRITER_STATE_ROOT_END);
	}


	return SLIM_E_OK;
}

static slim_int
iTXMLWriter_AddTextSS(iTXMLWriter* iself, slim_char* in_s, slim_int in_len)
{
	slim_int err;

	/*
	 * TBD: escape string
	 */
	switch (iTXMLWriter_State(iself)) {
	case SLIM_XMLWRITER_STATE_ELEMENT_END:
	case SLIM_XMLWRITER_STATE_TEXT:
		break;
	case SLIM_XMLWRITER_STATE_ELEMENT_START:
		err = iTXMLWriter_FlushStartElement(iself);
		if (SLIM_E_OK != err) {
			SLIM_XMLW_TRACE();
			iTXMLWriter_SetLastError(iself, err);
			return err;
		}
		break;
	default:
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, SLIM_E_INVAL);
		return SLIM_E_INVAL;
	}

	/* should be embraced */
	if (!TXMLWStack_HasItem(&(iself->fStack))) {
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, SLIM_E_INVAL);
		return SLIM_E_INVAL;
	}

	err = iTXMLWriter_WriteText(iself, in_s, in_len);
	if (SLIM_E_OK != err) {
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, err);
		return err;
	}

	iTXMLWriter_SetState(iself, SLIM_XMLWRITER_STATE_TEXT);

	return SLIM_E_OK;
}

static slim_int
iTXMLWriter_AddCDataSS(iTXMLWriter* iself, slim_char* in_s, slim_int in_len)
{
	slim_int err;
	slim_int output_charset;

	/*
	 * TBD: check invalid string (contains "]]>")
	 */

	switch (iTXMLWriter_State(iself)) {
	case SLIM_XMLWRITER_STATE_ELEMENT_END:
	case SLIM_XMLWRITER_STATE_TEXT:
		break;
	case SLIM_XMLWRITER_STATE_ELEMENT_START:
		err = iTXMLWriter_FlushStartElement(iself);
		if (SLIM_E_OK != err) {
			SLIM_XMLW_TRACE();
			iTXMLWriter_SetLastError(iself, err);
			return err;
		}
		break;
	default:
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, SLIM_E_INVAL);
		return SLIM_E_INVAL;
	}

	if (!TXMLWStack_HasItem(&(iself->fStack))) {
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, SLIM_E_INVAL);
		return SLIM_E_INVAL;
	}

	/* should be embraced */
	output_charset = TXMLWStringOutput_GetCharset(iself->fOutput);
	if (!XMLWriter_IsValidCDataSS(in_s, in_len, output_charset)) {
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, SLIM_E_INVAL);
		return SLIM_E_INVAL;
	}
	err = iTXMLWriter_WriteCData(iself, in_s, in_len);
	if (SLIM_E_OK != err) {
		SLIM_XMLW_TRACE();
		iTXMLWriter_SetLastError(iself, err);
		return err;
	}

	iTXMLWriter_SetState(iself, SLIM_XMLWRITER_STATE_TEXT);

	return SLIM_E_OK;
}

static slim_bool
TXMLWStack_IsValidAttributeNSURI(TXMLWStack *iself, TFixedString in_nsuri, slim_bool in_checknsprefix)
{
	slim_int err;
	TString nsprefix;

	if (TFixedString_Length(in_nsuri) == 0) {
		return slim_true;
	}
	if (TXMLWriter_IsXMLNamespaceFS(in_nsuri)) {
		return slim_true;
	}

	err = TXMLWStack_LookupNSPrefix(iself, in_nsuri, &nsprefix);
	if (SLIM_E_OK != err) {
		return slim_false;
	}
	if (in_checknsprefix && !nsprefix) {
		return slim_false;
	}

	return slim_true;
}

static slim_int
iTXMLWriter_AddAttributeSS(iTXMLWriter* iself, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_name,
				slim_int in_name_len, slim_char* in_val, slim_int in_val_len, slim_bool in_checknsprefix)
{
	slim_int err;
	slim_bool ok;
	slim_int output_charset;
	TFixedString nsuri;

	SLIM_ASSERT(in_nsuri != slim_nil);

	switch (iTXMLWriter_State(iself)) {
	case SLIM_XMLWRITER_STATE_ELEMENT_START:
		break;
	default:
		/* 
		 * this method can fails with no side effect,
		 * so we do not go to erro state
		 */
		SLIM_XMLW_TRACE();
		return SLIM_E_INVAL;
	}
	
	/*
	 * TBD: check ns-uri validity
	 * TBD: check unique constraint
	 * TBD: escape attr value
	 */
	output_charset = TXMLWStringOutput_GetCharset(iself->fOutput);
	if (!XMLWriter_IsValidNameSS(in_name, in_name_len, output_charset)) {
		SLIM_XMLW_TRACE();
		return SLIM_E_INVAL;
	}
	if (!XMLWriter_IsValidValueSS(in_val, in_val_len, output_charset)) {
		SLIM_XMLW_TRACE();
		return SLIM_E_INVAL;
	}

	nsuri = FixedString_NewSS(in_nsuri, in_nsuri_len);
	if (!nsuri) {
		SLIM_XMLW_TRACE();
		return SLIM_E_NOMEM;
	}
	ok = TXMLWStack_IsValidAttributeNSURI(&(iself->fStack), nsuri, in_checknsprefix);
	TFixedString_Delete(nsuri);
	if (!ok) {
		SLIM_XMLW_TRACE();
		return SLIM_E_INVAL;
	}

	err = TXMLWStack_AppendAttrSS(&(iself->fStack), in_name, in_name_len, in_val, in_val_len, in_nsuri, in_nsuri_len);
	if (SLIM_E_OK != err) {
		SLIM_XMLW_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

static slim_int
iTXMLWriter_AddNamespaceSS(iTXMLWriter* iself, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_nsprefix, slim_int in_nsprefix_len)
{
	slim_int err;

	SLIM_ASSERT(in_nsuri != slim_nil);

	switch (iTXMLWriter_State(iself)) {
	case SLIM_XMLWRITER_STATE_ELEMENT_START:
		break;
	default:
		/* 
		 * this method can fails with no side effect,
		 * so we do not go to erro state
		 */
		SLIM_XMLW_TRACE();
		return SLIM_E_INVAL;
	}
	
	/*
	 * TBD: check prefix, ns-uri validity
	 * TBD: check unique constraint
	 */
	err = TXMLWStack_AppendNSDeclSS(&(iself->fStack), in_nsuri, in_nsuri_len, in_nsprefix, in_nsprefix_len, iself->fCharset);
	if (SLIM_E_OK != err) {
		SLIM_XMLW_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

static slim_int
iTXMLWriter_Flush(iTXMLWriter* iself)
{

	switch (iTXMLWriter_State(iself)) {
	case SLIM_XMLWRITER_STATE_ELEMENT_START:
		/*
		 * when we are in ELEMENT_START, do AddTextSS() to
		 * force write the start tag out.
		 */
		return iTXMLWriter_AddTextSS(iself, SLIM_T(""), 0);
	default:
		/*
		 * in other state rather than ELEMENT_START,
		 * output is already flushed.
		 */
		return SLIM_E_OK;
	}
	
}


SLIM_API TXMLWriter
XMLWriter_New(slim_int in_charset, TXMLWStringOutput in_output)
{
	slim_bool ok;
	slim_handle self;
	iTXMLWriter *iself;

	self = slim_handle_alloc(sizeof(iTXMLWriter));
	if (!self) {
		SLIM_XMLW_TRACE();
		return slim_nil;
	}

	iself = TXMLWriter_Lock(self);
	ok = iTXMLWriter_Init(iself, in_charset, in_output);
	TXMLWriter_Unlock(self);

	if (!ok) {
		SLIM_XMLW_TRACE();
		slim_handle_free(self);
		return slim_nil;
	}

	return (TXMLWriter)self;
}

SLIM_API void
TXMLWriter_Delete(TXMLWriter self)
{
	iTXMLWriter *iself;

	iself = TXMLWriter_Lock(self);
	iTXMLWriter_Tidy(iself);
	TXMLWriter_Unlock(self);
	slim_handle_free((slim_handle)self);
}

SLIM_API slim_int
TXMLWriter_StartDocument(TXMLWriter self)
{
	slim_int err;
	iTXMLWriter *iself;

	iself = TXMLWriter_Lock(self);
	err = iTXMLWriter_StartDocument(iself, slim_false);
	TXMLWriter_Unlock(self);

	return err;
}

SLIM_API slim_int
TXMLWriter_EndDocument(TXMLWriter self)
{
	slim_int err;
	iTXMLWriter *iself;

	iself = TXMLWriter_Lock(self);
	err = iTXMLWriter_EndDocument(iself);
	TXMLWriter_Unlock(self);

	return err;
}

SLIM_API slim_int
TXMLWriter_StartElementSS(TXMLWriter self, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_s, slim_int in_len)
{
	slim_int err;
	iTXMLWriter *iself;

	iself = TXMLWriter_Lock(self);
	err = iTXMLWriter_StartElementSS(iself, in_nsuri, in_nsuri_len, in_s, in_len);
	TXMLWriter_Unlock(self);

	return err;
}

SLIM_API slim_int
TXMLWriter_EndElement(TXMLWriter self)
{
	slim_int err;
	iTXMLWriter *iself;

	iself = TXMLWriter_Lock(self);
	err = iTXMLWriter_EndElement(iself);
	TXMLWriter_Unlock(self);

	return err;
}

SLIM_API slim_int
TXMLWriter_AddTextSS(TXMLWriter self, slim_char* in_s, slim_int in_len)
{
	slim_int err;
	iTXMLWriter *iself;

	/*
	 * TBD: escape attr value
	 */
	iself = TXMLWriter_Lock(self);
	err = iTXMLWriter_AddTextSS(iself, in_s, in_len);
	TXMLWriter_Unlock(self);

	return err;
}

SLIM_API slim_int
TXMLWriter_AddCDataSS(TXMLWriter self, slim_char* in_s, slim_int in_len)
{
	slim_int err;
	iTXMLWriter *iself;

	/*
	 * TBD: check invalid string (contains "]]>")
	 */
	iself = TXMLWriter_Lock(self);
	err = iTXMLWriter_AddCDataSS(iself, in_s, in_len);
	TXMLWriter_Unlock(self);

	return err;
}

SLIM_API slim_int
TXMLWriter_AddAttributeSSInt(TXMLWriter self, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_name, slim_int in_name_len, slim_int in_val)
{
	slim_bool ok;
	slim_int err;
	TString val;
	TStringFormatCookie cookie;
	slim_char* s;
	slim_int len;

	val = String_NewSS(SLIM_T(""), 0);
	if (!val) {
		SLIM_XMLW_TRACE();
		return SLIM_E_NOMEM;
	}

	TString_StartFormat(val, &cookie);
	ok = TString_FormatInt(val, &cookie, in_val);
	if (!ok) {
		SLIM_XMLW_TRACE();
		goto finish_format;
	}
 finish_format:
	TString_EndFormat(val, &cookie);
	if (!ok) {
		TString_Delete(val);
		return SLIM_E_NOMEM;
	}

	s = TString_Lock(val);
	len = TString_Length(val);
	err = TXMLWriter_AddAttributeSS(self, in_nsuri, in_nsuri_len, in_name, in_name_len, s, len);
	TString_Unlock(val);
	TString_Delete(val);
	SLIM_XMLW_TRACE_IF(SLIM_E_OK != err);

	return err;
}

slim_int
TXMLWriter_AddAttributeSSX(TXMLWriter self, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_name, slim_int in_name_len, slim_char* in_val, slim_int in_val_len, slim_bool in_checkprefix)
{
	slim_int err;
	iTXMLWriter *iself;

	iself = TXMLWriter_Lock(self);
	err = iTXMLWriter_AddAttributeSS(iself, in_nsuri, in_nsuri_len, in_name, in_name_len, in_val, in_val_len, in_checkprefix);
	TXMLWriter_Unlock(self);
	
	return err;
}

SLIM_API slim_int
TXMLWriter_AddAttributeSS(TXMLWriter self, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_name, slim_int in_name_len, slim_char* in_val, slim_int in_val_len)
{
	slim_int err;

	err = TXMLWriter_AddAttributeSSX(self, in_nsuri, in_nsuri_len, in_name, in_name_len, in_val, in_val_len, slim_true);
	return err;
}

SLIM_API slim_int
TXMLWriter_AddNamespaceSS(TXMLWriter self, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_nsprefix, slim_int in_nsprefix_len)
{
	slim_int err;
	iTXMLWriter *iself;

	iself = TXMLWriter_Lock(self);
	err = iTXMLWriter_AddNamespaceSS(iself, in_nsuri, in_nsuri_len, in_nsprefix, in_nsprefix_len);
	TXMLWriter_Unlock(self);

	return err;
}

SLIM_API slim_int
TXMLWriter_LastError(TXMLWriter self)
{
	slim_int err;
	iTXMLWriter *iself;

	iself = TXMLWriter_Lock(self);
	err = iTXMLWriter_LastError(iself);
	TXMLWriter_Unlock(self);

	return err;
}


SLIM_API slim_int
TXMLWriter_Flush(TXMLWriter self)
{
	slim_int err;
	iTXMLWriter *iself;

	iself = TXMLWriter_Lock(self);
	err = iTXMLWriter_Flush(iself);
	TXMLWriter_Unlock(self);

	return err;
}

#endif
