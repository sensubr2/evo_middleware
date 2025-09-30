/*
	helpapp.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_HELPAPP_H
#define SLIM_HELPAPP_H

SLIM_BEGIN_C_LINKAGE

typedef struct THelperEntry_ THelperEntry;
typedef struct THelperStream_ THelperStream;
typedef struct THelperApp_ THelperApp;

typedef slim_int (*slim_helper_app_type_avail_proc)(THelperEntry *in_entry, THelperApp *self, slim_pix in_stream_pix);
typedef slim_int (*slim_helper_app_execute_proc)(THelperEntry *self, THelperApp *in_app, slim_pix in_stream_pix);
typedef void (*slim_helper_app_finalize_proc)(THelperEntry *self, THelperApp *in_app);

struct THelperEntry_ {
	slim_int fSize;
	slim_int fMIMEType;
	slim_char *fExtension;
	slim_helper_app_type_avail_proc fTypeAvailProc;
	slim_helper_app_execute_proc fExecuteProc;
	slim_helper_app_finalize_proc fFinalizeProc;
};

#define SLIM_HELPAPP_FLAG_NOTIFY_PROGRESSINFO		0x00000001
struct THelperApp_ {
	TBrowser *fBrowser;
	slim_int fFlag;
	TDataArena *fDataArena;
	slim_pix fEntryList;
};

struct THelperStreamInfo_ {
	slim_int fRegisterType;
	slim_char *fRegisterSuffixes;
};
typedef struct THelperStreamInfo_ THelperStreamInfo;

enum {
	SLIM_HELPSTREAM_CLOSECONTENT,
	SLIM_HELPSTREAM_TYPEAVAIL,
	SLIM_HELPSTREAM_CONTENTDONE,
	SLIM_HELPSTREAM_DORMANT,
	SLIM_HELPSTREAM_TIDYSTREAM,
	SLIM_HELPSTREAM_EMPTY,
	SLIM_HELPSTREAM_STATES
};

struct THelperStream_ {
	slim_int fStreamState;
	TStreamContent fStreamContent;
	slim_int fPrevLength; /* for notifying progress info */
	THelperStreamInfo fInfo;
};

/* API */

SLIM_END_C_LINKAGE

#endif
