/*
	helpapp.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_HELPAPP_H_PRIVATE
#define SLIM_HELPAPP_H_PRIVATE

SLIM_BEGIN_C_LINKAGE


enum {
	SLIM_HELPAPP_FINDSTREAM_BY_URL = 0,
	SLIM_HELPAPP_FINDSTREAM_BY_CONTENT,
	SLIM_HELPAPP_FINDSTREAM_BY_STREAMCONTENT,
	SLIM_HELPAPP_FINDSTREAM_BYs
};
#define THelperApp_FindStreamByURL(self,url) THelperApp_FindStreamByX((self),(slim_opaque)(url),SLIM_HELPAPP_FINDSTREAM_BY_URL)
#define THelperApp_FindStreamByContent(self,cont) THelperApp_FindStreamByX((self),(slim_opaque)(cont),SLIM_HELPAPP_FINDSTREAM_BY_CONTENT)
#define THelperApp_FindStreamByStreamContent(self,scont) THelperApp_FindStreamByX((self),(slim_opaque)(scont),SLIM_HELPAPP_FINDSTREAM_BY_STREAMCONTENT)


SLIM_END_C_LINKAGE

#endif
