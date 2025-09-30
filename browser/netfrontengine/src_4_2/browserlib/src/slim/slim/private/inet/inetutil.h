/*
	inetutil.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_INETUTIL_H_PRIVATE
#define SLIM_INETUTIL_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/* constant */
#define SLIM_MIME_CR			 SLIM_C('\015') 
#define SLIM_MIME_LF			 SLIM_C('\012') 
extern SLIM_ROM slim_char cSlim_MIME_CRLF[];
#define SLIM_MIME_CRLF	((slim_char *)cSlim_MIME_CRLF)
#define SLIM_MIME_CRLF_LEN (2)

enum {
	SLIM_INET_PATH_SAME,
	SLIM_INET_PATH_ANCESTOR,
	SLIM_INET_PATH_DESCENDANT,
	SLIM_INET_PATH_COUSIN
};




/* MIME/HTTP header */

#define slim_inet_split_header_id(ss,id) slim_inet_find_http_headerX((ss),slim_nil,(id))

/* inline for performance */
#ifdef SLIM_CONFIG_INLINE_TContent_HasDRMMediaContent
#define TContent_HasDRMMediaContent(self) (slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTContent, fMediaObject)) != slim_nil)
#endif


/* TURLString */
#define TURLString_IsFILE(self) TURLString_IsSameScheme(self, SLIM_TKNAM_SCHEME_file_, SLIM_TKLEN_SCHEME_file_)
#define TURLString_IsPICT(self) TURLString_IsSameScheme(self, SLIM_TKNAM_SCHEME_pict_, SLIM_TKLEN_SCHEME_pict_)
#define TURLString_IsJAVASCRIPT(self) TURLString_IsSameScheme(self, SLIM_TKNAM_SCHEME_javascript_, SLIM_TKLEN_SCHEME_javascript_)
#define TURLString_IsDATA(self) TURLString_IsSameScheme(self, SLIM_TKNAM_SCHEME_data_, SLIM_TKLEN_SCHEME_data_)
#ifdef SLIM_CONFIG_USE_WIDGET
#define TURLString_IsWIDGET(self) TURLString_IsSameScheme(self, SLIM_TKNAM_SCHEME_widget_, SLIM_TKLEN_SCHEME_widget_)
#endif

/* TContent */
#define TContent_TextContent(self, conv, determiner, len) TContent_TextContentX((self), (conv), (determiner), (len), slim_false);
#define TContent_TextContentNoConvert(self, conv, determiner, len) TContent_TextContentX((self), (conv), (determiner), (len), slim_true);

SLIM_END_C_LINKAGE

#endif
