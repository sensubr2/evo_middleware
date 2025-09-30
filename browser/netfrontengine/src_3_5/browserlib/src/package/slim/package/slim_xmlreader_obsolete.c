/*
	slim_xmlreader_obsolete.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: /SpinningWheel/package/slim/package/slim_xmlreader_obsolete.c 12    05/12/28 12:03 Someya $ */

#include <slim/package/oxmlread.h>

/*
 * ObsoleteXMLReaderInput
 */

void
TObsoleteXMLReaderInput_Initialize(TObsoleteXMLReaderInput *self)
{
	TXMLReaderInput_Initialize(&self->fBase, slim_nil, 0, SLIM_CHARSET_UNKNOWN, slim_false);
}

void
TObsoleteXMLReaderInput_Finalize(TObsoleteXMLReaderInput *self)
{
	TXMLReaderInput_Finalize(&self->fBase);
}

/*
 * XMLTagAttribute (ObsoleteXMLAttributes)
 */

/* NOTE: TXMLAttributes_StartRead() must have been called before calling this function.
 * TXMLAttributes_EndRead() must be called after calling TXMLTagAttribute_Tidy().
 */
slim_bool
TXMLTagAttribute_Build(TXMLTagAttribute *self, TXMLAttributes *in_attrs)
{
	slim_int i, len;
	slim_char *s;
	TXMLTagAttrItem item;

	self->fString = in_attrs->fLockedString; /* Ugh! */
	for(i=0; i < TXMLAttributes_GetLength(in_attrs); i++){
		if(TXMLAttributes_GetQName(in_attrs, i, &s, &len)){
			item.fName.off = s - self->fString;
			item.fName.len = len;
			if(TXMLAttributes_GetValue(in_attrs, i, &s, &len)){
				item.fValue.off = s - self->fString;
				item.fValue.len = len;
			}else{
				item.fValue.off = -1;
				item.fValue.len = 0;
			}
			if(TSpecArray_Append(&self->fItem, &item) < 0)
				return slim_false;
		}
	}
	return slim_true;
}

void
TXMLTagAttribute_Init(TXMLTagAttribute *self)
{
	self->fString = slim_nil;
	TSpecArray_Initialize(&self->fItem, sizeof(TXMLTagAttrItem));
}

void
TXMLTagAttribute_Tidy(TXMLTagAttribute *self)
{
	TSpecArray_Finalize(&self->fItem);
}

/*
 * ObsoleteXMLReader
 */

slim_int
TObsoleteXMLReader_Parse(TObsoleteXMLReader *self, TObsoleteXMLReaderInput *in_input, slim_int in_max_stay)
{
	slim_int err;
	err = TXMLReader_Parse(&self->fBase.fBase, &in_input->fBase, in_max_stay);

	switch(err){
	case SLIM_READER_E_OK:
	case SLIM_READER_E_EOF:
		return SLIM_XML_SAX_E_OK;
	case SLIM_XMLREADER_E_PARSE:
		return SLIM_XML_SAX_E_MALFORMED;
	default:
		return err;
	}
}

slim_bool
TObsoleteXMLReader_Initialize(TObsoleteXMLReader *self, TTextXMLReaderClass *in_class)
{
	self->fClass = in_class;
	self->fUserData = slim_nil;
	if(!TTextXMLReader_Init(&self->fBase, self->fClass, (slim_opaque)self))
		return slim_false;

	ObsoleteXMLErrorHandler_Initialize(&self->fErrorHandlerClass);
	TObsoleteXMLErrorHandler_Init(&self->fErrorHandler, &self->fErrorHandlerClass, (slim_opaque)self);
	ObsoleteXMLContentHandler_Initialize(&self->fContentHandlerClass);
	TObsoleteXMLContentHandler_Init(&self->fContentHandler, &self->fContentHandlerClass, (slim_opaque)self);
	ObsoleteXMLLexicalHandler_Initialize(&self->fLexicalHandlerClass);
	TObsoleteXMLLexicalHandler_Init(&self->fLexicalHandler, &self->fLexicalHandlerClass, (slim_opaque)self);

	TXMLReader_SetErrorHandler(&self->fBase.fBase, &self->fErrorHandler.fBase);
	TXMLReader_SetContentHandler(&self->fBase.fBase, &self->fContentHandler.fBase);

	TXMLReader_SetProperty(&self->fBase.fBase, SLIM_T("http://xml.org/sax/properties/lexical-handler"), 45, (slim_opaque)&self->fLexicalHandler.fBase);

	return slim_true;
}

void
TObsoleteXMLReader_Tidy(TObsoleteXMLReader *self)
{
	TXMLReader_Tidy(&self->fBase.fBase);
}

void
TObsoleteXMLReader_SetErrorHandler(TObsoleteXMLReader *self, TObsoleteXMLErrorHandler *in_h )
{
	if(in_h->fWarning)
		self->fErrorHandler.fWarning = in_h->fWarning;
	if(in_h->fError)
		self->fErrorHandler.fError = in_h->fError;
	if(in_h->fFatalError)
		self->fErrorHandler.fFatalError = in_h->fFatalError;
}

void
TObsoleteXMLReader_SetContentHandler(TObsoleteXMLReader *self, TObsoleteXMLContentHandler *in_h)
{
	if(in_h->fStartDocument)
		self->fContentHandler.fStartDocument = in_h->fStartDocument;
	if(in_h->fEndDocument)
		self->fContentHandler.fEndDocument = in_h->fEndDocument;
	if(in_h->fStartElement)
		self->fContentHandler.fStartElement = in_h->fStartElement;
	if(in_h->fEndElement)
		self->fContentHandler.fEndElement = in_h->fEndElement;
	if(in_h->fCharacters)
		self->fContentHandler.fCharacters = in_h->fCharacters;
	if(in_h->fCharacters)
		self->fContentHandler.fCharacters = in_h->fCharacters;
	if(in_h->fIgnorableWhitespace)
		self->fContentHandler.fIgnorableWhitespace = in_h->fIgnorableWhitespace;
	if(in_h->fProcessingInstruction)
		self->fContentHandler.fProcessingInstruction = in_h->fProcessingInstruction;
	if(in_h->fSkippedEntity)
		self->fContentHandler.fSkippedEntity = in_h->fSkippedEntity;
}

void
TObsoleteXMLReader_SetLexicalHandler(TObsoleteXMLReader *self, TObsoleteXMLLexicalHandler *in_h)
{
	if(in_h->fComment)
		self->fLexicalHandler.fComment = in_h->fComment;
	if(in_h->fStartCDATA)
		self->fLexicalHandler.fStartCDATA = in_h->fStartCDATA;
	if(in_h->fEndCDATA)
		self->fLexicalHandler.fEndCDATA = in_h->fEndCDATA;
	if(in_h->fStartDTD)
		self->fLexicalHandler.fStartDTD = in_h->fStartDTD;
	if(in_h->fEndDTD)
		self->fLexicalHandler.fEndDTD = in_h->fEndDTD;

}


static slim_int
ObsoleteXMLReader_ObsoleteErrorToHandlerError(slim_int in_err)
{
	switch(in_err){
	case SLIM_XML_SAX_E_OK:
		return SLIM_TKHNDL_E_OK;
	case SLIM_XML_SAX_E_NOMEM:
		return SLIM_TKHNDL_E_NOMEM;
	case SLIM_XML_SAX_E_WOULDBLOCK:
		return SLIM_TKHNDL_E_WOULDBLOCK;
	default:
		return SLIM_TKHNDL_E_GENERIC;
	}
}

/* ErrorHandler */
static slim_int
TObsoleteXMLErrorHandler_Error(TXMLErrorHandler *base, TSAXParseException *in_e)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLErrorHandler *self = (TObsoleteXMLErrorHandler *)base;
	slim_int err;

	if(self->fError){
		err = (*self->fError)(reader->fUserData, SLIM_XML_SAX_E_MALFORMED, TSAXParseException_GetLineNumber(in_e), TSAXParseException_GetColumnNumber(in_e));
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TObsoleteXMLErrorHandler_FatalError(TXMLErrorHandler *base, TSAXParseException *in_e)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLErrorHandler *self = (TObsoleteXMLErrorHandler *)base;
	slim_int err;

	if(self->fFatalError){
		err = (*self->fFatalError)(reader->fUserData, SLIM_XML_SAX_E_MALFORMED, TSAXParseException_GetLineNumber(in_e), TSAXParseException_GetColumnNumber(in_e));
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TObsoleteXMLErrorHandler_Warning(TXMLErrorHandler *base, TSAXParseException *in_e)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLErrorHandler *self = (TObsoleteXMLErrorHandler *)base;
	slim_int err;

	if(self->fWarning){
		err = (*self->fWarning)(reader->fUserData, SLIM_XML_SAX_E_MALFORMED, TSAXParseException_GetLineNumber(in_e), TSAXParseException_GetColumnNumber(in_e));
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

void
TObsoleteXMLErrorHandler_Init(TObsoleteXMLErrorHandler *self, TObsoleteXMLErrorHandlerClass *in_class, slim_opaque in_userdata)
{
	TXMLErrorHandler_Init(&self->fBase, &in_class->fBase, in_userdata);
	self->fError = slim_nil;
	self->fWarning = slim_nil;
	self->fFatalError = slim_nil;
}

void
ObsoleteXMLErrorHandler_Initialize(TObsoleteXMLErrorHandlerClass *in_class)
{
	XMLErrorHandler_Initialize(&in_class->fBase);
	in_class->fBase.fError = TObsoleteXMLErrorHandler_Error;
	in_class->fBase.fFatalError = TObsoleteXMLErrorHandler_FatalError;
	in_class->fBase.fWarning = TObsoleteXMLErrorHandler_Warning;
}


/* ContentHandler */
static slim_int
TObsoleteXMLContentHandler_StartDocument(TXMLContentHandler *base)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLContentHandler *self = (TObsoleteXMLContentHandler *)base;
	slim_int err;

	if(self->fStartDocument){
		err = (*self->fStartDocument)(reader->fUserData);
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TObsoleteXMLContentHandler_EndDocument(TXMLContentHandler *base)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLContentHandler *self = (TObsoleteXMLContentHandler *)base;
	slim_int err;

	if(self->fEndDocument){
		err = (*self->fEndDocument)(reader->fUserData);
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TObsoleteXMLContentHandler_StartElement(TXMLContentHandler *base, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attr)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLContentHandler *self = (TObsoleteXMLContentHandler *)base;
	slim_int err;
	slim_bool ok;
	TXMLTagAttribute tag_attr;

	if(self->fStartElement){
		TXMLTagAttribute_Init(&tag_attr);
		TXMLAttributes_StartRead(in_attr);
		ok = TXMLTagAttribute_Build(&tag_attr, in_attr);
		if(ok){
			err = (*self->fStartElement)(reader->fUserData, in_uri, in_localname, in_qname, &tag_attr);
			err = ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
		}else{
			err = SLIM_TKHNDL_E_NOMEM;
		}
		TXMLTagAttribute_Tidy(&tag_attr);
		TXMLAttributes_EndRead(in_attr);
		return err;
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TObsoleteXMLContentHandler_EndElement(TXMLContentHandler *base, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLContentHandler *self = (TObsoleteXMLContentHandler *)base;
	slim_int err;

	if(self->fEndElement){
		err = (*self->fEndElement)(reader->fUserData, in_uri, in_localname, in_qname);
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TObsoleteXMLContentHandler_Characters(TXMLContentHandler *base, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLContentHandler *self = (TObsoleteXMLContentHandler *)base;
	slim_int err;

	if(self->fCharacters){
		err = (*self->fCharacters)(reader->fUserData, in_str + in_off, in_len);
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TObsoleteXMLContentHandler_IgnorableWhitespace(TXMLContentHandler *base, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLContentHandler *self = (TObsoleteXMLContentHandler *)base;
	slim_int err;

	if(self->fIgnorableWhitespace){
		err = (*self->fIgnorableWhitespace)(reader->fUserData, in_str + in_off, in_len);
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TObsoleteXMLContentHandler_ProcessingInstruction(TXMLContentHandler *base, slim_split_ss *in_target, slim_split_ss *in_data )
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLContentHandler *self = (TObsoleteXMLContentHandler *)base;
	slim_int err;

	if(self->fProcessingInstruction){
		err = (*self->fProcessingInstruction)(reader->fUserData, in_target, in_data);
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TObsoleteXMLContentHandler_SkippedEntity(TXMLContentHandler *base, slim_split_ss *in_name)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLContentHandler *self = (TObsoleteXMLContentHandler *)base;
	slim_int err;

	if(self->fSkippedEntity){
		err = (*self->fSkippedEntity)(reader->fUserData, in_name->s, in_name->len);
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

void
TObsoleteXMLContentHandler_Init(TObsoleteXMLContentHandler *self, TObsoleteXMLContentHandlerClass *in_class, slim_opaque in_userdata)
{
	TXMLContentHandler_Init(&self->fBase, &in_class->fBase, in_userdata);
	self->fStartDocument = slim_nil;
	self->fEndDocument = slim_nil;
	self->fStartElement = slim_nil;
	self->fEndElement = slim_nil;
	self->fCharacters = slim_nil;
	self->fIgnorableWhitespace = slim_nil;
	self->fProcessingInstruction = slim_nil;
	self->fSkippedEntity = slim_nil;
}

void
ObsoleteXMLContentHandler_Initialize(TObsoleteXMLContentHandlerClass *in_class)
{
	XMLContentHandler_Initialize(&in_class->fBase);
	in_class->fBase.fStartDocument = TObsoleteXMLContentHandler_StartDocument;
	in_class->fBase.fEndDocument = TObsoleteXMLContentHandler_EndDocument;
	in_class->fBase.fStartElement = TObsoleteXMLContentHandler_StartElement;
	in_class->fBase.fEndElement = TObsoleteXMLContentHandler_EndElement;
	in_class->fBase.fCharacters = TObsoleteXMLContentHandler_Characters;
	in_class->fBase.fIgnorableWhitespace = TObsoleteXMLContentHandler_IgnorableWhitespace;
	in_class->fBase.fProcessingInstruction = TObsoleteXMLContentHandler_ProcessingInstruction;
	in_class->fBase.fSkippedEntity = TObsoleteXMLContentHandler_SkippedEntity;
}

/* LexicalHandler */
static slim_int
TObsoleteXMLLexicalHandler_Comment(TXMLLexicalHandler *base, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLLexicalHandler *self = (TObsoleteXMLLexicalHandler *)base;
	slim_int err;

	if(self->fComment){
		err = (*self->fComment)(reader->fUserData, in_str + in_off, in_len);
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TObsoleteXMLLexicalHandler_StartCDATA(TXMLLexicalHandler *base)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLLexicalHandler *self = (TObsoleteXMLLexicalHandler *)base;
	slim_int err;

	if(self->fStartCDATA){
		err = (*self->fStartCDATA)(reader->fUserData);
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TObsoleteXMLLexicalHandler_EndCDATA(TXMLLexicalHandler *base)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLLexicalHandler *self = (TObsoleteXMLLexicalHandler *)base;
	slim_int err;

	if(self->fEndCDATA){
		err = (*self->fEndCDATA)(reader->fUserData);
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TObsoleteXMLLexicalHandler_StartDTD(TXMLLexicalHandler *base, slim_split_ss *in_name, slim_split_ss *in_pubid, slim_split_ss *in_sysid)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLLexicalHandler *self = (TObsoleteXMLLexicalHandler *)base;
	slim_int err;

	if(self->fStartDTD){
		err = (*self->fStartDTD)(reader->fUserData, in_name, in_pubid, in_sysid);
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TObsoleteXMLLexicalHandler_EndDTD(TXMLLexicalHandler *base)
{
	TObsoleteXMLReader *reader = (TObsoleteXMLReader *)base->fUserData;
	TObsoleteXMLLexicalHandler *self = (TObsoleteXMLLexicalHandler *)base;
	slim_int err;

	if(self->fEndDTD){
		err = (*self->fEndDTD)(reader->fUserData);
		return ObsoleteXMLReader_ObsoleteErrorToHandlerError(err);
	}
	return SLIM_TKHNDL_E_OK;
}

void
TObsoleteXMLLexicalHandler_Init(TObsoleteXMLLexicalHandler *self, TObsoleteXMLLexicalHandlerClass *in_class, slim_opaque in_userdata)
{
	TXMLLexicalHandler_Init(&self->fBase, &in_class->fBase, in_userdata);
	self->fComment = slim_nil;
	self->fStartCDATA = slim_nil;
	self->fEndCDATA = slim_nil;
	self->fStartDTD = slim_nil;
	self->fEndDTD = slim_nil;
}

void
ObsoleteXMLLexicalHandler_Initialize(TObsoleteXMLLexicalHandlerClass *in_class)
{
	XMLLexicalHandler_Initialize(&in_class->fBase);
	in_class->fBase.fComment = TObsoleteXMLLexicalHandler_Comment;
	in_class->fBase.fStartCDATA = TObsoleteXMLLexicalHandler_StartCDATA;
	in_class->fBase.fEndCDATA = TObsoleteXMLLexicalHandler_EndCDATA;
	in_class->fBase.fStartDTD = TObsoleteXMLLexicalHandler_StartDTD;
	in_class->fBase.fEndDTD = TObsoleteXMLLexicalHandler_EndDTD;	
}


