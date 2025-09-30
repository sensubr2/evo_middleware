/*
	pagesave.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PAGESAVE_H
#define SLIM_PAGESAVE_H

SLIM_BEGIN_C_LINKAGE

/* declare */
typedef struct TBrowserPageSaveInfo_ TBrowserPageSaveInfo;
typedef union TPageSaveContentDataSrc_ TPageSaveContentDataSrc;

/*
 * Alias URL dictionary
 */

struct TAliasURLDict_ {
	TURLSchemeInfoClass *fURLSchemeInfoClass;
	TDataArena *fArena;
	slim_pix fRootPix;
};
typedef struct TAliasURLDict_ TAliasURLDict;

struct TAliasURLDict_PrimaryURL_ {
	TURLString fPrimaryURL;
};
typedef struct TAliasURLDict_PrimaryURL_ TAliasURLDict_PrimaryURL;

struct TAliasURLDict_AliasURL_ {
	TURLString fAliasURL;
	slim_int fType;
};
typedef struct TAliasURLDict_AliasURL_ TAliasURLDict_AliasURL;


/*
 * BrowserPageSaveInfo
 */

/* format type */
#define SLIM_PAGESAVE_TYPE_SLIM			0x00000000
#define SLIM_PAGESAVE_TYPE_MHT			0x00000001

#define SLIM_PAGESAVE_TYPE_MASK			0x0000FFFF

/* format subtype */
#define SLIM_PAGESAVE_SLIM_OBSL0		0x00000000
#define SLIM_PAGESAVE_SLIM_CURRENT		0x00010000

#define SLIM_PAGESAVE_MHT_BASE64		0x00000000

#define SLIM_PAGESAVE_SUBTYPE_UNCERTAIN	0xFFFF0000
#define SLIM_PAGESAVE_SUBTYPE_MASK		0xFFFF0000

/* public format */
#define SLIM_PAGESAVE_FORMAT_SLIM	(SLIM_PAGESAVE_TYPE_SLIM|SLIM_PAGESAVE_SLIM_CURRENT)
#define SLIM_PAGESAVE_FORMAT_MHT	(SLIM_PAGESAVE_TYPE_MHT|SLIM_PAGESAVE_MHT_BASE64)


/* inclusion info flag */

/* which inclusion will this item bring on */
#define SLIM_PAGESAVE_ITMHAS_IMAGE			0x00000001
#define SLIM_PAGESAVE_ITMHAS_EXT_CSS		0x00000002
#define SLIM_PAGESAVE_ITMHAS_EXT_SCRIPT		0x00000004
#define SLIM_PAGESAVE_ITMHAS_NSP_STREAM		0x00000008

#define SLIM_PAGESAVE_ITM_MASK				0x0000000F

/* which inclusion will these contents
   (this item and all descendants) bring on */
#define SLIM_PAGESAVE_CTSHAS_IMAGE			0x00000010
#define SLIM_PAGESAVE_CTSHAS_EXT_CSS		0x00000020
#define SLIM_PAGESAVE_CTSHAS_EXT_SCRIPT		0x00000040
#define SLIM_PAGESAVE_CTSHAS_NSP_STREAM		0x00000080

#define SLIM_PAGESAVE_CTS_MASK				0x000000F0

/* which inclusion is allowed to request */
#define SLIM_PAGESAVE_REQ_IMAGE				0x00000100
#define SLIM_PAGESAVE_REQ_EXT_CSS			0x00000200
#define SLIM_PAGESAVE_REQ_EXT_SCRIPT		0x00000400
#define SLIM_PAGESAVE_REQ_NSP_STREAM		0x00000800

#define SLIM_PAGESAVE_REQ_MASK				0x00000F00

/* which inclusion is allowed to save */
#define SLIM_PAGESAVE_SAVE_IMAGE			0x00001000
#define SLIM_PAGESAVE_SAVE_EXT_CSS			0x00002000
#define SLIM_PAGESAVE_SAVE_EXT_SCRIPT		0x00004000
#define SLIM_PAGESAVE_SAVE_NSP_STREAM		0x00008000
#define SLIM_PAGESAVE_SAVE_OBJECT			0x00010000

#define SLIM_PAGESAVE_SAVE_MASK				0x0001F000

/* for Browser API */
#define SLIM_PAGESAVE_SAVE_FULL_HEADER		0x00100000
#define SLIM_PAGESAVE_SAVE_CERTLIST			0x00200000
#define SLIM_PAGESAVE_SAVE_ABBR_HEADER		0x00400000
#define SLIM_PAGESAVE_SAVE_NO_IMAGE			0x00800000
#define SLIM_PAGESAVE_SAVE_NO_STYLESHEET	0x01000000
#define SLIM_PAGESAVE_SAVE_NO_SCRIPT		0x02000000
#define SLIM_PAGESAVE_SAVE_NO_NSP_STREAM	0x04000000
#define SLIM_PAGESAVE_SAVE_NO_OBJECT		0x08000000
#define SLIM_PAGESAVE_SAVE_CHILD_PANES		0x10000000

#define SLIM_PAGESAVE_SAVE_HEADER			SLIM_PAGESAVE_SAVE_FULL_HEADER	/* backward compatibility */

typedef slim_int (*BrowserPageSaveInfo_DumpPaneProc)(TBrowserPageSaveInfo *self, TBrowserPane *in_pane, slim_int in_flag);
typedef void (*BrowserPageSaveInfo_TidyProc)(TBrowserPageSaveInfo *self);
typedef slim_bool (*BrowserPageSaveInfo_CheckContentProc)(TBrowserPageSaveInfo *self, TContent in_content, slim_int in_flag, slim_bool in_is_root);

/* serialize ctx type */
#define SLIM_PAGESAVE_SERIALIZE_TYPE_SERIALIZE		0x00000001
#define SLIM_PAGESAVE_SERIALIZE_TYPE_DESERIALIZE	0x00000002

typedef struct TBrowserPageSaveInfoClass_ TBrowserPageSaveInfoClass;
struct TBrowserPageSaveInfoClass_ {
	TURLSchemeInfoClass *fURLSchemeInfoClass;
	TMIMEInfoClass *fMIMEInfoClass;
	TDataArena *fArena;
	BrowserPageSaveInfo_DumpPaneProc fDumpPane;
	BrowserPageSaveInfo_TidyProc fTidy;
	BrowserPageSaveInfo_CheckContentProc fCheckContent;
};

struct TPageSaveIndexStack_ {
	slim_int fCurrentDepth;
	slim_int fIndices[1];	/* variable */
};
typedef struct TPageSaveIndexStack_ TPageSaveIndexStack;

struct TPageSaveItemPosInfo_ {
	slim_int fStartPos;
	slim_int fEndPos;
};
typedef struct TPageSaveItemPosInfo_ TPageSaveItemPosInfo;

struct TBrowserPageSaveItem_ {
	slim_int fContentType;			/* content type					*/
	slim_char *fCharset;			/* charset						*/
	slim_int fURLLength;			/* URL length					*/
	slim_int fHeaderLength;			/* header length				*/
	slim_int fContentLength;		/* content length				*/
	slim_int fOriginLength;			/* original content length		*/
	slim_int fCertLength;			/* cert length					*/
	slim_time fTime;				/* time of getting content		*/
	TURLString fURL;				/* URL	(key of cache)			*/
	TString fHeader;				/* HTTP header					*/
	slim_int fCoreSpecFlag;			/* flag of CoreSpec				*/
	slim_time fExpires;				/* expiration time				*/
	slim_int fExpireType;			/* expire, revalidate			*/
	slim_vhandle fContent;			/* content						*/
	slim_handle fCertListData;		/* certificate list (if exist)	*/
	slim_int fInclusionInfo;		/* info of inclusions			*/
	slim_bool fHeaderAllocated;		/* fHeader is allocated			*/
};
typedef struct TBrowserPageSaveItem_ TBrowserPageSaveItem;

struct TBrowserNormalPageSaveCookie_
{
	slim_int fRedirectURLLength;
};
typedef struct TBrowserNormalPageSaveCookie_ TBrowserNormalPageSaveCookie;
typedef slim_opaque TBrowserMHTPageSaveCookie;

union TBrowserPageSaveCookie_ {
	TBrowserNormalPageSaveCookie fNormal;
	TBrowserMHTPageSaveCookie fMHT;
};
typedef union TBrowserPageSaveCookie_ TBrowserPageSaveCookie;

struct TPageSaveSerializeCtx_ {
	slim_int fFormat;
	slim_int fTotalLen;
	slim_int fPendingLen;
	slim_int fCurItem;
	slim_int fCurOff;
	slim_int fCurState;
	slim_int fCurPos;
	slim_bool fDone;
	TPageSaveItemPosInfo fItemPosInfo;
	TBrowserPageSaveCookie fCookie;
	slim_int fSerializeType;
};
typedef struct TPageSaveSerializeCtx_ TPageSaveSerializeCtx;

struct TBrowserPageSaveInfo_ {
	TBrowserPageSaveInfoClass *fClass;
	slim_bool fAllocated;
	slim_bool fDoNotRealizeContent;
	slim_time fTime;
	slim_int fItems;
	TBrowserPageSaveItem *fItem;
	TAliasURLDict fAliasURLDict;
	TFixedString fFileName;			/* the name of file to store serialized data */
	TPageSaveSerializeCtx fCtx;

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	/* virus check */
	TContentVirusChecker *fVirusChecker;
#endif

	slim_int (*fNotifyItemProc)(TBrowserPageSaveInfo *in_info, TBrowserPageSaveItem *in_item);
	slim_int (*fNotifyAliasProc)(TBrowserPageSaveInfo *in_info, TURLString in_url, TURLString in_alias_url, slim_int in_alias_type);
	slim_bool (*fNotifyFileProc)(TBrowserPageSaveInfo *self, TFixedString in_old_name, TFixedString in_new_name);
	slim_opaque fNotificationReceiver;

	slim_opaque fUserData;
};

/* API */

/*
 * SavedPageDataFeeder
 */
typedef struct TSavedPageDataFeeder_ TSavedPageDataFeeder;

typedef slim_bool (*SavedPageDataFeeder_IsThereProc)(TSavedPageDataFeeder *self, TSavedPageDataID in_id);
typedef slim_int (*SavedPageDataFeeder_FeedProc)(TSavedPageDataFeeder *self, TSavedPageDataID in_id, TBrowserPageSaveInfo *inout_info);

struct TSavedPageDataFeeder_ {
	slim_opaque fUserData;
	SavedPageDataFeeder_IsThereProc fIsThere;
	SavedPageDataFeeder_FeedProc fFeed;
};

/*
 * PageSaveContentReviver
 */
typedef struct iTPageSaveContentReviver_ iTPageSaveContentReviver;
typedef struct iTPageSaveContentReviver_ **TPageSaveContentReviver;

struct iTPageSaveContentReviver_ {
	iTMultiContentReviver fBase;
	slim_int fType;
	union {
		struct {
			TSavedPageDataID fID;
			TSavedPageDataFeeder *fFeeder;
		}SPDF;
	}u;
};

/*
 * PageSaveContent
 */
typedef struct iTPageSaveContent_ iTPageSaveContent;
typedef struct iTPageSaveContent_ **TPageSaveContent;

typedef struct TPageSaveContentItem_ TPageSaveContentItem;
struct TPageSaveContentItem_ {
	TMultiContentItem fBase;
};

union TPageSaveContentDataSrc_ {
	struct {
		TSavedPageDataID fID;
		TSavedPageDataFeeder *fFeeder;
	}uSPDF;
	TBrowserPageSaveInfo *uInfo;
};

typedef struct TPageSaveContentReviverClass_ TPageSaveContentReviverClass;
struct TPageSaveContentReviverClass_ {
	TMultiContentReviverClass fBase;
};

typedef slim_bool (*iTPageSaveContentAllowLoadFromExternalProc)(iTPageSaveContent *iself, TContentRequest *in_req);

typedef struct TPageSaveContentClass_ TPageSaveContentClass;
struct TPageSaveContentClass_ {
	TMultiContentClass fBase;
	TPageSaveContentReviverClass fReviverClass;
	TBrowserPageSaveInfoClass *fPageSaveInfoClass;
	slim_int fDefaultFlag;
	iTPageSaveContentAllowLoadFromExternalProc fAllowLoadFromExternalProc;
};

struct iTPageSaveContent_ {
	iTMultiContent fBase;
	slim_int fFlag;
	TBrowserPageSaveInfo *fInfo;
	slim_int fNextIndex;
	TPageSaveContentDataSrc fDataSrc;
};

/* Browser API */

enum {
	SLIM_BRWIN_SAVEDPAGETYPE_NONE = 0,
	SLIM_BRWIN_SAVEDPAGETYPE_ON_HISTORY,
	SLIM_BRWIN_SAVEDPAGETYPE_LOADED,
	SLIM_BRWIN_SAVEDPAGETYPEs
};
#define TBrowser_WindowIsContentPageSave(self,win) (TBrowser_WindowSavedPageType((self),(win)) == SLIM_BRWIN_SAVEDPAGETYPE_LOADED)
#define TBrowser_SetSavedPageDataFeeder(self, feeder) ((self)->fSavedPageDataFeeder = (feeder))


SLIM_END_C_LINKAGE

#ifdef SLIM_CONFIG_USE_PAGESAVE_MHT
#include <slim/www/psavemht.h>
#endif

#ifdef SLIM_CONFIG_USE_PAGESAVE_CACHE
#include <slim/www/psvcache.h>
#endif

#endif
