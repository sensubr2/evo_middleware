/*
	vwrpmake.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_VIEWER_PMAKE_H_PRIVATE
#define SLIM_WWW_VIEWER_PMAKE_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#define TViewerContentPageMaker_Class(self) ((TViewerContentPageMakerClass *)((TPageMaker *)(self))->fClass)
#define TViewerContentPageMaker_GetViewerContent(self) ((TViewerContent)TContent_MultiContent(TPageMaker_Pane((self))->fContent))





SLIM_END_C_LINKAGE
#endif
