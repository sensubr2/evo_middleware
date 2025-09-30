/*
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_xmlreader.c */

void TXMLAttrItem_Tidy(TXMLAttrItem *self);
slim_bool TXMLAttributes_LockUnlockX(TXMLAttributes *self, slim_int in_index, slim_char **out_str, slim_int *out_len, slim_int in_which, slim_bool in_lock);
slim_int TXMLAttributes_Append(TXMLAttributes *self, TFixedString in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname, slim_split_ss *in_val);
slim_bool TXMLAttributes_Initialize(TXMLAttributes *self);
void TXMLAttributes_Finalize(TXMLAttributes *self);
void XMLLocator_IncrPosition(slim_char *in_str, slim_int in_off, slim_int in_len, slim_int in_charset, slim_int *inout_line, slim_int *inout_column);
void XMLLocator_CalcPosition(slim_char *in_str, slim_int in_off, slim_int in_charset, slim_int *out_line, slim_int *out_column);
void TXMLLocator_SetPublicID(TXMLLocator *self, TFixedString in_pub_id);
void TXMLLocator_SetSystemID(TXMLLocator *self, TURLString in_sys_id);
void TXMLLocator_IncrPositionWithInput(TXMLLocator *self, TXMLReaderInput *in_input, slim_int in_len);
void TXMLLocator_UpdateInfoByInput(TXMLLocator *self, TXMLReaderInput *in_input);
void TXMLLocator_Initialize(TXMLLocator *self, slim_int in_line, slim_int in_column, TFixedString in_pub_id, TURLString in_sys_id);
void TXMLLocator_Finalize(TXMLLocator *self);
slim_int SAXParseException_NewExceptionID(slim_int in_type, slim_opaque in_err_id, TString *out_id);
TSAXParseException * SAXParseException_New(slim_char *in_exception_id, slim_int in_len, slim_int in_exception_type, TXMLLocator *in_locator);
void TSAXParseException_Delete(TSAXParseException *self);
void TXMLReader_NSMapItem_Finalize(TXMLReader_NSMapItem *self);
void TXMLReader_SetSAXParseException(TXMLReader *self, TSAXParseException *in_e);
void TXMLReader_NewAndHandleSAXParseException(TXMLReader *self, slim_int in_err_type, slim_opaque in_err_id);
slim_int TXMLReader_IncrDecrElementStackDepth(TXMLReader *self, slim_int in_which);
TFixedString TXMLReader_CurrentElementQName(TXMLReader *self);
slim_bool TXMLReader_PushElement(TXMLReader *self, slim_char *in_qname, slim_int in_len);
void TXMLReader_PopElement(TXMLReader *self);
void TXMLReader_ParseQName(TXMLReader *self, slim_char *in_s, slim_int in_len, slim_bool in_is_strict_mode, TFixedString *out_uri, slim_split_ss *out_localname);
void TXMLReader_ParseAttrQName(TXMLReader *self, slim_char *in_s, slim_int in_len, slim_bool in_is_strict_mode, TFixedString *out_uri, slim_split_ss *out_localname);
slim_int TXMLReader_SetGetStdFeature(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_bool in_enable, slim_bool *out_enabled);
slim_int TXMLReader_SetGetStdProperty(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_opaque in_data, slim_opaque *out_data);
slim_int TXMLReader_SetGetACSFeature(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_bool in_enable, slim_bool *out_enabled);
slim_int TXMLReader_SetGetACSProperty(TXMLReader *self, slim_char *in_name, slim_int in_len, slim_opaque in_data, slim_opaque *out_data);
void TXMLReader_NotifyEncoding(TXMLReader *self, slim_int in_charset);
slim_int TXMLReader_ConvertUnicode(TXMLReader *self, slim_char *out_buf, slim_int in_unicode, slim_int in_charset, slim_int in_case);
slim_bool TXMLReader_Init(TXMLReader *self, TXMLReaderClass *in_class, slim_opaque in_user_data);
void TXMLReader_Super_Tidy(TXMLReader *self);
void XMLReader_Initialize(TXMLReaderClass *in_class, XMLReader_TidyProc in_tidy, XMLReader_ParseOneProc in_parseone);
void XMLReader_Finalize(TXMLReaderClass *in_class);
slim_int TXMLReader_HandleToken_HandleLeadingSpace(TXMLReader *self, slim_char *in_str, slim_int in_len, slim_split_ss *out_ss);
slim_bool XMLReader_HandleToken_VerifyTrailingSpace(TxxMLTokenizer *in_tokenizer, TxxToken *in_token, TReaderInput *in_reader_input, slim_split_ss *inout_ss);
slim_bool TXMLReader_HandleToken_VerifyBeforeAfterRoot(TXMLReader *self, slim_int *out_result);
slim_int TXMLTokenizeModule_ParseOne(TXMLTokenizeModule *self, TXMLReaderInput *inout_input);
slim_int TTextXMLReader_HandleToken(TXMLTokenizeModule *in_self, TxxToken *in_token, TXMLReaderInput *in_input);
slim_int TXMLContentHandler_StartDocument(TXMLContentHandler *self);
slim_int TXMLContentHandler_EndDocument(TXMLContentHandler *self);
slim_int TXMLContentHandler_StartElement(TXMLContentHandler *self, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attr);
slim_int TXMLContentHandler_EndElement(TXMLContentHandler *self, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname);
slim_int TXMLContentHandler_Default_Characters(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len);
slim_int TXMLContentHandler_Characters(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len);
slim_int TXMLContentHandler_IgnorableWhitespace(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len);
slim_int TXMLContentHandler_ProcessingInstruction(TXMLContentHandler *self, slim_split_ss *in_target, slim_split_ss *in_data );
slim_int TXMLContentHandler_StartPrefixMapping(TXMLContentHandler *self, slim_split_ss *in_prefix, slim_split_ss *in_uri, slim_bool in_is_strict_mode);
slim_int TXMLContentHandler_EndPrefixMapping(TXMLContentHandler *self, slim_split_ss *in_prefix);
slim_int TXMLContentHandler_SkippedEntity(TXMLContentHandler *self, slim_split_ss *in_name);
void TXMLContentHandler_SetDocumentLocator(TXMLContentHandler *self, TXMLLocator *in_locator);
slim_int TXMLDTDHandler_NotationDecl(TXMLDTDHandler *self, slim_split_ss *in_name, slim_split_ss *in_pubid, slim_split_ss *in_sysid);
slim_int TXMLDTDHandler_UnparsedEntityDecl(TXMLDTDHandler *self, slim_split_ss *in_name, slim_split_ss *in_pubid, slim_split_ss *in_sysid, slim_split_ss *in_notation);
slim_int TXMLLexicalHandler_Comment(TXMLLexicalHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len);
slim_int TXMLLexicalHandler_StartCDATA(TXMLLexicalHandler *self);
slim_int TXMLLexicalHandler_EndCDATA(TXMLLexicalHandler *self);
slim_int TXMLLexicalHandler_StartDTD(TXMLLexicalHandler *self, slim_split_ss *in_name, slim_split_ss *in_pubid, slim_split_ss *in_sysid);
slim_int TXMLLexicalHandler_EndDTD(TXMLLexicalHandler *self);
slim_int TXMLLexicalHandler_StartEntity(TXMLLexicalHandler *self, slim_split_ss *in_name);
slim_int TXMLLexicalHandler_EndEntity(TXMLLexicalHandler *self, slim_split_ss *in_name);
slim_int TXMLDeclHandler_AttributeDecl(TXMLDeclHandler *self, slim_split_ss *in_elem_name, slim_split_ss *in_attr_name, slim_split_ss *in_type, slim_split_ss *in_mode, slim_split_ss *in_value);
slim_int TXMLDeclHandler_ElementDecl(TXMLDeclHandler *self, slim_split_ss *in_name, slim_split_ss *in_model);
slim_int TXMLDeclHandler_ExternalEntityDecl(TXMLDeclHandler *self, slim_split_ss *in_name, slim_split_ss *in_pub_id, slim_split_ss *in_sys_id);
slim_int TXMLDeclHandler_InternalEntityDecl(TXMLDeclHandler *self, slim_split_ss *in_name, slim_split_ss *in_value);

/* slim_tokenizer_wbxml.c */

slim_int TWBXMLStringTable_SetTable(TWBXMLStringTable *self, slim_byte *in_str, slim_int in_len, slim_int in_charset);
slim_bool TWBXMLStringTable_Lock(TWBXMLStringTable *self, slim_int in_offset, slim_char **out_s, slim_int *out_len);
void TWBXMLStringTable_Unlock(TWBXMLStringTable *self);
slim_bool TWBXMLStringTable_Init(TWBXMLStringTable *self);
void TWBXMLStringTable_Tidy(TWBXMLStringTable *self);
void TWBXMLToken_Tidy(TWBXMLToken *self);
slim_char * WBXMLTokenizer_GetWellKnownPublicID(slim_int in_id);
slim_int WBXMLTokenizer_ReadAttribute(slim_split_ss *inout_ss, slim_bool in_start, slim_int in_charset, slim_char *in_termchar, slim_int *inout_tag_page, slim_int *inout_attr_page, TWBXMLToken *out_token);

/* slim_wbxmlreader.c */

slim_int TBinaryXMLReader_HandleEntity(TBinaryXMLReader *self, slim_int in_code);
slim_int TBinaryXMLReader_HandleToken(TXMLTokenizeModule *in_self, TxxToken *in_token, TXMLReaderInput *in_input);
slim_bool TWBXMLTokenResolver_SetPublicID(TWBXMLTokenResolver *in_self, slim_char *in_s, slim_int in_len);
slim_int TWBXMLTokenResolver_HandleExtensionTag(TWBXMLTokenResolver *in_self, TBinaryXMLReader *in_reader, TWBXMLTokenResolverArg *in_arg);
slim_int TWBXMLTokenResolver_GetExtensionAttrValString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg);
slim_bool TWBXMLTokenResolver_GetTagString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg);
slim_bool TWBXMLTokenResolver_GetAttrStartString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg);
slim_bool TWBXMLTokenResolver_GetAttrValString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg);
slim_int TWBXMLTokenResolver_ResolveStringInContent(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg);
slim_int TWBXMLTokenResolver_ResolveStringAttrVal(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg);
slim_int TWBXMLTokenResolver_ResolveEntity(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg);
slim_int TWBXMLTokenResolver_FormatOpaqueAttrVal(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg);

/* slim_xml_writer.c */

#ifdef SLIM_CONFIG_USE_XML_WRITER
slim_bool TXMLWAttributeItem_InitSS(TXMLWAttributeItem* self, slim_char* in_name, slim_int in_name_len, slim_char* in_val, slim_int in_val_len, slim_char* in_nsuri, slim_int in_nsuri_len);
void TXMLWAttributeItem_Tidy(TXMLWAttributeItem* self);
slim_bool TXMLWNamespaceDeclItem_InitSS(TXMLWNamespaceDeclItem* self, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_nsprefix, slim_int in_nsprefix_len);
void TXMLWNamespaceDeclItem_Tidy(TXMLWNamespaceDeclItem* self);
slim_bool TXMLWElementItem_InitSS(TXMLWElementItem* self, TTree* in_tree, slim_char* in_name, slim_int in_name_len, slim_char* in_nsuri, slim_int in_nsuri_len);
slim_bool TXMLWStack_Init(TXMLWStack* self);
void TXMLWStack_Tidy(TXMLWStack* self);
slim_bool TXMLWStack_HasItem(TXMLWStack* self);
TFixedString TXMLWStack_ElementName(TXMLWStack* self);
TFixedString TXMLWStack_ElementNamespace(TXMLWStack* self);
slim_pix TXMLWStack_FirstNSDecl(TXMLWStack* self);
slim_pix TXMLWStack_FirstAttr(TXMLWStack* self);
slim_int TXMLWStack_PushSS(TXMLWStack* self, slim_char* in_name, slim_int in_name_len, slim_char* in_nsuri, slim_int in_nsuri_len);
void TXMLWStack_Pop(TXMLWStack* self);
slim_int TXMLWStack_AppendAttrSS(TXMLWStack* self, slim_char* in_name, slim_int in_name_len, slim_char* in_val, slim_int in_val_len, slim_char* in_nsuri, slim_int in_nsuri_len);
slim_int TXMLWStack_AppendNSDeclSS(TXMLWStack* self, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_nsprefix, slim_int in_nsprefix_len, slim_int in_charset);
slim_int TXMLWStringOutput_WriteEscapeSS(TXMLWStringOutput self, slim_char* in_s, slim_int in_len);
slim_bool XMLWriter_IsValidCDataSS(slim_char* in_s, slim_int in_len, slim_int in_charset);
slim_bool XMLWriter_IsValidNameSS(slim_char *in_s, slim_int in_len, slim_int in_charset);
slim_bool XMLWriter_IsValidValueSS(slim_char *in_s, slim_int in_len, slim_int in_charset);
slim_bool XMLWriter_IsValidNameCS(slim_char *in_s, slim_int in_charset);
slim_int TXMLWriter_StartDocumentwithcanonical(TXMLWriter self);
slim_int TXMLWriter_AddAttributeSSX(TXMLWriter self, slim_char* in_nsuri, slim_int in_nsuri_len, slim_char* in_name, slim_int in_name_len, slim_char* in_val, slim_int in_val_len, slim_bool in_checkprefix);
#endif
