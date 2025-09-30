/*
	ex_ids.h
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef EX_IDS_H
#define EX_IDS_H
/* Custom MIMEID RULE
 * Step1. "MIME ID" append to ENUM.
 * Step2. MIME string regist in the header.
 */
 /*(wildcat porting) 20100302*/
 enum {
	STANDARD_CONFIG_MIME_TYPE_SIMPLE_PLUGIN = BROWSERLIB_MIME_TYPES + 100,
	STANDARD_CONFIG_MIME_TYPE_AVCONTROL_PLUGIN,
	STANDARD_CONFIG_MIME_TYPE_NOTIFYSOCKET_PLUGIN,
	STANDARD_CONFIG_MIME_TYPES
};

enum {
	SDK_MIME_USER_EXTEND_ID_START = STANDARD_CONFIG_MIME_TYPES + 100,
	SDK_MIME_USER_EXTEND_ID_NETTV_X_WAV,
	SDK_MIME_USER_EXTEND_ID_NETTV_WAV,
	SDK_MIME_USER_EXTEND_ID_NETTV_VND_DOT_WAV,
	SDK_MIME_USER_EXTEND_ID_NETTV_X_ARIB_MPEG2_AAC,
	SDK_MIME_USER_EXTEND_ID_NETTV_X_AAC,
	SDK_MIME_USER_EXTEND_IDS
};

/*
	Custom HelperID Rule
	Step1. Append Extention ID to this ENUM
	Step2. Regist MIMETYPE by "Custom MIMEID RULE"
*/
enum {
	SDK_HELPER_USER_EXTEND_ID_START = 1, /* ugh! This number is "DOWNLOAD_ID" */
	SDK_HELPER_USER_EXTEND_IDS
};

#endif /* EX_IDS_H */
