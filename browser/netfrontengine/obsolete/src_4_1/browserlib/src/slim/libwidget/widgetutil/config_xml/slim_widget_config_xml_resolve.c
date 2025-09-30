/*
	slim_widget_config_xml_resolve.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/widget/widgetutil/config_xml/slim_widget_config_xml.h>
#include <slim/private/widget/widgetutil/config_xml/slim_widget_config_w3c_xml.h>
#ifdef SLIM_CONFIG_USE_BONDI
#include <slim/private/widget/widgetutil/config_xml/slim_widget_config_bondi_xml.h>
#endif /* #ifdef SLIM_CONFIG_USE_BONDI */
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
#include <slim/private/widget/widgetutil/config_xml/slim_widget_config_jil_xml.h>
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

/* Name Space Method Info */

SLIM_PRIVATE SLIM_ROM TWidgetConfigNSMethodInfo cSlim_NSMethodTable[] =
{
	/* { fNameSpaceUri, fStartElementProc, fEndElementProc, fCharactersProc } */
	{
		SLIM_WIDGET_NS_W3C,
		WidgetConfigW3CXMLContentHandler_StartElement,
		WidgetConfigW3CXMLContentHandler_EndElement,
		WidgetConfigW3CXMLContentHandler_Characters
	}
#ifdef SLIM_CONFIG_USE_BONDI
	,
	{
		SLIM_WIDGET_NS_BONDI,
		WidgetConfigBONDIXMLContentHandler_StartElement,
		WidgetConfigBONDIXMLContentHandler_EndElement,
		WidgetConfigBONDIXMLContentHandler_Characters
	}
#endif /* #ifdef SLIM_CONFIG_USE_BONDI */
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	,
	{
		SLIM_WIDGET_NS_JIL12,
		WidgetConfigJILXMLContentHandler_StartElement,
		WidgetConfigJILXMLContentHandler_EndElement,
		WidgetConfigJILXMLContentHandler_Characters
	}
	/* JIL 1.1 is as an unknown element. */
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
};

void
TWidgetConfigXMLParser_InitializeNSMethodTable(TWidgetConfigXMLParser *self)
{
	self->fNSMethodTable = (TWidgetConfigNSMethodInfo *)&cSlim_NSMethodTable;
	self->fNSMethodTableSize = SLIM_ARRAYSIZE(cSlim_NSMethodTable);
}
