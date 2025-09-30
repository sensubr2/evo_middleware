/*
	slim_outline_builder.c
	Copyright(c) 2004-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/libxml.h>
#include <slim/libwww.h>
#include <slim/private/www/ml/svg/outlineb.h>

#ifdef SLIM_CONFIG_USE_SVG

#ifdef SLIM_CONFIG_OUTLINEB_DEBUG
#define SLIM_OUTLINEB_DP(x) SLIM_DP(x)
#else
#define SLIM_OUTLINEB_DP(x)
#endif

SLIM_ROM TxxMLElementInfo cSlim_ElementInfo_Unknown = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TOKEN_ID_UNKNOWN, 9}
};

SLIM_ROM TxxMLAttrInfo cSlim_AttrInfo_Unknown = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TOKEN_ID_UNKNOWN, 9 }
};

static slim_int
XMLOutlineBuilder_HandleStartDTD(TXMLLexicalHandler *self, slim_split_ss *in_name,
								 slim_split_ss *in_pubid, slim_split_ss *in_sysid)
{
	TXMLOutlineBuildCookie *olb_cookie = (TXMLOutlineBuildCookie*)self->fUserData;
	slim_int err;

	SLIM_OUTLINEB_DP(("StartDTD"));
	err = TPageOutline_SetDocType(olb_cookie->fPageOutline, in_name, in_pubid, in_sysid);
	return (err != SLIM_E_NOMEM) ? SLIM_SAXHNDL_E_OK : SLIM_SAXHNDL_E_NOMEM;
}

/*
 * SAX event handlers
 */

slim_int
XMLOutlineBuilder_HandleStartDocument(TXMLContentHandler *self)
{
	TXMLOutlineBuildCookie *olb_cookie = (TXMLOutlineBuildCookie*)self->fUserData;

	SLIM_OUTLINEB_DP(("StartDocument"));
	olb_cookie->fOnCData = slim_false;
	olb_cookie->fCurrentElement = TPageOutline_Root(olb_cookie->fPageOutline);
	TPageOutline_SetReadable(olb_cookie->fPageOutline, TPageOutline_Root(olb_cookie->fPageOutline), SLIM_DOWN); 
	return SLIM_SAXHNDL_E_OK;
}

slim_int
XMLOutlineBuilder_HandleEndDocument(TXMLContentHandler *self)
{
	TXMLOutlineBuildCookie *olb_cookie = (TXMLOutlineBuildCookie*)self->fUserData;

	SLIM_OUTLINEB_DP(("EndDocument"));
	TPageOutline_SetReadable(olb_cookie->fPageOutline, TPageOutline_Root(olb_cookie->fPageOutline), SLIM_UP); 
	return SLIM_SAXHNDL_E_OK;
}


static slim_int
XMLOutlineBuilder_CurrentOffset(TXMLOutlineBuildCookie *in_cookie)
{
	slim_int offset;
	TPageOutline* outline;

	/* 
	 * this is slightly different from other ML module and
	 * need further investigation
	 */
	outline = in_cookie->fPageOutline;
    offset  = TPageOutline_ContentLength(outline);

	return offset;
}

slim_int
XMLOutlineBuilder_HandleStartElement(TXMLContentHandler *self, slim_split_ss *in_namespaceURI,
									 slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attr)
{
	slim_pix pix = slim_pix_nil;
	slim_pix attr_pix = slim_pix_nil;
	TOutlineAttributes *outline_attr;
	TOutlineNameID nameid;
	slim_int i, ret = SLIM_SAXHNDL_E_OK, offset, kind, dummy;
	slim_bool ok = slim_true;
	TxxMLElementInfo *xxml_element_info;
	TMarkupInfo* ml_info;
	TXMLOutlineBuildCookie *olb_cookie = (TXMLOutlineBuildCookie*)self->fUserData;

	SLIM_PTR_UNINITIALIZE(xxml_element_info);
	
	SLIM_OUTLINEB_DP(("StartElement"));

	/* Prepare element NameID */
	ml_info = XMLOutlineBuilder_FindMarkupInfo(olb_cookie, in_namespaceURI);
	SLIM_ASSERT(ml_info);
	if (TMarkupInfo_DoesUseFS(ml_info)) {
		ok = TMarkupInfo_InitNameIDFS(ml_info, &nameid, in_localname->s, in_localname->len);
		if (!ok)
			ret = SLIM_SAXHNDL_E_NOMEM;
	} else {
		xxml_element_info = TMarkupInfo_FindElementBySS(ml_info, in_localname->s, in_localname->len);
		if(!xxml_element_info && !olb_cookie->fDoesIgnoreUnknowns)
			xxml_element_info = (TxxMLElementInfo *)&cSlim_ElementInfo_Unknown;
		if(xxml_element_info){
			ok = TMarkupInfo_InitNameIDTK(ml_info, &nameid, &xxml_element_info->fBase);
			SLIM_ASSERT(ok);
		} else {
			SLIM_OUTLINEB_DP(("Unknown tag"));
			TXMLReader_NewAndHandleSAXParseException(olb_cookie->fXMLReader, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("element"));
			ok = slim_false;
			ret = SLIM_SAXHNDL_E_PARSE;
		}
	}

	if (ok) {
		if (TXMLAttributes_GetLength(in_attr) > 0) {
			/* Make a new TOutlineAttributes */
			attr_pix = TPageOutline_NewOutlineAttributes(olb_cookie->fPageOutline, TXMLAttributes_GetLength(in_attr));
			if (attr_pix) {
				outline_attr = TPageOutline_LockItem(olb_cookie->fPageOutline, attr_pix);
				TXMLAttributes_StartRead(in_attr);
				for (i=0; i < TXMLAttributes_GetLength(in_attr); i++) {
					slim_split_ss ss;
					TOutlineNameID attr_nameid;
					TXMLAttributes_GetLocalName(in_attr, i, &ss.s, &ss.len);
					if (TMarkupInfo_DoesUseFS(ml_info)) {
						ok = TMarkupInfo_InitNameIDFS(ml_info, &attr_nameid, ss.s, ss.len);
						if (!ok) {
							ret = SLIM_SAXHNDL_E_NOMEM;
							break;
						}
					} else {
						TxxMLAttrInfo *xxml_attr_info = TMarkupInfo_FindAttrByIDSS(ml_info, xxml_element_info->fBase.fID, ss.s, ss.len);
						if (!xxml_attr_info && !olb_cookie->fDoesIgnoreUnknowns)
							xxml_attr_info = (TxxMLAttrInfo *)&cSlim_AttrInfo_Unknown;
						if (xxml_attr_info) {
							ok = TMarkupInfo_InitNameIDTK(ml_info, &attr_nameid, &xxml_attr_info->fBase);
							SLIM_ASSERT(ok);
						} else {
							SLIM_OUTLINEB_DP(("Unknown attr"));
							TXMLReader_NewAndHandleSAXParseException(olb_cookie->fXMLReader, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("attribute"));
							ok = slim_false;
							ret = SLIM_SAXHNDL_E_PARSE;
							break;
						}
					}
					TXMLAttributes_GetValue(in_attr, i, &ss.s, &ss.len);
					kind = TOutlineNameID_CheckSpecialAttr(&nameid, &attr_nameid, &dummy);
					ok = TOutlineAttributes_AppendItem(outline_attr, olb_cookie->fPageOutline, &attr_nameid, ss.s, ss.len, kind);
					TOutlineNameID_Tidy(&attr_nameid);
					if (!ok) {
						ret = SLIM_SAXHNDL_E_NOMEM;
						break;
					}
				}
				TXMLAttributes_EndRead(in_attr);
				TPageOutline_UnlockItem(olb_cookie->fPageOutline, attr_pix);
			} else {
				ok = slim_false;
				ret = SLIM_SAXHNDL_E_NOMEM;
			}
		}
		if (ok) {
			/* Make a new element */
			offset = XMLOutlineBuilder_CurrentOffset(olb_cookie);
			pix = TPageOutline_NewMarkupElement(olb_cookie->fPageOutline, &nameid, attr_pix, offset);
			if (pix) {
				/* Chain */
				TPageOutline_ChainChildLast(olb_cookie->fPageOutline, olb_cookie->fCurrentElement, pix);
				olb_cookie->fCurrentElement = pix;
				TPageOutline_SetReadable(olb_cookie->fPageOutline, pix, SLIM_DOWN);
				ret = SLIM_SAXHNDL_E_OK;
			} else {
				ret = SLIM_SAXHNDL_E_NOMEM;
			}
		}
		TOutlineNameID_Tidy(&nameid);
	}
	return ret;
}
slim_int
XMLOutlineBuilder_HandleEndElement(TXMLContentHandler *self, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, slim_split_ss *in_qname)
{
	TXMLOutlineBuildCookie *olb_cookie = (TXMLOutlineBuildCookie*)self->fUserData;

	SLIM_OUTLINEB_DP(("EndElement"));
	TPageOutline_SetReadable(olb_cookie->fPageOutline, olb_cookie->fCurrentElement, SLIM_UP);
	olb_cookie->fCurrentElement = TPageOutline_ParentItem(olb_cookie->fPageOutline, olb_cookie->fCurrentElement);

	return SLIM_SAXHNDL_E_OK;
}
slim_int
XMLOutlineBuilder_HandleCharacters(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	slim_pix pix;
	TXMLOutlineBuildCookie *olb_cookie = (TXMLOutlineBuildCookie*)self->fUserData;

	SLIM_OUTLINEB_DP(("Characters"));

	if (olb_cookie->fOnCData) {
	pix = TPageOutline_MAppendCDATAText(olb_cookie->fPageOutline, olb_cookie->fCurrentElement, in_str+in_off, in_len);
	} else {
	pix = TPageOutline_MAppendDefaultText(olb_cookie->fPageOutline, olb_cookie->fCurrentElement, in_str+in_off, in_len);
	}

	if (!pix)
		return SLIM_SAXHNDL_E_NOMEM;

	return SLIM_SAXHNDL_E_OK;
}
slim_int
XMLOutlineBuilder_HandleIgnorableWhitespace(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	SLIM_OUTLINEB_DP(("IgnorableWhitespace"));
	return SLIM_SAXHNDL_E_OK;
}


/*
 * Lexical event handlers
 */

static slim_int
XMLOutlineBuilder_HandleStartCDATA(TXMLLexicalHandler *self)
{
	TXMLOutlineBuildCookie *olb_cookie = (TXMLOutlineBuildCookie*)self->fUserData;
	olb_cookie->fOnCData = slim_true;
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
XMLOutlineBuilder_HandleEndCDATA(TXMLLexicalHandler *self)
{
	TXMLOutlineBuildCookie *olb_cookie = (TXMLOutlineBuildCookie*)self->fUserData;
	olb_cookie->fOnCData = slim_false;
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
XMLOutlineBuilder_HandleStartEntity(TXMLLexicalHandler *self, slim_split_ss *in_name)
{
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
XMLOutlineBuilder_HandleEndEntity(TXMLLexicalHandler *self, slim_split_ss *in_name)
{
	return SLIM_SAXHNDL_E_OK;
}

/*
 * Initialize and Finalize
 */

void
XMLOutlineBuilder_Initialize(TXMLContentHandlerClass *in_content_handler_class, TXMLLexicalHandlerClass *in_lexical_handler_class)
{
	/* Content handler */
	XMLContentHandler_Initialize(in_content_handler_class);
	in_content_handler_class->fStartDocument = XMLOutlineBuilder_HandleStartDocument;
	in_content_handler_class->fEndDocument = XMLOutlineBuilder_HandleEndDocument;
	in_content_handler_class->fStartElement = XMLOutlineBuilder_HandleStartElement;
	in_content_handler_class->fEndElement = XMLOutlineBuilder_HandleEndElement;
	in_content_handler_class->fCharacters = XMLOutlineBuilder_HandleCharacters;
	in_content_handler_class->fIgnorableWhitespace = XMLOutlineBuilder_HandleIgnorableWhitespace;
	in_content_handler_class->fProcessingInstruction = slim_nil;
	/* Lexical handler */
	XMLLexicalHandler_Initialize(in_lexical_handler_class);
	in_lexical_handler_class->fStartCDATA = XMLOutlineBuilder_HandleStartCDATA;
	in_lexical_handler_class->fEndCDATA = XMLOutlineBuilder_HandleEndCDATA;
	in_lexical_handler_class->fStartDTD = XMLOutlineBuilder_HandleStartDTD;
	in_lexical_handler_class->fEndDTD = slim_nil;
	in_lexical_handler_class->fComment = slim_nil;
	in_lexical_handler_class->fStartEntity = XMLOutlineBuilder_HandleStartEntity;
	in_lexical_handler_class->fEndEntity = XMLOutlineBuilder_HandleEndEntity;

}

void
XMLOutlineBuilder_Finalize(TXMLContentHandlerClass *in_content_handler_class, TXMLLexicalHandlerClass *in_lexical_handler_class)
{
	XMLContentHandler_Finalize(in_content_handler_class);
	XMLLexicalHandler_Finalize(in_lexical_handler_class);
}

void
XMLOutlineBuilder_InitHandler(TXMLContentHandler *in_content_handler, TXMLContentHandlerClass *in_content_handler_class,
					   TXMLLexicalHandler *in_lexical_handler, TXMLLexicalHandlerClass *in_lexical_handler_class,
					   TXMLOutlineBuildCookie *olb_cookie)
{
	TXMLContentHandler_Init(in_content_handler, in_content_handler_class, (slim_opaque)olb_cookie);
	TXMLLexicalHandler_Init(in_lexical_handler, in_lexical_handler_class, (slim_opaque)olb_cookie);
}


void
XMLOutlineBuilder_TidyHandler(TXMLContentHandler *in_content_handler, TXMLLexicalHandler *in_lexical_handler)
{

	TXMLContentHandler_Tidy(in_content_handler);
	TXMLLexicalHandler_Tidy(in_lexical_handler);
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
