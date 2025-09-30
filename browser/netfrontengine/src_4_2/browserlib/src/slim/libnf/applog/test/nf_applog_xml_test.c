/*
	nf_applog_xml_test.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <assert.h>
#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_APPLOG
#include <slim/private/nf/applog/nf_applog.h>
#include <slim/private/nf/applog/nf_applog_xml.h>
#include <slim/private/nf/applog/nf_applog_test.h>

#ifdef NF_APPLOG_XML_TEST

static void
AppLogXMLParser_TEST_Initialization(TAppLogXMLParserClass *in_class)
{
	TAppLogXMLParser parser;
	slim_int len, result;
	TAppLogXMLTree tree;
	slim_char *xml;

	TAppLogXMLTree_Initialize(&tree);
	TAppLogXMLParser_Initialize(&parser, in_class, &tree);

	xml = SLIM_T(
		"<log>\n"
		"</log>\n");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);

	xml = SLIM_T(
		"<log>\n"
		"</log>\n");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);

	TAppLogXMLParser_Finalize(&parser);
	TAppLogXMLTree_Finalize(&tree);
}

static void
AppLogXMLParser_TEST_oneElement(TAppLogXMLParserClass *in_class)
{
	TAppLogXMLParser parser;
	slim_int len, result;
	TAppLogXMLTree tree;
	slim_char *xml;

	TAppLogXMLTree_Initialize(&tree);
	TAppLogXMLParser_Initialize(&parser, in_class, &tree);

	xml = SLIM_T(
		"<log>\n"
		"</log>\n");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);

	xml = SLIM_T(
		"<dummy>\n"
		"</dummy>\n");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_INVAL);

	xml = SLIM_T(
		"<entry>\n"
		"</entry>\n");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_INVAL);

	xml = SLIM_T(
		"<url>\n"
		"</url>\n");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_INVAL);

	xml = SLIM_T(
		"<maxsize>\n"
		"</maxsize>\n");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_INVAL);

	xml = SLIM_T(
		"<alert>\n"
		"</alert>\n");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_INVAL);

	xml = SLIM_T(
		"<minthreshold>\n"
		"</minthreshold>\n");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_INVAL);

	TAppLogXMLParser_Finalize(&parser);
	TAppLogXMLTree_Finalize(&tree);
}

static void
AppLogXMLParser_TEST_log(TAppLogXMLParserClass *in_class)
{
	TAppLogXMLParser parser;
	slim_int len, result;
	TAppLogXMLTree tree;
	slim_char *xml = SLIM_T(
		"<log>\n"
		"\n");

	len = slim_strlen(xml);

	TAppLogXMLTree_Initialize(&tree);
	TAppLogXMLParser_Initialize(&parser, in_class, &tree);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_INVAL);

	xml = SLIM_T(
		"<log>\n"
		"</log>\n");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);

	TAppLogXMLParser_Finalize(&parser);
	TAppLogXMLTree_Finalize(&tree);
}

static void
AppLogXMLParser_TEST_entry(TAppLogXMLParserClass *in_class)
{
	TAppLogXMLParser parser;
	slim_int len, result;
	TAppLogXMLTree tree;
	slim_char *xml = SLIM_T(
		"<log>\n"
		"<entry>\n"
		"</entry>\n");

	len = slim_strlen(xml);

	TAppLogXMLTree_Initialize(&tree);
	TAppLogXMLParser_Initialize(&parser, in_class, &tree);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_INVAL);

	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"\">\n"
		"</entry>\n"
		"</log>\n");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_INVAL);

	xml = SLIM_T(
		"<log>\n"
		"<entry>\n"
		"</entry>\n");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_INVAL);

	TAppLogXMLParser_Finalize(&parser);
	TAppLogXMLTree_Finalize(&tree);
}

static void
AppLogXMLParser_TEST_url(TAppLogXMLParserClass *in_class)
{
	TAppLogXMLParser parser;
	slim_int len, result;
	TAppLogXMLTree tree;
	slim_char *xml;

	TAppLogXMLTree_Initialize(&tree);
	TAppLogXMLParser_Initialize(&parser, in_class, &tree);

	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"</entry>\n"
		"</log>");

	len = slim_strlen(xml);

	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_INVAL);

	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"</url>\n"
		"</entry>\n"
		"</log>");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_INVAL);

	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"hoge\n"
		"</url>\n"
		"</entry>\n"
		"</log>");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_INVAL);

	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"http://hoge\n"
		"</url>\n"
		"</entry>\n"
		"</log>");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);

	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"https://hoge\n"
		"</url>\n"
		"</entry>\n"
		"</log>");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);

	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"file://hoge\n"
		"</url>\n"
		"</entry>\n"
		"</log>");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_INVAL);
	
	TAppLogXMLParser_Finalize(&parser);
	TAppLogXMLTree_Finalize(&tree);
}

static void
AppLogXMLParser_TEST_maxsize(TAppLogXMLParserClass *in_class)
{
	TAppLogXMLParser parser;
	slim_int len, result;
	TAppLogXMLTree tree;
	slim_char *xml;

	TAppLogXMLTree_Initialize(&tree);
	TAppLogXMLParser_Initialize(&parser, in_class, &tree);

	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"http://hoge\n"
		"</url>\n"
		"<maxsize> a\n"
		"</maxsize>\n"
		"</entry>\n"
		"</log>");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);
	
	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"http://hoge\n"
		"</url>\n"
		"<maxsize> 123a\n"
		"</maxsize>\n"
		"</entry>\n"
		"</log>");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);

	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"http://hoge\n"
		"</url>\n"
		"<maxsize> 12311111111111111111111111111111111111111111111a\n"
		"</maxsize>\n"
		"</entry>\n"
		"</log>");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);

	TAppLogXMLParser_Finalize(&parser);
	TAppLogXMLTree_Finalize(&tree);
}

static void
AppLogXMLParser_TEST_alert(TAppLogXMLParserClass *in_class)
{
	TAppLogXMLParser parser;
	slim_int len, result;
	TAppLogXMLTree tree;
	slim_char *xml;

	TAppLogXMLTree_Initialize(&tree);
	TAppLogXMLParser_Initialize(&parser, in_class, &tree);

	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"http://hoge\n"
		"</url>\n"
		"<alert> a\n"
		"</alert>\n"
		"</entry>\n"
		"</log>");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);
	
	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"http://hoge\n"
		"</url>\n"
		"<alert> 123a\n"
		"</alert>\n"
		"</entry>\n"
		"</log>");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);

	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"http://hoge\n"
		"</url>\n"
		"<alert> 12311111111111111111111111111111111111111111111a\n"
		"</alert>\n"
		"</entry>\n"
		"</log>");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);

	TAppLogXMLParser_Finalize(&parser);
	TAppLogXMLTree_Finalize(&tree);
}

static void
AppLogXMLParser_TEST_minthreshold(TAppLogXMLParserClass *in_class)
{
	TAppLogXMLParser parser;
	slim_int len, result;
	TAppLogXMLTree tree;
	slim_char *xml;

	TAppLogXMLTree_Initialize(&tree);
	TAppLogXMLParser_Initialize(&parser, in_class, &tree);

	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"http://hoge\n"
		"</url>\n"
		"<minthreshold> a\n"
		"</minthreshold>\n"
		"</entry>\n"
		"</log>");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);
	
	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"http://hoge\n"
		"</url>\n"
		"<minthreshold> 123a\n"
		"</minthreshold>\n"
		"</entry>\n"
		"</log>");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);

	xml = SLIM_T(
		"<log>\n"
		"<entry id=\"hoge\">\n"
		"<url>\n"
		"http://hoge\n"
		"</url>\n"
		"<minthreshold> 12311111111111111111111111111111111111111111111a\n"
		"</minthreshold>\n"
		"</entry>\n"
		"</log>");
	len = slim_strlen(xml);
	result = TAppLogXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8);
	assert(result == SLIM_E_OK);

	TAppLogXMLParser_Finalize(&parser);
	TAppLogXMLTree_Finalize(&tree);
}

void
test_applog_xml_static_function(void)
{
	TAppLogXMLParserClass parser_class;

	AppLogXMLParser_Initialize(&parser_class);

	AppLogXMLParser_TEST_Initialization(&parser_class);
	AppLogXMLParser_TEST_oneElement(&parser_class);
	AppLogXMLParser_TEST_log(&parser_class);
	AppLogXMLParser_TEST_entry(&parser_class);
	AppLogXMLParser_TEST_url(&parser_class);
	AppLogXMLParser_TEST_maxsize(&parser_class);
	AppLogXMLParser_TEST_alert(&parser_class);
	AppLogXMLParser_TEST_minthreshold(&parser_class);

	AppLogXMLParser_Finalize(&parser_class);
}

#else
typedef int avoid_compile_error;

#endif/*NF_APPLOG_XML_TEST*/

#else
typedef int avoid_compile_error2;

#endif /* SLIM_CONFIG_USE_APPLOG */

