/*
	slim_content_determiner_std.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

struct ContentDeterminer_TokenHandlerArg_ {
	TContentDeterminer *fDeterminer;
	slim_int fDTDMIMEType;
	slim_int fXMLNSMIMEType;
	slim_int fTagNameMIMEType;
	slim_int fCharSet;
	slim_int fHandledNodes;
	slim_bool fHasXMLDecl;
};
typedef struct ContentDeterminer_TokenHandlerArg_ ContentDeterminer_TokenHandlerArg;

enum {
	SLIM_CONTDTMN_STD_HANDLED_NONE = 0,
	SLIM_CONTDTMN_STD_HANDLED_XMLDECL,
	SLIM_CONTDTMN_STD_HANDLED_DTD,
	SLIM_CONTDTMN_STD_HANDLED_ROOTTAG,
	SLIM_CONTDTMN_STD_HANDLED_enums
};

#define SLIM_CONTDTMN_STD_MAX_STAY SLIM_CONTENTPARSER_MAX_STAY_TIME

static slim_int
TContentHandler_Standard_Read(TContentDeterminer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod,
							  TTokenHandler *in_handler, ContentDeterminer_TokenHandlerArg *in_arg)
{
	THTMLTokenizer tokenizer;
	THTMLTokenizerClass tokenizer_class;
	TReader reader;
	TReaderInput input;
	slim_int result;

	/* Ugh! should share the class obj in the TBrowser */
	HTMLTokenizer_Initialize(&tokenizer_class);
	TTokenizer_Init(&tokenizer.fBase.fBase, &tokenizer_class.fBase.fBase);
	THTMLTokenizer_AutomaticModeControl(&tokenizer, slim_true);

	in_arg->fDeterminer = self;
	in_arg->fDTDMIMEType = SLIM_MIME_UNCERTAIN;
	in_arg->fXMLNSMIMEType = SLIM_MIME_UNCERTAIN;
	in_arg->fTagNameMIMEType = SLIM_MIME_UNCERTAIN;
	in_arg->fCharSet = SLIM_CHARSET_UNCERTAIN;
	in_arg->fHandledNodes = SLIM_CONTDTMN_STD_HANDLED_NONE;
	in_arg->fHasXMLDecl = slim_false;

	TReader_Initialize(&reader, &tokenizer.fBase.fBase, in_handler, (slim_opaque)in_arg);
	TReaderInput_Initialize(&input, in_data, in_len, SLIM_CHARSET_UNKNOWN, in_eod);

	result = TReader_Parse(&reader, &input, -1);
	TReader_Tidy(&reader);
	TTokenizer_Tidy(&tokenizer.fBase.fBase);
	HTMLTokenizer_Finalize(&tokenizer_class);
	return result;
}

static slim_int
ContentDeterminer_GuessTextByXMLNS(slim_char *in_elem_s, slim_int in_elem_len, slim_char *in_attr_s, slim_int in_attr_len)
{
	TNSURIInfo *info;
	slim_split_ss ss[3];
	slim_char *prefix_s;
	slim_int prefix_len, errflag, errcode;
	slim_bool found;

	SLIM_SPLIT_SS_SET(ss[0], in_elem_s, in_elem_len);
	if (slim_splboth_char(ss, SLIM_C(':'))) {
		prefix_s = ss[1].s;
		prefix_len = ss[1].len;
	} else {
		prefix_s = slim_nil;
		prefix_len = 0;
	}

	SLIM_SPLIT_SS_SET(ss[0], in_attr_s, in_attr_len);
	slim_ss_zapwhite(&ss[0].s, &ss[0].len);
	while (ss[0].len > 0) {
		if (xxMLTokenizer_SplitAttribute(ss, slim_true, SLIM_xxMLTKNZ_FLAG_AS_XML, &errflag, &errcode) != SLIM_TKNZ_E_DETERMINED)
			break;
		if (prefix_s == slim_nil) {
			found = slim_ss_streq_ss(ss[2].s, ss[2].len, SLIM_T("xmlns"), 5);
		} else {
			found = slim_ss_prefix_ss(ss[2].s, ss[2].len, SLIM_T("xmlns:"), 6)
				&& slim_ss_streq_ss(ss[2].s + 6, ss[2].len - 6, prefix_s, prefix_len);
		}
		if (found) {
			info = NSURIInfo_CaseFindSS(ss[1].s, ss[1].len);
			if (info == slim_nil)
				return SLIM_MIME_UNKNOWN;
			switch (info->fxxMLSchemaID) {
			case SLIM_xxMLSCHEMA_XHTML:
				return SLIM_MIME_APPLICATION_XHTML;
			case SLIM_xxMLSCHEMA_RDF:
				return SLIM_MIME_APPLICATION_RDF;
			case SLIM_xxMLSCHEMA_RSS_NONRDF:
				return SLIM_MIME_APPLICATION_RSS;
			case SLIM_xxMLSCHEMA_ATOM:
				return SLIM_MIME_APPLICATION_ATOM;
			case SLIM_xxMLSCHEMA_SMIL:
				return SLIM_MIME_TEXT_SMIL;
			case SLIM_xxMLSCHEMA_SVG:
				return SLIM_MIME_IMAGE_SVG;
			default:
				return SLIM_MIME_UNKNOWN;
			}
		}
	}
	return SLIM_MIME_UNCERTAIN;
}

static slim_int
TGuessTextTokenHandler_HandleToken(TTokenHandler *self, TxxToken *in_token, slim_opaque in_user_data)
{
	ContentDeterminer_TokenHandlerArg *arg = (ContentDeterminer_TokenHandlerArg *)in_user_data;
	TxxMLToken *token = (TxxMLToken *)in_token;
	slim_split_ss encoding, pid[3];
	TCharSetInfo *chset_info;

	switch(token->fBase.fType){
	case SLIM_xxMLTOKEN_TYPE_PI:
		if(arg->fHandledNodes >= SLIM_CONTDTMN_STD_HANDLED_XMLDECL)
			break;
		if(!slim_ss_streq_ss(token->u.PI.fTarget.s, token->u.PI.fTarget.len, SLIM_T("xml"), 3))
			break;
		encoding.len = 0;
		/* Set the 4th argument to slim_true for strict mode. */
		if(!XMLTokenizer_ParseXMLDecl(
			token->u.PI.fData.s, token->u.PI.fData.len, SLIM_CHARSET_UTF_8 /* Ugh! */,
			slim_true, slim_nil, &encoding, slim_nil)){
			/* invalid xml decl */
			break;
		}
		arg->fHandledNodes = SLIM_CONTDTMN_STD_HANDLED_XMLDECL;
		arg->fHasXMLDecl = slim_true;
		if(arg->fDeterminer->fDetectedCharSet != SLIM_CHARSET_UNKNOWN)
			break;
		chset_info = CharSetInfo_Find(encoding.s, encoding.len);
		if(!chset_info || chset_info->fBase.fID == SLIM_CHARSET_UNKNOWN)
			break;
		arg->fDeterminer->fDetectedCharSet = chset_info->fBase.fID;
		break;
	case SLIM_xxMLTOKEN_TYPE_DTD:
		if(arg->fHandledNodes >= SLIM_CONTDTMN_STD_HANDLED_DTD)
			break;
		arg->fHandledNodes = SLIM_CONTDTMN_STD_HANDLED_DTD;
		if(slim_ss_streq_ss(token->u.DTD.fName.s, token->u.DTD.fName.len, SLIM_T("html"), 4)){
			/* check XHTML DTD */
			SLIM_SPLIT_SS_SET(pid[0], token->u.DTD.fPublic.s, token->u.DTD.fPublic.len);
			if(pid[0].s == slim_nil || pid[0].len <= 0){
				arg->fDTDMIMEType = SLIM_MIME_TEXT_HTML;
			}else if (slim_splafter_str(&pid[0], SLIM_T("//DTD XHTML "))){
				arg->fDTDMIMEType = SLIM_MIME_APPLICATION_XHTML;
			}else if (slim_splafter_str(&pid[1], SLIM_T("//DTD WML 2.0"))){
				arg->fDTDMIMEType = SLIM_MIME_APPLICATION_XHTML;
			}else{
				arg->fDTDMIMEType = SLIM_MIME_TEXT_HTML;
			}
		}else if(slim_ss_istreq_ss(token->u.DTD.fName.s, token->u.DTD.fName.len, SLIM_T("html"), 4)){
			arg->fDTDMIMEType = SLIM_MIME_TEXT_HTML;
		}else if(slim_ss_streq_ss(token->u.DTD.fName.s, token->u.DTD.fName.len, SLIM_T("rdf:RDF"), 7)){
			arg->fDTDMIMEType = SLIM_MIME_APPLICATION_RDF;
		}else if(slim_ss_streq_ss(token->u.DTD.fName.s, token->u.DTD.fName.len, SLIM_T("rss"), 3)){
			arg->fDTDMIMEType = SLIM_MIME_APPLICATION_RSS;
		}else if(slim_ss_streq_ss(token->u.DTD.fName.s, token->u.DTD.fName.len, SLIM_T("wml"), 3)){
			arg->fDTDMIMEType = SLIM_MIME_TEXT_WML;
		}else if(slim_ss_streq_ss(token->u.DTD.fName.s, token->u.DTD.fName.len, SLIM_T("smil"), 4)){
			arg->fDTDMIMEType = SLIM_MIME_TEXT_SMIL;
		}else if(slim_ss_streq_ss(token->u.DTD.fName.s, token->u.DTD.fName.len, SLIM_T("svg"), 3)){
			arg->fDTDMIMEType = SLIM_MIME_IMAGE_SVG;
		}
		break;
	case SLIM_xxMLTOKEN_TYPE_StartTag:
	case SLIM_xxMLTOKEN_TYPE_EmptyTag:
		if(arg->fHandledNodes < SLIM_CONTDTMN_STD_HANDLED_ROOTTAG) {
			arg->fHandledNodes = SLIM_CONTDTMN_STD_HANDLED_ROOTTAG;
			/* check namespace URI of root element */
			arg->fXMLNSMIMEType = ContentDeterminer_GuessTextByXMLNS(token->u.Tag.fName.s, token->u.Tag.fName.len,
				token->u.Tag.fAttrs.s, token->u.Tag.fAttrs.len);
			if(arg->fXMLNSMIMEType != SLIM_MIME_UNCERTAIN)
				return SLIM_TKHNDL_E_WOULDBLOCK;
			/* check tag name of root element */
			if(slim_ss_streq_ss(token->u.Tag.fName.s, token->u.Tag.fName.len, SLIM_T("rdf:RDF"), 7)
				|| slim_ss_streq_ss(token->u.Tag.fName.s, token->u.Tag.fName.len, SLIM_T("RDF"), 3)){
				arg->fTagNameMIMEType = SLIM_MIME_APPLICATION_RDF;
			}else if(slim_ss_streq_ss(token->u.Tag.fName.s, token->u.Tag.fName.len, SLIM_T("rss"), 3)){
				arg->fTagNameMIMEType = SLIM_MIME_APPLICATION_RSS;
			}else if(slim_ss_streq_ss(token->u.Tag.fName.s, token->u.Tag.fName.len, SLIM_T("feed"), 4)){
				arg->fTagNameMIMEType = SLIM_MIME_APPLICATION_ATOM;
			}else if(slim_ss_streq_ss(token->u.Tag.fName.s, token->u.Tag.fName.len, SLIM_T("wml"), 3)){
				arg->fTagNameMIMEType = SLIM_MIME_TEXT_WML;
			}else if(slim_ss_streq_ss(token->u.Tag.fName.s, token->u.Tag.fName.len, SLIM_T("smil"), 4)){
				arg->fTagNameMIMEType = SLIM_MIME_TEXT_SMIL;
			}else if(slim_ss_streq_ss(token->u.Tag.fName.s, token->u.Tag.fName.len, SLIM_T("svg"), 3)){
				arg->fTagNameMIMEType = SLIM_MIME_IMAGE_SVG;
			}
			if(arg->fTagNameMIMEType != SLIM_MIME_UNCERTAIN)
				return SLIM_TKHNDL_E_WOULDBLOCK;
		}
		if(slim_ss_istreq_ss(token->u.Tag.fName.s, token->u.Tag.fName.len, SLIM_T("html"), 4)
			|| slim_ss_istreq_ss(token->u.Tag.fName.s, token->u.Tag.fName.len, SLIM_T("head"), 4)
			|| slim_ss_istreq_ss(token->u.Tag.fName.s, token->u.Tag.fName.len, SLIM_T("body"), 4)){
			arg->fTagNameMIMEType = SLIM_MIME_TEXT_HTML;
			return SLIM_TKHNDL_E_WOULDBLOCK;
		}
		break;
	default:
		break;
	}
	return SLIM_TKHNDL_E_OK;
}

slim_int
TContentDeterminer_Standard_GuessText(TContentDeterminer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod)
{
	TTokenHandlerClass handler_class;
	TTokenHandler handler;
	ContentDeterminer_TokenHandlerArg arg;
	slim_int result;

	TokenHandler_Initialize(&handler_class, TGuessTextTokenHandler_HandleToken);
	TTokenHandler_Initialize(&handler, &handler_class);

	result = TContentHandler_Standard_Read(self, in_data, in_len, in_eod, &handler, &arg);
	if(result != SLIM_READER_E_EOF && result != SLIM_READER_E_WOULDBLOCK && result != SLIM_READER_E_IOSLEEP)
		return SLIM_MIME_UNKNOWN;
	if(arg.fXMLNSMIMEType != SLIM_MIME_UNCERTAIN)
		return arg.fXMLNSMIMEType;
	if(!in_eod && arg.fHandledNodes < SLIM_CONTDTMN_STD_HANDLED_ROOTTAG)
		return SLIM_MIME_UNCERTAIN;	/* wait for xmlns of root tag */
	if(arg.fDTDMIMEType != SLIM_MIME_UNCERTAIN)
		return arg.fDTDMIMEType;
	return arg.fTagNameMIMEType;
}

static slim_int
TDetectCharSetTokenHandler_HandleToken(TTokenHandler *self, TxxToken *in_token, slim_opaque in_user_data)
{
	ContentDeterminer_TokenHandlerArg *arg = (ContentDeterminer_TokenHandlerArg *)in_user_data;
	TxxMLToken *token = (TxxMLToken *)in_token;
	slim_bool has_httpequiv, has_content;
	slim_split_ss attr_ss[SLIM_SPLIT_HTMLATTR_SPLITS];
	slim_int chset;
	slim_split_ss encoding;
	TCharSetInfo *chset_info;

	switch(token->fBase.fType){
	case SLIM_xxMLTOKEN_TYPE_PI:
		if(arg->fHandledNodes >= SLIM_CONTDTMN_STD_HANDLED_XMLDECL)
			break;
		if(!slim_ss_streq_ss(token->u.PI.fTarget.s, token->u.PI.fTarget.len, SLIM_T("xml"), 3))
			break;
		encoding.len = 0;
		/* Set the 4th argument to slim_true for strict mode. */
		if(!XMLTokenizer_ParseXMLDecl(
			token->u.PI.fData.s, token->u.PI.fData.len, SLIM_CHARSET_UTF_8,
			slim_true, slim_nil, &encoding, slim_nil)){
			/* invalid xml */
			break;
		}
		arg->fHandledNodes = SLIM_CONTDTMN_STD_HANDLED_XMLDECL;
		arg->fHasXMLDecl = slim_true;
		chset_info = CharSetInfo_Find(encoding.s, encoding.len);
		if(!chset_info || chset_info->fBase.fID == SLIM_CHARSET_UNKNOWN)
			break;
		arg->fCharSet = chset_info->fBase.fID;
		return SLIM_TKHNDL_E_WOULDBLOCK;
	case SLIM_xxMLTOKEN_TYPE_StartTag:
	case SLIM_xxMLTOKEN_TYPE_EmptyTag:
		if(!slim_ss_istreq_ss(token->u.Tag.fName.s, token->u.Tag.fName.len, SLIM_T("meta"), 4))
			break;
		/* parse meta tag */
		slim_www_split_html_attr_first(token->u.Tag.fAttrs.s, token->u.Tag.fAttrs.len, attr_ss);
		has_httpequiv = has_content = slim_false; chset = SLIM_CHARSET_UNKNOWN;
		while (slim_www_split_html_attr_next(attr_ss)){
			if(slim_ss_istreq_ss(
				attr_ss[SLIM_SPLIT_HTMLATTR_NAME].s, attr_ss[SLIM_SPLIT_HTMLATTR_NAME].len, SLIM_T("http-equiv"), 10)){
				has_httpequiv = slim_true;
			}else if(slim_ss_istreq_ss(
				attr_ss[SLIM_SPLIT_HTMLATTR_NAME].s, attr_ss[SLIM_SPLIT_HTMLATTR_NAME].len, SLIM_T("content"), 7)){
				MIMEInfo_ReadContentTypeHeader(arg->fDeterminer->fClass->fMIMEInfoClass, attr_ss[SLIM_SPLIT_HTMLATTR_VALUE].s, attr_ss[SLIM_SPLIT_HTMLATTR_VALUE].len, slim_nil, &chset);
				has_content = slim_true;
			}
			if(has_httpequiv && has_content)
				break;
		}
		if(has_httpequiv && has_content && chset != SLIM_CHARSET_UNKNOWN){
			arg->fCharSet = chset;
			return SLIM_TKHNDL_E_WOULDBLOCK;
		}
		break;
	default:
		break;
	}
	return SLIM_TKHNDL_E_OK;
}

slim_int
TContentDeterminer_Standard_DetectCharSet(TContentDeterminer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod)
{
	TTokenHandlerClass handler_class;
	TTokenHandler handler;
	ContentDeterminer_TokenHandlerArg arg;
	slim_int result;

	if (!MIMEInfo_IDIsHTML(self->fClass->fMIMEInfoClass, self->fAdoptedMIMEType) &&
		!MIMEInfo_IDIsXML(self->fClass->fMIMEInfoClass, self->fAdoptedMIMEType)    ) {
		return SLIM_CHARSET_UNKNOWN;
	}

	TokenHandler_Initialize(&handler_class, TDetectCharSetTokenHandler_HandleToken);
	TTokenHandler_Initialize(&handler, &handler_class);

	result = TContentHandler_Standard_Read(self, in_data, in_len, in_eod, &handler, &arg);
	if(result != SLIM_READER_E_EOF && result != SLIM_READER_E_WOULDBLOCK && result != SLIM_READER_E_IOSLEEP)
		return SLIM_CHARSET_UNKNOWN;
	return arg.fCharSet;
}
