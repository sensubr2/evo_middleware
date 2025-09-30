/*
	slim_widget_reserved_names_resolve.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  slim_widget_reserved_names_resolve.c
 */

#include <slim/private/widget/widgetutil/reserved_name/slim_widget_reserved_name.h>

SLIM_PRIVATE SLIM_ROM slim_char *cSlim_WidgetDefaultStartFileName[] = {
	SLIM_T("index.htm"),
	SLIM_T("index.html"),
	SLIM_T("index.svg"),
	SLIM_T("index.xhtml"),
	SLIM_T("index.xht")
};

slim_int
TWidgetReservedName_InitializeTables(TWidgetReservedName *self)
{
	self->fDefaultStartFileNames = SLIM_ARRAYSIZE(cSlim_WidgetDefaultStartFileName);
	self->fDefaultStartFileNameTable = (slim_char **)&cSlim_WidgetDefaultStartFileName;
	return SLIM_E_OK;
}

void
TWidgetReservedName_FinalizeTables(TWidgetReservedName *self)
{
}

