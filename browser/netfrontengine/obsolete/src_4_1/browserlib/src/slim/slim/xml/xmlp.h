/*
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_xmlreader.c */

SLIM_API slim_int TXMLAttributes_GetLength(TXMLAttributes *self);
SLIM_API slim_bool TXMLAttributes_StartRead(TXMLAttributes *self);
SLIM_API void TXMLAttributes_EndRead(TXMLAttributes *self);
SLIM_API TFixedString TXMLAttributes_GetURI(TXMLAttributes *self, slim_int in_index);
SLIM_API slim_bool TXMLAttributes_GetX(TXMLAttributes *self, slim_int in_index, slim_char **out_str, slim_int *out_len, slim_int in_which);
SLIM_API slim_int TXMLAttributes_GetIndexByX(TXMLAttributes *self, TFixedString in_uri, slim_split_ss *in_name, slim_bool in_qname);
SLIM_API void TXMLReaderInput_SetEncoding(TXMLReaderInput *self, slim_int in_encoding);
SLIM_API slim_int TXMLReaderInput_GetEncoding(TXMLReaderInput *self);
SLIM_API void TXMLReaderInput_Update(TXMLReaderInput *self, slim_char *in_str, slim_int in_len, slim_bool in_EOF);
SLIM_API slim_bool TXMLReaderInput_SetPublicID(TXMLReaderInput *self, slim_char *in_id, slim_int in_len);
SLIM_API slim_bool TXMLReaderInput_SetSystemID(TXMLReaderInput *self, slim_char *in_id, slim_int in_len);
SLIM_API void TXMLReaderInput_Initialize(TXMLReaderInput *self, slim_char *in_str, slim_int in_len, slim_int in_encoding, slim_bool in_EOF);
SLIM_API void TXMLReaderInput_Finalize(TXMLReaderInput *self);
SLIM_API slim_bool TSAXParseException_Initialize(TSAXParseException *self, slim_char *in_exception_id, slim_int in_len, slim_int in_exception_type, TXMLLocator *in_locator);
SLIM_API void TSAXParseException_Finalize(TSAXParseException *self);
SLIM_API slim_int TXMLReader_ParseOne(TXMLReader *self, TXMLReaderInput *inout_input);
SLIM_API slim_int TXMLReader_Parse(TXMLReader *self, TXMLReaderInput *inout_input, slim_int in_max_stay);
SLIM_API slim_int TXMLReader_SetFeature(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_bool in_enable);
SLIM_API slim_int TXMLReader_GetFeature(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_bool *out_enabled);
SLIM_API slim_int TXMLReader_SetProperty(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_opaque in_data);
SLIM_API slim_int TXMLReader_GetProperty(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_opaque *out_data);
SLIM_API void TXMLReader_Tidy(TXMLReader *self);
SLIM_API slim_bool TTextXMLReader_Init(TTextXMLReader *self, TTextXMLReaderClass *in_class, slim_opaque in_userdata);
SLIM_API void TextXMLReader_Initialize(TTextXMLReaderClass *in_class, TXMLTokenizerClass *in_tokenizer_class);
SLIM_API void TextXMLReader_Finalize(TTextXMLReaderClass *in_class);
SLIM_API slim_int TXMLErrorHandler_Warning(TXMLErrorHandler *self, TSAXParseException *in_e);
SLIM_API slim_int TXMLErrorHandler_Error(TXMLErrorHandler *self, TSAXParseException *in_e);
SLIM_API slim_int TXMLErrorHandler_FatalError(TXMLErrorHandler *self, TSAXParseException *in_e);
SLIM_API void TXMLErrorHandler_Tidy(TXMLErrorHandler *self);
SLIM_API void TXMLErrorHandler_Init(TXMLErrorHandler *self, TXMLErrorHandlerClass *in_class, slim_opaque in_userdata);
SLIM_API void XMLErrorHandler_Initialize(TXMLErrorHandlerClass *in_class);
SLIM_API void XMLErrorHandler_Finalize(TXMLErrorHandlerClass *in_class);
SLIM_API void TXMLContentHandler_Tidy(TXMLContentHandler *self);
SLIM_API void TXMLContentHandler_Init(TXMLContentHandler *self, TXMLContentHandlerClass *in_class, slim_opaque in_userdata);
SLIM_API void XMLContentHandler_Initialize(TXMLContentHandlerClass *in_class);
SLIM_API void XMLContentHandler_Finalize(TXMLContentHandlerClass *in_class);
SLIM_API void TXMLDTDHandler_Tidy(TXMLDTDHandler *self);
SLIM_API void TXMLDTDHandler_Init(TXMLDTDHandler *self, TXMLDTDHandlerClass *in_class, slim_opaque in_userdata);
SLIM_API void XMLDTDHandler_Initialize(TXMLDTDHandlerClass *in_class);
SLIM_API void XMLDTDHandler_Finalize(TXMLDTDHandlerClass *in_class);
SLIM_API void TXMLLexicalHandler_Tidy(TXMLLexicalHandler *self);
SLIM_API void TXMLLexicalHandler_Init(TXMLLexicalHandler *self, TXMLLexicalHandlerClass *in_class, slim_opaque in_userdata);
SLIM_API void XMLLexicalHandler_Initialize(TXMLLexicalHandlerClass *in_class);
SLIM_API void XMLLexicalHandler_Finalize(TXMLLexicalHandlerClass *in_class);
SLIM_API void TXMLDeclHandler_Tidy(TXMLDeclHandler *self);
SLIM_API void TXMLDeclHandler_Init(TXMLDeclHandler *self, TXMLDeclHandlerClass *in_class, slim_opaque in_userdata);
SLIM_API void XMLDeclHandler_Initialize(TXMLDeclHandlerClass *in_class);
SLIM_API void XMLDeclHandler_Finalize(TXMLDeclHandlerClass *in_class);

/* slim_tokenizer_wbxml.c */

SLIM_API void WBXMLTokenizer_Initialize(TWBXMLTokenizerClass *in_class);
SLIM_API void WBXMLTokenizer_Finalize(TWBXMLTokenizerClass *in_class);

/* slim_wbxmlreader.c */

SLIM_API slim_bool TBinaryXMLReader_Init(TBinaryXMLReader *self, TBinaryXMLReaderClass *in_class, TWBXMLTokenResolver* in_resolver, slim_opaque in_userdata);
SLIM_API slim_int TBinaryXMLReader_GetCharacterEncoding(TBinaryXMLReader *self);
SLIM_API void BinaryXMLReader_Initialize(TBinaryXMLReaderClass *in_class, TWBXMLTokenizerClass *in_tokenizer_class);
SLIM_API void BinaryXMLReader_Finalize(TBinaryXMLReaderClass *in_class);
SLIM_API void TWBXMLTokenResolverArg_Init(TWBXMLTokenResolverArg *self);
SLIM_API void TWBXMLTokenResolverArg_Tidy(TWBXMLTokenResolverArg *self);
SLIM_API slim_bool TWBXMLTokenResolver_Init(TWBXMLTokenResolver *self, TWBXMLTokenResolverClass *in_class, slim_opaque in_userdata);
SLIM_API void TWBXMLTokenResolver_Tidy(TWBXMLTokenResolver *self);
SLIM_API void WBXMLTokenResolver_Initialize(TWBXMLTokenResolverClass *in_class);
SLIM_API void WBXMLTokenResolver_Finalize(TWBXMLTokenResolverClass *in_class);

/* slim_xml_writer.c */

#ifdef SLIM_CONFIG_USE_XML_WRITER
SLIM_API TXMLWStringOutput XMLWStringOutput_New(void);
SLIM_API void TXMLWStringOutput_Delete(TXMLWStringOutput self);
SLIM_API void TXMLWStringOutput_SetCharset(TXMLWStringOutput self, slim_int in_charset);
SLIM_API slim_int TXMLWStringOutput_WriteSS(TXMLWStringOutput self, slim_char *in_s, slim_int in_len);
SLIM_API slim_int TXMLWStringOutput_WriteTS(TXMLWStringOutput self, TString in_ts);
SLIM_API slim_int TXMLWStringOutput_WriteFS(TXMLWStringOutput self, TFixedString in_fs);
SLIM_API void TXMLWStringOutput_LockString(TXMLWStringOutput self, slim_char **out_s, slim_int *out_len);
SLIM_API void TXMLWStringOutput_UnlockString(TXMLWStringOutput self);
SLIM_API void TXMLWStringOutput_Consume(TXMLWStringOutput self, slim_int *out_length);
SLIM_API TXMLWriter XMLWriter_New(slim_int in_charset, TXMLWStringOutput in_output);
SLIM_API void TXMLWriter_Delete(TXMLWriter self);
SLIM_API slim_int TXMLWriter_StartDocument(TXMLWriter self);
SLIM_API slim_int TXMLWriter_EndDocument(TXMLWriter self);
SLIM_API slim_int TXMLWriter_StartElementSS(TXMLWriter self, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_s, slim_int in_len);
SLIM_API slim_int TXMLWriter_EndElement(TXMLWriter self);
SLIM_API slim_int TXMLWriter_AddTextSS(TXMLWriter self, slim_char* in_s, slim_int in_len);
SLIM_API slim_int TXMLWriter_AddCDataSS(TXMLWriter self, slim_char* in_s, slim_int in_len);
SLIM_API slim_int TXMLWriter_AddAttributeSSInt(TXMLWriter self, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_name, slim_int in_name_len, slim_int in_val);
SLIM_API slim_int TXMLWriter_AddAttributeSS(TXMLWriter self, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_name, slim_int in_name_len, slim_char* in_val, slim_int in_val_len);
SLIM_API slim_int TXMLWriter_AddNamespaceSS(TXMLWriter self, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_nsprefix, slim_int in_nsprefix_len);
SLIM_API slim_int TXMLWriter_LastError(TXMLWriter self);
SLIM_API slim_int TXMLWriter_Flush(TXMLWriter self);
#endif
