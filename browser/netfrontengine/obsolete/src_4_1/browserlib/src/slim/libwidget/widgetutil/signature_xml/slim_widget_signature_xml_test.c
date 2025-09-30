/*
	nf_widget_signature_xml_test.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/widget/widgetutil/widgetutil.h>
#include <slim/private/widget/widgetutil/signature_xml/wsgtxml.h>

#ifdef SLIM_CONFIG_DEBUG_WIDGET_SIGNATURE_XML_PARSER_TEST

#define SIGNATURE_PARSER_TEST_BUFLEN 10240

static void
WidgetSignatureXMLParser_TEST_W3C_valid(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"\n	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_no_signature(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	slim_int len, result;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"\n	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_unknown_root(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<foo>foo1</foo>"
		"<Signature>\n"
		"	<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>\n"
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"<Signature>\n");

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_W3C_no_ns(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_W3C_unknown_ns(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	slim_int len, result;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='foo'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"\n	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_unknown_elements(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n"
		"	<foo>foo1<bar>bar1</bar></foo>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<foo>foo1<bar>bar1</bar></foo>"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<foo>foo1<bar>bar1</bar></foo>"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=\n"
		"				<foo>foo1<bar>bar1</bar></foo>\n"
		"			</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"\n	<SignatureValue>MC0E~LE=\n"
		"		<foo>foo1<bar>bar1</bar></foo>\n"
		"	</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<foo>foo1<bar>bar1</bar></foo>\n"
		"		<X509Data>\n"
		"			<foo>foo1<bar>bar1</bar></foo>\n"
		"			<X509Certificate>MI...lVN\n"
		"				<foo>foo1<bar>bar1</bar></foo>\n"
		"			</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_signature2(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"\n	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n"
		"	<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315#WithComments'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='index.html'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='config.xml'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>\n"
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI.+.lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_signedinfo2(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315#WithComments'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>\n"
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_no_signedinfo(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	slim_int len, result;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
	SLIM_ASSERT(info.fReferences == 0);
	SLIM_ASSERT(info.fSignedInfo == slim_nil);
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_no_start_signedinfo(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	slim_int len, result;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"\n	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_no_end_signedinfo(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	slim_int len, result;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>");

	xml_tail = SLIM_T(
		"\n	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_no_canonicalizationmethod(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_canonicalizationmethod2(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315#WithComments'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_canonicalizationmethod_no_algorithm(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod />\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_canonicalizationmethod_unknown_algorithm(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod Algorithm='foo'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_canonicalizationmethod_1space_algorithm(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm=' http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 1);
	TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, 0, &reference);
	SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
	SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
	SLIM_ASSERT(reference.fDigestValue != slim_nil);
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_canonicalizationmethod_1space_algorithm_1space(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm=' http://www.w3.org/TR/2001/REC-xml-c14n-20010315 '/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 1);
	TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, 0, &reference);
	SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
	SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
	SLIM_ASSERT(reference.fDigestValue != slim_nil);
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_canonicalizationmethod_4space_algorithm_4space(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='    http://www.w3.org/TR/2001/REC-xml-c14n-20010315    '/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 1);
	TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, 0, &reference);
	SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
	SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
	SLIM_ASSERT(reference.fDigestValue != slim_nil);
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_canonicalizationmethod_LF_algorithm(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='\n"
		"						http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>  j6...8nk=  </DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 1);
	TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, 0, &reference);
	SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
	SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
	SLIM_ASSERT(reference.fDigestValue != slim_nil);
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_canonicalizationmethod_Tab_algorithm(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='\thttp://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>  j6...8nk=  </DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 1);
	TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, 0, &reference);
	SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
	SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
	SLIM_ASSERT(reference.fDigestValue != slim_nil);
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_no_signaturemethod(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_signaturemethod2(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#ssa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_signaturemethod_no_algorithm(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod />\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#ssa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_signaturemethod_unknown_algorithm(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod Algorithm='foo'/>\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_no_reference(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	slim_int len, result;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 0);
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_reference_no_uri(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI=''>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(reference.fURI == slim_nil);
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_digestmethod2(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestMethod Algorithm='foo'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_no_digestmethod(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	slim_int len, result;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_digestmethod_no_algorithm(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod />\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_digestmethod_unknown_algorithm(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='foo'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_no_digestvalue(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n"
		"	<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"		</Reference>\n"
		"	</SignedInfo>\n"
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);

	len = slim_strlen(xml);

	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);

}

static void
WidgetSignatureXMLParser_TEST_digestvalue_no_text(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='foo'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue></DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue == slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_no_signaturevalue(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='foo'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(info.fSignatureValue == slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_signaturevalue_no_text(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='foo'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue></SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(info.fSignatureValue == slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_keyinfo2(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	SLIM_ASSERT(TCertList_Length(info.fCertList) == 1);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_no_keyinfo(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<X509Data>\n"
		"		<X509Certificate>MI...lVN</X509Certificate>\n"
		"	</X509Data>\n"
		"</Signature>");
	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList == slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_X509data2(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	SLIM_ASSERT(TCertList_Length(info.fCertList) == 1);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_no_X509data(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='foo'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Certificate>MI...lVN</X509Certificate>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList == slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_X509certificate2(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	SLIM_ASSERT(TCertList_Length(info.fCertList) == 2);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_no_X509certificate(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");
	
	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='foo'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList == slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_X509certificate_no_text(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='foo'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate></X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList == slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

static void
WidgetSignatureXMLParser_TEST_dsp_namespace(TWidgetSignatureXMLParserClass *in_class)
{
	TWidgetSignatureXMLParser parser;
	TWidgetSignatureXMLInfo info;
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int len, result, i;
	slim_char xml[SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo, *xml_tail;

	xml_head = SLIM_T(
		"<?xml version='1.0' encoding='UTF-8'?>\n"
		"<Signature xmlns='http://www.w3.org/2009/xmldsig-properties'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail = SLIM_T(
		"\n	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail);

	len = slim_strlen(xml);

	TWidgetSignatureXMLParser_Initialize(&parser, in_class);
	TWidgetSignatureXMLInfo_Initialize(&info);
	result = TWidgetSignatureXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(info.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(info.fReferences == 3);
	for (i = 0; i < info.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&info, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(info.fSignedInfo, info.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(info.fSignatureValue != slim_nil);
	SLIM_ASSERT(info.fCertList != slim_nil);
	result = TWidgetSignatureXMLInfo_CheckSignatureInfo(&info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetSignatureXMLInfo_Finalize(&info);
	TWidgetSignatureXMLParser_Finalize(&parser);
}

SLIM_API void
WidgetSignatureXMLParser_TEST(void)
{
	TWidgetSignatureXMLParserClass parser_class;

	WidgetSignatureXMLParser_Initialize(&parser_class);
	WidgetSignatureXMLParser_TEST_W3C_valid(&parser_class);
	WidgetSignatureXMLParser_TEST_no_signature(&parser_class);
	WidgetSignatureXMLParser_TEST_unknown_root(&parser_class);
	WidgetSignatureXMLParser_TEST_W3C_no_ns(&parser_class);
	WidgetSignatureXMLParser_TEST_W3C_unknown_ns(&parser_class);
	WidgetSignatureXMLParser_TEST_unknown_elements(&parser_class);
	WidgetSignatureXMLParser_TEST_signature2(&parser_class);
	WidgetSignatureXMLParser_TEST_signedinfo2(&parser_class);
	WidgetSignatureXMLParser_TEST_no_signedinfo(&parser_class);
	WidgetSignatureXMLParser_TEST_no_start_signedinfo(&parser_class);
	WidgetSignatureXMLParser_TEST_no_end_signedinfo(&parser_class);
	WidgetSignatureXMLParser_TEST_no_canonicalizationmethod(&parser_class);
	WidgetSignatureXMLParser_TEST_canonicalizationmethod2(&parser_class);
	WidgetSignatureXMLParser_TEST_canonicalizationmethod_no_algorithm(&parser_class);
	WidgetSignatureXMLParser_TEST_canonicalizationmethod_unknown_algorithm(&parser_class);
	WidgetSignatureXMLParser_TEST_canonicalizationmethod_1space_algorithm(&parser_class);
	WidgetSignatureXMLParser_TEST_canonicalizationmethod_1space_algorithm_1space(&parser_class);
	WidgetSignatureXMLParser_TEST_canonicalizationmethod_4space_algorithm_4space(&parser_class);
	WidgetSignatureXMLParser_TEST_canonicalizationmethod_LF_algorithm(&parser_class);
	WidgetSignatureXMLParser_TEST_canonicalizationmethod_Tab_algorithm(&parser_class);
	WidgetSignatureXMLParser_TEST_no_signaturemethod(&parser_class);
	WidgetSignatureXMLParser_TEST_signaturemethod2(&parser_class);
	WidgetSignatureXMLParser_TEST_signaturemethod_no_algorithm(&parser_class);
	WidgetSignatureXMLParser_TEST_signaturemethod_unknown_algorithm(&parser_class);
	WidgetSignatureXMLParser_TEST_no_reference(&parser_class);
	WidgetSignatureXMLParser_TEST_reference_no_uri(&parser_class);
	WidgetSignatureXMLParser_TEST_digestmethod2(&parser_class);
	WidgetSignatureXMLParser_TEST_no_digestmethod(&parser_class);
	WidgetSignatureXMLParser_TEST_digestmethod_no_algorithm(&parser_class);
	WidgetSignatureXMLParser_TEST_digestmethod_unknown_algorithm(&parser_class);
	WidgetSignatureXMLParser_TEST_no_digestvalue(&parser_class);
	WidgetSignatureXMLParser_TEST_digestvalue_no_text(&parser_class);
	WidgetSignatureXMLParser_TEST_no_signaturevalue(&parser_class);
	WidgetSignatureXMLParser_TEST_signaturevalue_no_text(&parser_class);
	WidgetSignatureXMLParser_TEST_keyinfo2(&parser_class);
	WidgetSignatureXMLParser_TEST_no_keyinfo(&parser_class);
	WidgetSignatureXMLParser_TEST_X509data2(&parser_class);
	WidgetSignatureXMLParser_TEST_no_X509data(&parser_class);
	WidgetSignatureXMLParser_TEST_X509certificate2(&parser_class);
	WidgetSignatureXMLParser_TEST_no_X509certificate(&parser_class);
	WidgetSignatureXMLParser_TEST_X509certificate_no_text(&parser_class);
	WidgetSignatureXMLParser_TEST_dsp_namespace(&parser_class);
	WidgetSignatureXMLParser_Finalize(&parser_class);
}

#endif /* SLIM_CONFIG_DEBUG_WIDGET_SIGNATURE_XML_PARSER_TEST */
