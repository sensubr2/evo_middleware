/*
	mimetk.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_MIME_MIMETK_H
#define SLIM_MIME_MIMETK_H

#include <slim/package/mime/mimencid.h>
#include <slim/package/mime/mimdspid.h>

SLIM_BEGIN_C_LINKAGE

#define SLIM_MIMECODEC_7BIT					SLIM_TKID_MIMENC_7bit
#define SLIM_MIMECODEC_8BIT					SLIM_TKID_MIMENC_8bit
#define SLIM_MIMECODEC_BINARY				SLIM_TKID_MIMENC_binary
#define SLIM_MIMECODEC_QUOTED_PRINTABLE		SLIM_TKID_MIMENC_quoted_printable
#define SLIM_MIMECODEC_BASE64				SLIM_TKID_MIMENC_base64
#define SLIM_MIMECODECS						SLIM_TKID_MIMENC_ENUMS

#define SLIM_MIME_DISPOSITION_ATTACHMENT	SLIM_TKID_MIMDSP_attachment
#define SLIM_MIME_DISPOSITION_INLINE		SLIM_TKID_MIMDSP_inline
#define SLIM_MIME_DISPOSITIONS				SLIM_TKID_MIMDSP_ENUMS

SLIM_END_C_LINKAGE

#endif /* SLIM_MIME_MIMETK_H */
