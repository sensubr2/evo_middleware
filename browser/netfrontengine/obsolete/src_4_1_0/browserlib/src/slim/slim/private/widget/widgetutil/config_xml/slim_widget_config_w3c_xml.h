/*
	slim_widget_config_w3c_xml.h
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WIDGET_CONFIG_W3C_XML_H
#define SLIM_WIDGET_CONFIG_W3C_XML_H

#include <slim/slim.h>
#include <slim/basis/base.h>

SLIM_BEGIN_C_LINKAGE

void TWidgetConfigIconXMLInfo_Clear(TWidgetConfigIconXMLInfo *self);
void TWidgetConfigAccessXMLInfo_Clear(TWidgetConfigAccessXMLInfo *self);
void TWidgetConfigAuthorXMLInfo_Clear(TWidgetConfigAuthorXMLInfo *self);
void TWidgetConfigLicenseXMLInfo_Clear(TWidgetConfigLicenseXMLInfo *self);
void TWidgetConfigFeatureXMLInfo_Clear(TWidgetConfigFeatureXMLInfo *self);
void TWidgetConfigNetAccessXMLInfo_Clear(TWidgetConfigNetAccessXMLInfo *self);
#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
void TWidgetConfigDisplayXMLInfo_Clear(TWidgetConfigDisplayXMLInfo *self);
#endif /* SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT */
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
void TWidgetConfigContentXMLInfo_Clear(TWidgetConfigContentXMLInfo *self);
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
void TWidgetConfigXWidgetXMLInfo_Clear(TWidgetConfigXWidgetXMLInfo *self);
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
void TWidgetConfigPreferenceXMLInfo_Clear(TWidgetConfigPreferenceXMLInfo *self);
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

slim_bool TWidgetConfigIconXMLInfo_Clone(TWidgetConfigIconXMLInfo *self, TWidgetConfigIconXMLInfo *out_info);
slim_bool TWidgetConfigAccessXMLInfo_Clone(TWidgetConfigAccessXMLInfo *self, TWidgetConfigAccessXMLInfo *out_info);
slim_bool TWidgetConfigXMLInfo_CloneAuthors(TWidgetConfigXMLInfo *self, TWidgetConfigXMLInfo *out_info);
slim_bool TWidgetConfigXMLInfo_CloneLicenses(TWidgetConfigXMLInfo *self, TWidgetConfigXMLInfo *out_info);
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
slim_bool TWidgetConfigContentXMLInfo_Clone(TWidgetConfigContentXMLInfo *self, TWidgetConfigContentXMLInfo *out_info);
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
slim_bool TWidgetConfigXMLInfo_CloneFeatures(TWidgetConfigXMLInfo *self, TWidgetConfigXMLInfo *out_info);
slim_bool TWidgetConfigXWidgetXMLInfo_Clone(TWidgetConfigXWidgetXMLInfo *self, TWidgetConfigXWidgetXMLInfo *out_info);
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
slim_bool TWidgetConfigXMLInfo_ClonePreferences(TWidgetConfigXMLInfo *self, TWidgetConfigXMLInfo *out_info);
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

slim_int WidgetConfigW3CXMLContentHandler_StartElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname, TXMLAttributes *in_attr);
slim_int WidgetConfigW3CXMLContentHandler_EndElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname);
slim_int WidgetConfigW3CXMLContentHandler_Characters(TXMLContentHandler *in_handler,
	slim_char *in_str, slim_int in_off, slim_int in_len);

#ifdef SLIM_CONFIG_DEBUG_WIDGET_CONFIG_XML_PARSER_TEST
void WidgetConfigXMLParser_TEST_W3C_valid(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_W3C_no_ns(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_nested_unknown_elements(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_title_text_element_text(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_title2(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_name_text_element_text(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_name2(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_name3(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_name4(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_name5(TWidgetConfigXMLParserClass *in_class);
#ifdef SLIM_CONFIG_USE_JIL_SILVER
void WidgetConfigXMLParser_TEST_short(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_nocursor(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_viewmodes(TWidgetConfigXMLParserClass *in_class);
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
void WidgetConfigXMLParser_TEST_description_text_element_text(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_description2(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_icon_valid(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_icon_no_src(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_icon_with_close_tag(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_icon_with_text(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_icon_with_unknown_attr(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_icon_with_child(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_icon2(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_access_valid(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_access_no_attr(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_access_network_only(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_access_plugins_only(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_access_unknown_attr(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_access_with_close_tag(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_access_with_text(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_access_with_child(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_access_with_child2(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_access2(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_author_valid(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_author_text_element_text(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_author_valid2(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_license_valid(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_license_text_element_text(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_license_valid2(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_content_valid(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_xwidget_valid(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_xwidget2(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_netaccess_valid(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_netaccess_valid2(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_netaccess_nocamel(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_display_valid(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_display_valid2(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_display2(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_display_one(TWidgetConfigXMLParserClass *in_class, slim_char *in_xml, slim_char *in_type, int in_width, int in_height, int in_maximizedwidth, int in_maximizedheight);
void WidgetConfigXMLParser_TEST_display_error(TWidgetConfigXMLParserClass *in_class, slim_char *in_xml);
void WidgetConfigXMLParser_TEST_display_all(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_display_type(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_security2(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_no_root(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_two_roots(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_spaces_around_text(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_feature_valid(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_feature_no_attr(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_feature_name_only(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_feature_required_only(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_feature_with_close_tag(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_feature_with_text(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_feature_with_unknown_attr(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_feature_with_child(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_feature2(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_preference(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_preference_noname(TWidgetConfigXMLParserClass *in_class);
void WidgetConfigXMLParser_TEST_Clone(TWidgetConfigXMLParserClass *in_class);
#endif /* SLIM_CONFIG_DEBUG_WIDGET_CONFIG_XML_PARSER_TEST */

SLIM_END_C_LINKAGE
#endif
