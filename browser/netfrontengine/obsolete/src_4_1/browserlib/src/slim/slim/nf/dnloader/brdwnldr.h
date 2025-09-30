/*
	brdwnldr.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef NF_DOWNLOADER_H
#define NF_DOWNLOADER_H

SLIM_BEGIN_C_LINKAGE

/* commands */

enum {
	SLIM_DWNLDR_QUERY_CONTENT_REQUEST			= SLIM_BRCOMMAND_NF + 1,
	SLIM_DWNLDR_NOTIFY_CONTENT_AVAIL,
	SLIM_DWNLDR_NOTIFY_CONTENT_TYPEAVAIL,
	SLIM_DWNLDR_NOTIFY_CONTENT_PROGRESS,
	SLIM_DWNLDR_NOTIFY_CONTENT_DONE
};

struct TBrowserCommand_Dwnldr_ContentRequest_ {
	TDownloader *fDownloader;
	slim_pix fDownloadItemPix;
	TContentRequest fContentRequest;
};
typedef struct TBrowserCommand_Dwnldr_ContentRequest_ TBrowserCommand_Dwnldr_ContentRequest;

struct TBrowserReply_Dwnldr_ContentRequest_ {
	slim_bool fDoRequest;
};
typedef struct TBrowserReply_Dwnldr_ContentRequest_ TBrowserReply_Dwnldr_ContentRequest;

struct TBrowserCommand_Dwnldr_NotifyItem_ {
	TDownloader *fDownloader;
	slim_pix fDownloadItemPix;
};
typedef struct TBrowserCommand_Dwnldr_NotifyItem_ TBrowserCommand_Dwnldr_NotifyItem;
typedef TBrowserCommand_Dwnldr_NotifyItem TBrowserCommand_Dwnldr_ContentAvail;
typedef TBrowserCommand_Dwnldr_NotifyItem TBrowserCommand_Dwnldr_ContentTypeAvail;
typedef TBrowserCommand_Dwnldr_NotifyItem TBrowserCommand_Dwnldr_ContentProgress;
typedef TBrowserCommand_Dwnldr_NotifyItem TBrowserCommand_Dwnldr_ContentDone;

SLIM_END_C_LINKAGE

#endif
