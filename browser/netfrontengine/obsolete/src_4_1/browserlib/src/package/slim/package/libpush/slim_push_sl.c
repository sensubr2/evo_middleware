/*
	slim_push_sl.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/push/libpush.h>


static slim_int
TSLContentHandler_StartDocument(TXMLContentHandler *in_self)
{
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TSLContentHandler_EndDocument(TXMLContentHandler *in_self)
{
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TSLAttr_FindSS(slim_char *in_s, slim_int in_len)
{
	if(slim_ss_streq_ss(in_s, in_len, SLIM_T("execute-high"), 12)){
		return SLIM_E_SL_HIGH;
	}else if(slim_ss_streq_ss(in_s, in_len, SLIM_T("execute-low"), sizeof("execute-low")-1)){
		return SLIM_E_SL_LOW;
	}else if(slim_ss_streq_ss(in_s, in_len, SLIM_T("cache"), sizeof("cache")-1)){
		return SLIM_E_SL_CACHE;
	} 
	return SLIM_E_SL_LOW;
}

static slim_int
TSLContentHandler_StartElement(TXMLContentHandler *in_self, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attr)
{
	TSLContentHandler *self = (TSLContentHandler*)in_self;
	slim_int i, action;
	slim_split_ss ss, url_ss;
	slim_bool url_found;
	
	if(!slim_ss_streq_ss(in_localname->s, in_localname->len, SLIM_T("sl"), 2)){
		return SLIM_SAXHNDL_E_PARSE;
	}

	url_found = slim_false;
	SLIM_SPLIT_SS_SET(url_ss, slim_nil, 0);
	action = SLIM_E_SL_LOW;
	TXMLAttributes_StartRead(in_attr);
	for( i=0; i< TXMLAttributes_GetLength(in_attr); i++){
		TXMLAttributes_GetLocalName(in_attr, i, &ss.s, &ss.len);
		if(slim_ss_streq_ss(ss.s, ss.len, SLIM_T("href"), 4)){
			url_found = slim_true;
			TXMLAttributes_GetValue(in_attr, i, &url_ss.s, &url_ss.len);
		}else if(slim_ss_streq_ss(ss.s, ss.len, SLIM_T("action"), 6)){
			TXMLAttributes_GetValue(in_attr, i, &ss.s, &ss.len);
			action = TSLAttr_FindSS(ss.s, ss.len);
		}else {
			TXMLAttributes_EndRead(in_attr);
			return SLIM_SAXHNDL_E_PARSE;
		}
	}
	if(!url_found){
		TXMLAttributes_EndRead(in_attr);
		return SLIM_SAXHNDL_E_PARSE;
	}
	TSLContentHandler_Class(self)->fCallback(self, url_ss.s, url_ss.len, action);

	TXMLAttributes_EndRead(in_attr);
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TSLContentHandler_EndElement(TXMLContentHandler *in_self, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname)
{
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TSLContentHandler_Characters(TXMLContentHandler *in_self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	return SLIM_SAXHNDL_E_OK;
}

void
TSLContentHandler_Init(TSLContentHandler *self, TSLContentHandlerClass *in_class, slim_opaque in_userdata)
{
	TXMLContentHandler_Init(&self->fBase, &in_class->fBase, in_userdata);
}


void
SLContentHandler_Initialize(TSLContentHandlerClass *in_class, SLCallbackProc in_proc)
{
	XMLContentHandler_Initialize(&in_class->fBase);
	in_class->fBase.fStartDocument = TSLContentHandler_StartDocument;
	in_class->fBase.fEndDocument = TSLContentHandler_EndDocument;
	in_class->fBase.fStartElement = TSLContentHandler_StartElement;
	in_class->fBase.fEndElement = TSLContentHandler_EndElement;
	in_class->fBase.fCharacters = TSLContentHandler_Characters;
	in_class->fCallback = in_proc;
}

void
SLContentHandler_Finalize(TSLContentHandlerClass *in_class)
{
	XMLContentHandler_Finalize(&in_class->fBase);
}


/* WBXML related */

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cSlim_WBXML_SLTagToken[] = {
	/* 5 */ SLIM_T("sl"),
};

typedef struct TWBXML_SLAttrStartToken_ TWBXML_SLAttrStartToken;
struct TWBXML_SLAttrStartToken_ {
	slim_char * fName;
	slim_char * fValPrefix;
};

SLIM_PRIVATE SLIM_ROM TWBXML_SLAttrStartToken cSlim_WBXML_SLAttrStartToken[] = {
	/* 5 */ { SLIM_T("action"), SLIM_T("execute-low") },
	/* 6 */ { SLIM_T("action"), SLIM_T("execute-high") },
	/* 7 */ { SLIM_T("action"), SLIM_T("cache") },
	/* 8 */ { SLIM_T("href"), SLIM_T("") },
	/* 9 */ { SLIM_T("href"), SLIM_T("http://") },
	/* A */ { SLIM_T("href"), SLIM_T("http://www.") },
	/* B */ { SLIM_T("href"), SLIM_T("https://") },
	/* C */ { SLIM_T("href"), SLIM_T("https://www.") },
};

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cSlim_WBXML_SLAttrValToken[] = {
	/* 85 */ SLIM_T(".com/"),
	/* 86 */ SLIM_T(".edu/"),
	/* 87 */ SLIM_T(".net/"),
	/* 88 */ SLIM_T(".org/")
};

static slim_bool
TSLTokenResolver_GetTagString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg)
{
	slim_char *str;

	inout_arg->fOutput.fCharSet = SLIM_CHARSET_US_ASCII;
	if(inout_arg->fPage != 0)
		return slim_false;
	if(inout_arg->fID != 0x05)
		return slim_false;

	str = (slim_char *)cSlim_WBXML_SLTagToken[inout_arg->fID - 0x05];
	SLIM_SPLIT_SS_SET(inout_arg->fOutput.fString, str, slim_strlen(str));
	inout_arg->fOutput.fAllocated = slim_false;
	return slim_true;
}

static slim_bool
TSLTokenResolver_GetAttrStartString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg)
{
	TWBXML_SLAttrStartToken *token;

	inout_arg->fOutput.fCharSet =  SLIM_CHARSET_US_ASCII;
	inout_arg->fValPrefix.fCharSet =  SLIM_CHARSET_US_ASCII;
	if(inout_arg->fPage != 0)
		return slim_false;
	if(inout_arg->fID < 0x05
	   || SLIM_ARRAYSIZE(cSlim_WBXML_SLAttrStartToken) + 0x05 <= inout_arg->fID)
		return slim_false;

	token = (TWBXML_SLAttrStartToken *)&cSlim_WBXML_SLAttrStartToken[inout_arg->fID - 0x05];
	SLIM_SPLIT_SS_SET(inout_arg->fOutput.fString, token->fName, slim_strlen(token->fName));
	SLIM_SPLIT_SS_SET(inout_arg->fValPrefix.fString, token->fValPrefix, slim_strlen(token->fValPrefix));
	inout_arg->fOutput.fAllocated = slim_false;
	inout_arg->fValPrefix.fAllocated = slim_false;
	return slim_true;
}

static slim_bool
TSLTokenResolver_GetAttrValString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg)
{
	slim_char *str;

	inout_arg->fOutput.fCharSet = SLIM_CHARSET_US_ASCII;
	if(inout_arg->fPage != 0)
		return slim_false;
	if(inout_arg->fID < 0x85 || 0x88 < inout_arg->fID)
		return slim_false;

	str = (slim_char *)cSlim_WBXML_SLAttrValToken[inout_arg->fID - 0x85];
	SLIM_SPLIT_SS_SET(inout_arg->fOutput.fString, str, slim_strlen(str));
	inout_arg->fOutput.fAllocated = slim_false;
	return slim_true;
}

static slim_bool
TSLTokenResolver_SetPublicID(TWBXMLTokenResolver *in_self, slim_char *in_s, slim_int in_len)
{
	return slim_ss_streq_cs(in_s, in_len, WBXMLTokenizer_GetWellKnownPublicID(4+2)); /* ugh! whats -2!? */
}


void
TSLTokenResolver_Init(TSLTokenResolver *self, TSLTokenResolverClass *in_class, slim_opaque in_userdata)
{
	TWBXMLTokenResolver_Init(&self->fBase, &in_class->fBase, in_userdata);
}

void
SLTokenResolver_Initialize(TSLTokenResolverClass *in_class)
{
	WBXMLTokenResolver_Initialize(&in_class->fBase);
	in_class->fBase.fSetPublicID = TSLTokenResolver_SetPublicID;
	in_class->fBase.fGetTagString = TSLTokenResolver_GetTagString;
	in_class->fBase.fGetAttrStartString = TSLTokenResolver_GetAttrStartString;
	in_class->fBase.fGetAttrValString = TSLTokenResolver_GetAttrValString;
}

void
SLTokenResolver_Finalize(TSLTokenResolverClass *in_class)
{
}




