/*
	metaextr.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_METAEXTRACTOR_H_PRIVATE
#define SLIM_METAEXTRACTOR_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_DEBUG_METAEXTRACTOR
#define SLIM_METAEXTRACTOR_DP(arg)	SLIM_DP(arg)
#else
#define SLIM_METAEXTRACTOR_DP(arg)
#endif

#define TPageOutline_NewFeedURLListEntry(self, pool)	(TPageOutline_NewMetaURLListEntry((self),(pool),SLIM_METAINFO_TYPE_FEEDURL))
#define TNetDoc_FeedURLListEntry(self)					(TNetDoc_MetaURLListEntry((self), SLIM_METAINFO_TYPE_FEEDURL))

#define TPageOutline_NewFaviconURLListEntry(self, pool) (TPageOutline_NewMetaURLListEntry((self),(pool),SLIM_METAINFO_TYPE_FAVICONURL))
#define TNetDoc_FaviconURLListEntry(self)				(TNetDoc_MetaURLListEntry((self), SLIM_METAINFO_TYPE_FAVICONURL))

#define TPageOutline_NewPrefetchURLListEntry(self, pool) (TPageOutline_NewMetaURLListEntry((self),(pool),SLIM_METAINFO_TYPE_PREFETCHURL))
#define TNetDoc_PrefetchURLListEntry(self)				(TNetDoc_MetaURLListEntry((self), SLIM_METAINFO_TYPE_PREFETCHURL))


SLIM_END_C_LINKAGE

#endif
