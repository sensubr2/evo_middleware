/*
	pagesave.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PAGESAVE_H_PRIVATE
#define SLIM_PAGESAVE_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/* alias URL dictionary */

enum {
	SLIM_ALIAS_URL_TYPE_ALL = -1,
	SLIM_ALIAS_URL_TYPE_ANON = 0,
	SLIM_ALIAS_URL_TYPE_REDIRECT,

	SLIM_ALIAS_URL_TYPES
};

/* page save */

enum {
	SLIM_PAGESAVE_STATE_START = 0,
	SLIM_PAGESAVE_STATE_HEADER,
	SLIM_PAGESAVE_STATE_URL,
	SLIM_PAGESAVE_STATE_REDIRECT_URL,
	SLIM_PAGESAVE_STATE_HTTP_HEADER,
	SLIM_PAGESAVE_STATE_CONTENT,
	SLIM_PAGESAVE_STATE_CERT,
	SLIM_PAGESAVE_STATE_END,
	SLIM_PAGESAVE_STATES
};

#define	SLIM_PAGESAVE_POSITION_UNKNOWN (-1)

#define TPageSaveItemPosInfo_StartPos(self)				((self)->fStartPos)
#define TPageSaveItemPosInfo_EndPos(self)				((self)->fEndPos)
#define TPageSaveItemPosInfo_StartPosIsUnknown(self)	((self)->fStartPos == SLIM_PAGESAVE_POSITION_UNKNOWN)
#define TPageSaveItemPosInfo_EndPosIsUnknown(self)		((self)->fEndPos == SLIM_PAGESAVE_POSITION_UNKNOWN)
#define TPageSaveItemPosInfo_SetStartPos(self, pos)		((self)->fStartPos = (pos))
#define TPageSaveItemPosInfo_SetEndPos(self, pos)		((self)->fEndPos = (pos))
#define TPageSaveItemPosInfo_Reset(self)				((self)->fStartPos = (self)->fEndPos = SLIM_PAGESAVE_POSITION_UNKNOWN)


#define	SLIM_PAGESAVE_ABBR_HEADER_STATUS_LINE	0x00000001
#define SLIM_PAGESAVE_ABBR_HEADER_CONTENT_TYPE	0x00000002
#define	SLIM_PAGESAVE_ABBR_HEADER_ETAG			0x00000004
#define SLIM_PAGESAVE_ABBR_HEADER_LAST_MODIFIED	0x00000008


#ifdef SLIM_CONFIG_USE_PAGESAVE_SLIM
#define TBrowserPageSaveInfo_NormalUnserialize(self,buf,len) TBrowserPageSaveInfo_NormalDeserialize((self),(buf),(len))
#endif

#ifdef SLIM_CONFIG_USE_PAGESAVE_MHT
#define TBrowserPageSaveInfo_MHTUnserialize(self,buf,len) TBrowserPageSaveInfo_MHTDeserialize((self),(buf),(len))
#endif

#define TBrowserPageSaveInfo_NeedRealizeContent(self)		(!(self)->fDoNotRealizeContent)
#define TBrowserPageSaveInfo_SetDoNotRealizeContent(self)	((self)->fDoNotRealizeContent = slim_true)

#define TBrowserPageSaveInfo_NotificationReceiver(self)					((self)->fNotificationReceiver)
#define TBrowserPageSaveInfo_SetNotificationReceiver(self, receiver)	((self)->fNotificationReceiver = (receiver))
#define TBrowserPageSaveInfo_SetNtfyItemCompletedProc(self, proc)		((self)->fNotifyItemProc = (proc))
#define TBrowserPageSaveInfo_SetNtfyAliasURLProc(self, proc)			((self)->fNotifyAliasProc = (proc))
#define TBrowserPageSaveInfo_SetNtfyFileNameProc(self, proc)			((self)->fNotifyFileProc = (proc))

#define TBrowserPageSaveInfo_UserData(self)								((self)->fUserData)
#define TBrowserPageSaveInfo_SetUserData(self, userdata)				((self)->fUserData = (userdata))

/* protected */

#define BrowserPageSaveInfo_Finalize(cls) ((void)0)

/* virus check */
enum {
	SLIM_PAGESAVEINFO_E_DETECT_VIRUS = -100,
	SLIM_PAGESAVEINFO_E_OBSOLETE_DB = -101
};

/*
 * SavedPageDataFeeder
 */

#define TSavedPageDataFeeder_Feed(self, id, info) ((*(self)->fFeed)((self),(id),(info)))
#define TSavedPageDataFeeder_IsThere(self, id) ((self)->fIsThere ? (*(self)->fIsThere)((self),(id)) : slim_true)

#define TSavedPageDataFeeder_Finalize(self) ((void)0)

/*
 * PageSaveContentReviver
 */

/* public */

#define PageSaveContentReviver_Finalize(cls) ((void)0)


/*
 * PageSaveContent
 */

#define SLIM_PGSVCONT_FLAG_LOADASIS	0x00000001
#define SLIM_PGSVCONT_SRCTYPE_INFO	0x00000002
#define SLIM_PGSVCONT_SRCTYPE_DATAFEEDER	0x00000004

#define SLIM_PGSVCONT_SRCTYPEMASK	(SLIM_PGSVCONT_SRCTYPE_INFO|SLIM_PGSVCONT_SRCTYPE_DATAFEEDER)

/* private */
#define TPageSaveContent_Class(self)	((TPageSaveContentClass *)TMultiContent_Class((self)))
#define TPageSaveContent_Flag(self)	TMultiContent_PeekInt((self),SLIM_OFFSETOF(iTPageSaveContent, fFlag))

/* public */
#define TPageSaveContent_DataSrcType(self) (TPageSaveContent_Flag((self)) & SLIM_PGSVCONT_SRCTYPEMASK)
#define TPageSaveContent_IsLoadPageAsIs(self) (TPageSaveContent_Flag((self)) & SLIM_PGSVCONT_FLAG_LOADASIS)

#define PageSaveContent_NewReviverWithDataSrc(cls,type,src,reviver) PageSaveContentReviver_NewWithDataSrc(&(cls)->fReviverClass,(type),(src),(reviver))

SLIM_END_C_LINKAGE

#ifdef SLIM_CONFIG_USE_PAGESAVE_MHT
#include <slim/private/www/psavemht.h>
#endif
#ifdef SLIM_CONFIG_USE_PAGESAVE_CACHE
#include <slim/private/www/psvcache.h>
#endif

#endif
