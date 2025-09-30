/*
	slim_widget_reserved_name.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  slim_widget_reserved_name.h
 */

#ifndef SLIM_WIDGET_RESERVED_NAME_H
#define SLIM_WIDGET_RESERVED_NAME_H

#include <slim/slim.h>

SLIM_BEGIN_C_LINKAGE

/* TWidgetReservedName */
struct TWidgetReservedName_ {
	slim_int  fDefaultStartFileNames;
	slim_char **fDefaultStartFileNameTable;
};
typedef struct TWidgetReservedName_ TWidgetReservedName;

slim_int
TWidgetReservedName_Initialize(TWidgetReservedName *self);

void
TWidgetReservedName_Finalize(TWidgetReservedName *self);

slim_int
TWidgetReservedName_InitializeTables(TWidgetReservedName *self);

void
TWidgetReservedName_FinalizeTables(TWidgetReservedName *self);

SLIM_END_C_LINKAGE

#endif /* SLIM_WIDGET_RESERVED_NAME_H */
