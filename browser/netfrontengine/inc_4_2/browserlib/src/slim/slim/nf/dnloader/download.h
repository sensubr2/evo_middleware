/*
	download.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef NF_DOWNLOAD_H
#define NF_DOWNLOAD_H

SLIM_BEGIN_C_LINKAGE

typedef struct TDownloader_		TDownloader;
typedef struct TDownloadEntry_	TDownloadEntry;
typedef struct TDownloadItem_	TDownloadItem;

enum {
	SLIM_NF_BRDWNLDR_ENTRYTYPE_ALL				= -1,
	SLIM_NF_BRDWNLDR_ENTRYTYPE_BY_USER			= 0,
	SLIM_NF_BRDWNLDR_ENTRYTYPE_BY_CONTHNDL,
	SLIM_NF_BRDWNLDR_ENTRYTYPE_BYs,

	SLIM_NF_BRDWNLDR_ENTRYTYPE_NF_EXT_START		= 1000,
	SLIM_NF_BRDWNLDR_ENTRYTYPE_OEM_EXT_START	= 2000,
	SLIM_NF_BRDWNLDR_ENTRYTYPE_APP_EXT_START	= 3000
};

typedef void (*DwnldrNotifyProc)(TDownloader *self);
typedef slim_int (*DwnldrQueryRequestProc)(TDownloader *self, slim_pix in_item_pix, TContentRequest *in_req);
typedef slim_int (*DwnldrNotifyItemProc)(TDownloader *self, slim_pix in_item_pix);
typedef void (*DwnldrTidyEntryProc)(TDownloader *self, TDownloadEntry *in_entry);

struct TDownloader_ {
	slim_int fFlag;
	TDataArena *fDataArena;
	TContentClass *fContentClass;
	slim_pix fEntryList;
	slim_pix fItemQueue;
	slim_int fDownloadingItems;
	slim_int fWaitRequestItems;
	slim_int fMaxConnections;
	DwnldrQueryRequestProc fQueryRequestContentProc;
	DwnldrNotifyProc fWakeUpProc;
	slim_opaque fUserData;
};

struct TDownloadEntry_ {
	slim_int fSize;
	slim_int fEntryType;
	slim_int fMIMEType;
	slim_char *fSuffix;
	DwnldrTidyEntryProc fTidyEntryProc;
	DwnldrNotifyItemProc fNotifyContentAvailProc;
	DwnldrNotifyItemProc fNotifyContentTypeAvailProc;
	DwnldrNotifyItemProc fNotifyContentProgressProc;
	DwnldrNotifyItemProc fNotifyContentDoneProc;
};

struct TDownloadItem_ {
	slim_pix fEntryPix;
	slim_int fFlag;
	TStreamContent fStreamContent;
	TURLString fRequestedURL;
	TURLString fRefererURL;
	slim_int fContentType;
	slim_int fTotalLength;
	slim_int fPartialLength;	/* available length by previous request */
	slim_int fCurrentLength;	/* for notifying progress info */
	TString fValidatorETag;		/* for range request; Ugh!: HTTP specific */
	TString fValidatorDate;		/* for range request; Ugh!: HTTP specific */
	TFixedString fFileName;		/* saved file name */
	slim_int fFileDesc;			/* file description */
#ifdef ASE_SLIM_CONFIG_USE_PATCHES_Bug1042
	slim_int fStatus;
#endif
};


/* API */
#define TDownloader_StartItem(self, item_pix) (TDownloader_StartItemX((self), (item_pix), slim_false))
#define TDownloader_RetryItem(self, item_pix) (TDownloader_StartItemX((self), (item_pix), slim_true))
#define TDownloader_DownloadingItems(self) ((self)->fDownloadingItems)
#define TDownloader_WaitRequestItems(self) ((self)->fWaitRequestItems)
#define TDownloader_SetMaxConnection(self, num) ((self)->fMaxConnections = (num))
#define TDownloader_IsActive(self) ((self)->fDownloadingItems + (self)->fWaitRequestItems > 0 ? slim_true : slim_false)

SLIM_END_C_LINKAGE

#endif
