/*
	metaextr.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_METAEXTRACTOR_H
#define SLIM_METAEXTRACTOR_H

SLIM_BEGIN_C_LINKAGE

/*
 * metainfo
 */

enum {
	SLIM_METAINFO_TYPE_UNKNOWN = -1,
	SLIM_METAINFO_TYPE_FEEDURL = 0,
	SLIM_METAINFO_TYPE_FAVICONURL,
	SLIM_METAINFO_TYPE_PREFETCHURL,

	SLIM_METAINFO_TYPEs
};

enum {
	SLIM_METAINFO_UNKNOWN_enums
};

enum {
	SLIM_METAINFO_NTFY_ADD = 0,
	SLIM_METAINFO_NTFY_UPDATE,
	SLIM_METAINFO_NTFY_REMOVE,
	SLIM_METAINFO_NTFY_enums
};

struct TMetainfoItem_ {
	slim_int fFlag;
	slim_opaque fIdentifier;	/* outline pix */
	slim_opaque fPredicate;		/* subtype */
	slim_opaque fSubject;		/* title string */
	slim_opaque fObject;		/* URL */
};
typedef struct TMetainfoItem_ TMetainfoItem;


typedef slim_bool (*MetainfoEntry_InitItemProc)(TPageOutline *self, TMetainfoItem *in_item, slim_opaque in_identifier, slim_opaque in_predicate, slim_opaque in_subject, slim_opaque in_object);
typedef void (*MetainfoEntry_TidyItemProc)(TPageOutline *self, TMetainfoItem *in_item);
typedef void (*MetainfoPool_NotifyItemProc)(slim_opaque in_pane, slim_pix in_item_pix, slim_int in_items, slim_int in_change_type, slim_opaque in_userdata);

struct TMetainfoEntry_ {
	slim_int fType;
	slim_int fItems;
	MetainfoEntry_InitItemProc fInitItemProc;
	MetainfoEntry_TidyItemProc fTidyItemProc;
	MetainfoPool_NotifyItemProc fNotifyItemProc;
	slim_opaque fNotifier;
	slim_opaque fNotifyItemAux;
};
typedef struct TMetainfoEntry_ TMetainfoEntry;


struct TMetainfoHolder_ {
	TPageOutline *fOutline;
	slim_pix fEntryPix;
	slim_int fItems;
};
typedef struct TMetainfoHolder_ TMetainfoHolder;


struct TMetaBLP_Extractor_ {
	TBRLocalParam fBase;
};
typedef struct TMetaBLP_Extractor_ TMetaBLP_Extractor;

struct TMetaExtrNotifyProcEntry_ {
	slim_int fType;
	MetainfoPool_NotifyItemProc fNotifyItemProc;
	slim_opaque fNotifyItemAux;
};
typedef struct TMetaExtrNotifyProcEntry_ TMetaExtrNotifyProcEntry;

struct TMetaWLP_Extractor_ {
	TBRLocalParam fBase;
	slim_int fTypeEnableMask;
};
typedef struct TMetaWLP_Extractor_ TMetaWLP_Extractor;

/*
 * feed
 */

enum {
	SLIM_METAINFO_FEED_RSS = 0,
	SLIM_METAINFO_FEED_ATOM,
	SLIM_METAINFO_FEED_RDF_RSS,
	SLIM_METAINFO_FEED_XML_RSS,

	SLIM_METAINFO_FEED_enums
};

typedef TMetainfoHolder TFeedListHolder;
typedef TMetainfoItem TFeedListItem;

#define TFeedListHolder_InitByPane(self, pane)			(TMetainfoHolder_InitByPane((self),SLIM_METAINFO_TYPE_FEEDURL,(pane)))
#define TFeedListHolder_Tidy(self)						(TMetainfoHolder_Tidy((self)))

#define TFeedListHolder_Items(self)					((self)->fItems)
#define TFeedListHolder_FirstPix(self)				(TMetainfoHolder_FirstChild((self), (self)->fEntryPix))
#define TFeedListHolder_LastPix(self)				(TMetainfoHolder_LastChild((self), (self)->fEntryPix))
#define TFeedListHolder_NextPix(self, pix)			(TMetainfoHolder_NextItem((self), (pix)))
#define TFeedListHolder_PrevPix(self, pix)			(TMetainfoHolder_PrevItem((self), (pix)))
#define TFeedListHolder_GetItem(self, pix, item)	(TPageOutline_GetMetainfoItem((self)->fOutline, (pix), (item)))

#define TFeedListItem_SubType(item)					((slim_int)((item)->fPredicate))
#define TFeedListItem_Title(item)					((TFixedString)((item)->fSubject))
#define TFeedListItem_URL(item)						((TURLString)((item)->fObject))

#define TBrowser_SetNotifyProcFeedsDiscovery(self, proc, userdata)	(TBrowser_SetMetaExtractorNotifyProc((self),SLIM_METAINFO_TYPE_FEEDURL,(proc),(userdata)))

#define TBrowserWindow_DiscoverFeeds(self, enable)	(TBrowserWindow_SetMetaExtractor((self),SLIM_METAINFO_TYPE_FEEDURL,(enable)))
#define TBrowserWindow_FeedsDiscovery(self)			(TBrowserWindow_MetaExtractorIsEnabled((self),SLIM_METAINFO_TYPE_FEEDURL))

/*
 * favicon
 */

enum {
	SLIM_METAINFO_FAVICON_SHORTCUTICON = 0,
	SLIM_METAINFO_FAVICON_ICON,

	SLIM_METAINFO_FAVICON_enums
};

typedef TMetainfoHolder TFaviconListHolder;
typedef TMetainfoItem TFaviconListItem;

#define TFaviconListHolder_InitByPane(self, pane)		(TMetainfoHolder_InitByPane((self),SLIM_METAINFO_TYPE_FAVICONURL,(pane)))
#define TFaviconListHolder_Tidy(self)					(TMetainfoHolder_Tidy((self)))

#define TFaviconListHolder_Items(self)				((self)->fItems)
#define TFaviconListHolder_FirstPix(self)			(TMetainfoHolder_FirstChild((self), (self)->fEntryPix))
#define TFaviconListHolder_LastPix(self)			(TMetainfoHolder_LastChild((self), (self)->fEntryPix))
#define TFaviconListHolder_NextPix(self, pix)		(TMetainfoHolder_NextItem((self), (pix)))
#define TFaviconListHolder_PrevPix(self, pix)		(TMetainfoHolder_PrevItem((self), (pix)))
#define TFaviconListHolder_GetItem(self, pix, item)	(TPageOutline_GetMetainfoItem((self)->fOutline, (pix), (item)))

#define TFaviconListItem_SubType(item)				((slim_int)((item)->fPredicate))
#define TFaviconListItem_URL(item)					((TURLString)((item)->fObject))

#define TBrowser_SetNotifyProcLinkFaviconDetection(self, proc, userdata)	(TBrowser_SetMetaExtractorNotifyProc((self),SLIM_METAINFO_TYPE_FAVICONURL,(proc),(userdata)))

#define TBrowserWindow_DetectLinkFavicon(self, enable)	(TBrowserWindow_SetMetaExtractor((self),SLIM_METAINFO_TYPE_FAVICONURL,(enable)))
#define TBrowserWindow_LinkFaviconDetection(self)		(TBrowserWindow_MetaExtractorIsEnabled((self),SLIM_METAINFO_TYPE_FAVICONURL))

/*
 * prefetch
 */

enum {
	SLIM_METAINFO_PREFETCH_PREFETCH = 0,
	SLIM_METAINFO_PREFETCH_NEXT,

	SLIM_METAINFO_PREFETCH_enums
};

typedef TMetainfoHolder TPrefetchListHolder;
typedef TMetainfoItem TPrefetchListItem;

#define TPrefetchListHolder_InitByPane(self, pane)		(TMetainfoHolder_InitByPane((self),SLIM_METAINFO_TYPE_PREFETCHURL,(pane)))
#define TPrefetchListHolder_Tidy(self)					(TMetainfoHolder_Tidy((self)))

#define TPrefetchListHolder_Items(self)				((self)->fItems)
#define TPrefetchListHolder_FirstPix(self)			(TMetainfoHolder_FirstChild((self), (self)->fEntryPix))
#define TPrefetchListHolder_LastPix(self)			(TMetainfoHolder_LastChild((self), (self)->fEntryPix))
#define TPrefetchListHolder_NextPix(self, pix)		(TMetainfoHolder_NextItem((self), (pix)))
#define TPrefetchListHolder_PrevPix(self, pix)		(TMetainfoHolder_PrevItem((self), (pix)))
#define TPrefetchListHolder_GetItem(self, pix, item)	(TPageOutline_GetMetainfoItem((self)->fOutline, (pix), (item)))

#define TPrefetchListItem_SubType(item)				((slim_int)((item)->fPredicate))
#define TPrefetchListItem_URL(item)					((TURLString)((item)->fObject))

#define TBrowser_SetNotifyProcLinkPrefetchDetection(self, proc, userdata)	(TBrowser_SetMetaExtractorNotifyProc((self),SLIM_METAINFO_TYPE_PREFETCHURL,(proc),(userdata)))

#define TBrowserWindow_DetectLinkPrefetch(self, enable)	(TBrowserWindow_SetMetaExtractor((self),SLIM_METAINFO_TYPE_PREFETCHURL,(enable)))
#define TBrowserWindow_LinkPrefetchDetection(self)		(TBrowserWindow_MetaExtractorIsEnabled((self),SLIM_METAINFO_TYPE_PREFETCHURL))

SLIM_END_C_LINKAGE

#endif
