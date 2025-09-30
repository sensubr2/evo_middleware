/*
	slim_widget_reserved_names.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  slim_widget_reserved_names.c
 */

#include <slim/private/widget/widgetutil/reserved_name/slim_widget_reserved_name.h>

slim_int
TWidgetReservedName_Initialize(TWidgetReservedName *self)
{
	slim_int ret;

	ret = TWidgetReservedName_InitializeTables(self);
	return ret;
}

void
TWidgetReservedName_Finalize(TWidgetReservedName *self)
{
	TWidgetReservedName_FinalizeTables(self);
}
