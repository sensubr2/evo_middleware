/*
	usrscr.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_USRSCR_H
#define SLIM_WWW_USRSCR_H

SLIM_BEGIN_C_LINKAGE

struct TUserScriptContentEntry_ {
	slim_pix fOutlinePix;
	slim_int fMIMEType;
	TContent fContent;
};
typedef struct TUserScriptContentEntry_ TUserScriptContentEntry;

typedef struct TUserScriptManager_ TUserScriptManager;
typedef slim_int (*TUserScriptManager_OpenContentProc)(TUserScriptManager *self, TURLString in_base, slim_char *in_url_s, slim_int in_url_len, slim_int in_url_charset, TContent *out_content);

/* fUserScriptFlag */
#define SLIM_USERSCRIPT_FLAG_ENABLE_BJS	0x00000001	/* enable application/x-binary-javascript */
#define SLIM_USERSCRIPT_FLAG_DOCDONE	0x00010000	/* private */

struct TUserScriptManager_ {
	slim_int fUserScriptFlag;
	TXHRDocument fDocument;
	TContentClass *fContentClass;
	TUserScriptManager_OpenContentProc fOpenContentProc;
	slim_pix fContentEntryList;
};

SLIM_END_C_LINKAGE

#endif
