/*
	slim_parser_rss.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/www/ml/feed/rssel.h>
#include <slim/private/www/ml/feed/rssat.h>

#ifdef SLIM_CONFIG_USE_RSS

/* RSSRDFSchema */

static TxxMLElementInfo *
RSSRDFSchema_DefaultFindElementByX(slim_char *in_s, slim_int in_len_or_id)
{
	TRSSElementInfo *info;

	if (in_s)
		info = RSSElementInfo_CaseFindSS(in_s, in_len_or_id);
	else if (0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_RSSEL_TOKENS)
		info = RSSElementInfo_GetItem(in_len_or_id);
	else
		info = slim_nil;
	if (info && !(info->fFlag & SLIM_RSS_ELAT_MASK_RDF))
		info = slim_nil;
	return (TxxMLElementInfo *)info;
}

static TxxMLAttrInfo *
RSSRDFSchema_DefaultFindAttrByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	return slim_nil;
}

static slim_bool
RSSRDFSchema_DefaultIsKnownNameSpace(slim_char *in_uri, slim_int in_len)
{
	TNSURIInfo *info;
	info = NSURIInfo_CaseFindSS(in_uri, in_len);
	return (info && TNSURIInfo_xxMLSchemaID(info) == SLIM_xxMLSCHEMA_RSS_RDF);
}

static slim_int
TRSSRDFSchema_FindAttr2ByX(TxxMLSchema *self, slim_char *in_elem_uri_s, slim_int in_elem_uri_len, slim_char *in_elem_s, slim_int in_elem_len_or_id,
	TxxMLSchema *in_attr_schema_info, slim_char *in_attr_uri_s, slim_int in_attr_uri_len, slim_char *in_attr_s, slim_int in_attr_len_or_id,
	TxxMLSchema **out_schema_info, TxxMLAttrInfo **out_attr_info)
{
	TxxMLAttrInfo *attr_info;

	if (in_attr_schema_info) {
		attr_info = TxxMLSchema_FindAttrByX(in_attr_schema_info, in_elem_s, in_elem_len_or_id, in_attr_s, in_attr_len_or_id);
		if (attr_info) {
			*out_schema_info = in_attr_schema_info;
			*out_attr_info = attr_info;
			return SLIM_E_OK;
		}
	}
	*out_schema_info = self;
	*out_attr_info = (*self->fFindAttrByX)(in_elem_s, in_elem_len_or_id, in_attr_s, in_attr_len_or_id);
	return SLIM_E_OK;
}

void
TRSSRDFSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id)
{
	TxxMLSchema_Initialize(self, in_schema_id, SLIM_xxML_RSS,
		RSSRDFSchema_DefaultFindElementByX, RSSRDFSchema_DefaultFindAttrByX,
		RSSRDFSchema_DefaultIsKnownNameSpace, slim_nil);
	self->fFindAttr2ByX = TRSSRDFSchema_FindAttr2ByX;
}

/* RSSNonRDFSchema */

static TxxMLElementInfo *
RSSNonRDFSchema_DefaultFindElementByX(slim_char *in_s, slim_int in_len_or_id)
{
	TRSSElementInfo *info;

	if (in_s)
		info = RSSElementInfo_CaseFindSS(in_s, in_len_or_id);
	else if (0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_RSSEL_TOKENS)
		info = RSSElementInfo_GetItem(in_len_or_id);
	else
		info = slim_nil;
	if (info && !(info->fFlag & SLIM_RSS_ELAT_MASK_NONRDF))
		info = slim_nil;
	return (TxxMLElementInfo *)info;
}

static TxxMLAttrInfo *
RSSNonRDFSchema_DefaultFindAttrByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	if(in_s)
		return (TxxMLAttrInfo *)RSSAttrInfo_CaseFindSS(in_s, in_len_or_id);
	else if(0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_RSSAT_TOKENS)
		return (TxxMLAttrInfo *)RSSAttrInfo_GetItem(in_len_or_id);
	return slim_nil;
}

static slim_bool
RSSNonRDFSchema_DefaultIsKnownNameSpace(slim_char *in_uri, slim_int in_len)
{
	TNSURIInfo *info;
	info = NSURIInfo_CaseFindSS(in_uri, in_len);
	return (info && TNSURIInfo_xxMLSchemaID(info) == SLIM_xxMLSCHEMA_RSS_NONRDF);
}

static slim_bool
RSSNonRDFSchema_DefaultIsKnownPublicID(slim_char *in_s, slim_int in_len)
{
	return (slim_ss_streq_ss(in_s, in_len, SLIM_T("-//Netscape Communications//DTD RSS 0.91//EN"), 44));
}

static slim_int
TRSSNonRDFSchema_FindAttr2ByX(TxxMLSchema *self, slim_char *in_elem_uri_s, slim_int in_elem_uri_len, slim_char *in_elem_s, slim_int in_elem_len_or_id,
	TxxMLSchema *in_attr_schema_info, slim_char *in_attr_uri_s, slim_int in_attr_uri_len, slim_char *in_attr_s, slim_int in_attr_len_or_id,
	TxxMLSchema **out_schema_info, TxxMLAttrInfo **out_attr_info)
{
	TxxMLAttrInfo *attr_info;

	if (in_attr_schema_info) {
		attr_info = TxxMLSchema_FindAttrByX(in_attr_schema_info, in_elem_s, in_elem_len_or_id, in_attr_s, in_attr_len_or_id);
		if (attr_info) {
			*out_schema_info = in_attr_schema_info;
			*out_attr_info = attr_info;
			return SLIM_E_OK;
		}
	}
	*out_schema_info = self;
	*out_attr_info = (*self->fFindAttrByX)(in_elem_s, in_elem_len_or_id, in_attr_s, in_attr_len_or_id);
	return SLIM_E_OK;
}

void
TRSSNonRDFSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id)
{
	TxxMLSchema_Initialize(self, in_schema_id, SLIM_xxML_RSS,
		RSSNonRDFSchema_DefaultFindElementByX, RSSNonRDFSchema_DefaultFindAttrByX,
		RSSNonRDFSchema_DefaultIsKnownNameSpace, RSSNonRDFSchema_DefaultIsKnownPublicID);
	self->fFindAttr2ByX = TRSSNonRDFSchema_FindAttr2ByX;
}


/* RSS parser */
static slim_bool
TRSSParser_Start(TContentParser *base, TContentParserClass *in_class,
				 TContent in_content, TNetDoc *in_netdoc,
				 TPageOutline *in_outline, slim_bool in_restart)
{
	TXMLContentParser *self = (TXMLContentParser *)base;
	if (!TXMLContentParser_Initialize(base, in_class, in_content, SLIM_xxMLSCHEMA_RSS_NONRDF))
		return slim_false;
	self->fEntityFlag |= SLIM_XMLCNTPARSER_USE_HTMLENTITIES;
	if (!TXMLContentParser_OpenDocument(self, SLIM_MIME_APPLICATION_RSS))
		return slim_false;
	return slim_true;
}

static TxxMLSchema *
TRSSParser_SelectDefaultSchema(TContentParser *base, slim_int in_ml_id, TxxMLSchema *in_schema)
{
	TxxMLSchema *schema;

	switch (in_ml_id) {
	case SLIM_xxML_RSS:
	case SLIM_xxML_ANON:
		schema = TContentParser_FindSchemaBySchemaID(base, SLIM_xxMLSCHEMA_RSS_NONRDF);
		break;
	case SLIM_xxML_DUBLIN_CORE:
		schema = TContentParser_FindSchemaBySchemaID(base, SLIM_xxMLSCHEMA_DUBLIN_CORE);
		break;
	case SLIM_xxML_SYNDICATION:
		schema = TContentParser_FindSchemaBySchemaID(base, SLIM_xxMLSCHEMA_SYNDICATION);
		break;
	case SLIM_xxML_CONTENT:
		schema = TContentParser_FindSchemaBySchemaID(base, SLIM_xxMLSCHEMA_CONTENT);
		break;
	default:
		schema = TContentParser_FindInfoByID(base, in_ml_id)->fDefaultSchema;
		break;
	}
	return schema;
}

static slim_int
TRSSParser_NotifyStartElement(TXMLContentParser *self, slim_pix in_parent_pix,
							  TOutlineNameID *in_nameid,
							  slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix,
							  slim_pix in_attr_pix, slim_int in_offset)
{
	slim_pix pix;

	switch (TOutlineNameID_xxMLID(in_nameid)) {
	case SLIM_xxML_XHTML:
		if (TPageOutline_CheckRSSMobileLink(self->fBase.fPageOutline, in_parent_pix, in_nameid))
			break;
		/* fall through */
	case SLIM_xxML_HTML:
#ifdef SLIM_CONFIG_USE_SMIL
	case SLIM_xxML_SMIL:
#endif
#ifdef SLIM_CONFIG_USE_SVG
	case SLIM_xxML_SVG:
#endif
		self->fElementsDepth++;
		return TXMLContentParser_StartXMLText(self);
	default:
		break;
	}

	pix = TPageOutline_AppendXMLElement(self->fBase.fPageOutline, in_parent_pix, in_nameid, in_namespaceURI, in_prefix, in_attr_pix, in_offset);
	if (pix == slim_pix_nil)
		return SLIM_TKHNDL_E_NOMEM;
	self->fCurrentElement = pix;
	self->fElementsDepth++;
	return SLIM_TKHNDL_E_OK;
}

void
RSSParser_Initialize(TRSSParserClass *in_class, TURLSchemeInfoClass *in_scheme_class,
					 TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class,
					 TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time,
					 TTextXMLReaderClass *in_textxmlreader)
{
	XMLContentParser_Initialize((TXMLContentParserClass *)in_class, in_scheme_class,
		in_cdatafmt_class, in_dtmn_class, in_schema_store, in_max_stay_time, in_textxmlreader);
	in_class->fBase.fBase.fStartProc = TRSSParser_Start;
	in_class->fBase.fBase.fSelectDefaultSchema = TRSSParser_SelectDefaultSchema;
	in_class->fBase.fNotifyStartElementProc = TRSSParser_NotifyStartElement;
}

void
RSSParser_Finalize(TRSSParserClass *in_class)
{
	XMLContentParser_Finalize((TXMLContentParserClass *)in_class);
}

#endif /* SLIM_CONFIG_USE_RSS */
