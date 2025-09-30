/*
	vwrparse.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_VIEWER_PARSE_H_PRIVATE
#define SLIM_WWW_VIEWER_PARSE_H_PRIVATE

SLIM_BEGIN_C_LINKAGE


#define SLIM_VIEWERPARSER_FLAG_DONE (0x00000001)
#define SLIM_VIEWERPARSER_FLAG_ERROR (0x00000002)

#define TViewerContentParser_Class(self) ((TViewerContentParserClass *)(self)->fBase.fClass)
#define TViewerContentParser_GetViewerContent(self) ((TViewerContent)TContent_MultiContent((self)->fBase.fContent))
#define TViewerContentParser_SetUserData(self, data) ((self)->fUserData = (data))
#define TViewerContentParser_GetUserData(self) ((self)->fUserData)


SLIM_END_C_LINKAGE

#endif
