/*
	parser.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_PARSER_H
#define SLIM_WWW_PARSER_H

SLIM_BEGIN_C_LINKAGE

/*
 * ContentParser
 */

typedef struct TContentParserClass_ TContentParserClass;
struct TContentParserClass_ {
	slim_int fFlag;
	TI18NConverterClass *fI18NConverterClass;
	TMIMEInfoClass *fMIMEInfoClass;
	TURLSchemeInfoClass *fURLSchemeInfoClass;
	slim_int *fMaxStayTime;
	slim_bool (*fStartProc)(TContentParser *in_self, TContentParserClass *in_class, TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline, slim_bool in_restart);
	void (*fNotifyStartProc)(TContentParser *self);
	slim_int (*fParseProc)(TContentParser *in_self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_bool in_eod, slim_int *out_consume);
	void (*fTidyProc)(TContentParser *in_self);
	slim_int (*fProgressProc)(TContentParser *in_self);
	void (*fAbortProc)(TContentParser *in_self);
	void (*fTidyForRestartProc)(TContentParser *in_self);
	slim_int (*fRewindProc)(TContentParser *in_self);
	TCDATAFormatterClass *fCDATAFormatterClass;
	void (*fInitCDATAFormatter)(TContentParser *in_self);
	TContentDeterminerClass *fContentDeterminerClass;
	TxxMLSchemaStore *fSchemaStore;
	TxxMLSchema *(*fSelectDefaultSchema)(TContentParser *self, slim_int in_ml_id, TxxMLSchema *in_schema);
	slim_int (*fStartPartialParseProc)(TContentParser *in_self, slim_pix in_parent_pix, slim_bool in_text_mode);
	void (*fEndPartialParseProc)(TContentParser *in_self, slim_int in_err, slim_pix *out_partial_root_pix);
	slim_int (*fCreateElementProc)(TContentParser *in_self, slim_char *in_tag, slim_int in_len, slim_int in_charset, slim_pix *out_pix);
	slim_int (*fInsertBeforeNodeProc)(TContentParser *in_self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_start_pix, slim_pix in_child_end_pix);
	slim_int (*fReplaceChildNodeProc)(TContentParser *in_self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_pix in_old_pix);
	slim_int (*fRemoveChildNodeProc)(TContentParser *in_self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix);
	slim_int (*fReplaceElementProc)(TContentParser *in_self, slim_pix in_parent_pix, slim_int in_replace_type, slim_pix in_partial_root_pix, slim_opaque in_requester);
	slim_int (*fInsertElementProc)(TContentParser *in_self, slim_pix in_parent_pix, slim_int in_replace_type, slim_pix in_child_start_pix, slim_pix in_child_end_pix);
	slim_int (*fQueryUnchainProc)(TContentParser *in_self, TInvokerInfo *in_invoker, slim_pix in_pix);
	slim_int (*fNotifyUnchainProc)(TContentParser *in_self, slim_pix in_pix);
	slim_int (*fQueryModifyAttributeProc)(TContentParser *in_self, slim_pix in_outline_pix, TOutlineNameID *in_nameid, slim_int *out_flag);
	slim_int (*fNotifyModifyAttributeProc)(TContentParser *in_self, slim_pix in_outline_pix, TOutlineNameID *in_nameid, slim_char *in_value_s, slim_int in_value_len);
	slim_int (*fParseScriptProc)(TContentParser *in_self, slim_pix in_page_script_pix, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread);
};

#define SLIM_CONTPARSER_STARTED			0x00000001
#define SLIM_CONTPARSER_WAIT_RESTART	0x00000002

struct TContentParser_ {
	TContentParserClass *fClass;
	slim_int fFlag;
	TContent fContent;
	slim_int fContentType;
	TNetDoc *fNetDoc;
	TPageOutline *fPageOutline;
	TI18NConverter fI18NConverter;
	TCDATAFormatter fCDATAFormatter;
	TContentDeterminer fContentDeterminer;
	TxxMLSchema *fDefaultSchema;
	slim_int fExternalParsingContents;	/* if 0, now parsing TContentParser::fContent */
	slim_char *fInternalString;
	union {
		TContentReader Base;
		TBinaryContentReader Binary;
		TTextContentReader Text;
	}fContentReader;
};

/*
 * AnonymousParser
 */
typedef struct TAnonymousParser_ TAnonymousParser;
struct TAnonymousParser_ {
	TContentParser fBase;
	slim_opaque fUserData;
};

SLIM_END_C_LINKAGE

#endif
