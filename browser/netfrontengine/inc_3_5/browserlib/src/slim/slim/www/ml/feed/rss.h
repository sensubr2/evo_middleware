/*
	rss.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef SLIM_WWW_RSS_H
#define SLIM_WWW_RSS_H

/* RSS element/attribute */

#define SLIM_RSS_ELAT_FLAG_090	0x00000001
#define SLIM_RSS_ELAT_FLAG_091	0x00000002
#define SLIM_RSS_ELAT_FLAG_092	0x00000004
#define SLIM_RSS_ELAT_FLAG_093	0x00000008
#define SLIM_RSS_ELAT_FLAG_100	0x00000010
#define SLIM_RSS_ELAT_FLAG_110	0x00000020
#define SLIM_RSS_ELAT_FLAG_200	0x00000040

#define SLIM_RSS_ELAT_MASK_RDF		(SLIM_RSS_ELAT_FLAG_090|SLIM_RSS_ELAT_FLAG_100|SLIM_RSS_ELAT_FLAG_110)
#define SLIM_RSS_ELAT_MASK_NONRDF	(SLIM_RSS_ELAT_FLAG_091|SLIM_RSS_ELAT_FLAG_092|SLIM_RSS_ELAT_FLAG_093|SLIM_RSS_ELAT_FLAG_200)

struct TRSSElementInfo_{
	TToken fBase;
	slim_int fFlag;
};
typedef struct TRSSElementInfo_ TRSSElementInfo;

struct TRSSAttrInfo_ {
	TToken fBase;
	slim_int fFlag;
};
typedef struct TRSSAttrInfo_ TRSSAttrInfo;

/* Dublin Core module element */

struct TDCElementInfo_ {
	TToken fBase;
};
typedef struct TDCElementInfo_ TDCElementInfo;


/* Syndication module element */

struct TSynElementInfo_ {
	TToken fBase;
};
typedef struct TSynElementInfo_ TSynElementInfo;


/* Content module element */

struct TContElementInfo_ {
	TToken fBase;
};
typedef struct TContElementInfo_ TContElementInfo;

/* RSS parser */

struct TRSSParserClass_ {
	TXMLContentParserClass fBase;
};
typedef struct TRSSParserClass_ TRSSParserClass;

typedef TXMLContentParser TRSSParser;

/* RSS transformer */

#define SLIM_RSSTRANS_FLAG_DONE					0x00000001
#define SLIM_RSSTRANS_FLAG_ERROR				0x00000002
#define SLIM_RSSTRANS_FLAG_CHANNEL_DONE			0x00000004

enum {
	SLIM_RSSTRANS_CURITEM_NONE = 0,
	SLIM_RSSTRANS_CURITEM_CHANNEL,
	SLIM_RSSTRANS_CURITEM_ITEM,
	SLIM_RSSTRANS_CURITEM_IMAGE,
	SLIM_RSSTRANS_CURITEM_TEXTINPUT,

	SLIM_RSSTRANS_CURITEM_enums
};

struct TRSSTransformerClass_ {
	TContentParserClass fBase;
	slim_int fAltLinkMedia;
};
typedef struct TRSSTransformerClass_ TRSSTransformerClass;

struct TRSSTransformer_ {
	TContentParser fBase;
	slim_int fFlag;
	slim_int fAltLinkMedia;
	TPageOutlineTraverse fTrav;
	slim_pix fDataPoolRootPix;
	slim_pix fSrcChannelPix;
	slim_pix fSrcCurItemPix;
	slim_pix fDstChannelPix;
	slim_pix fDstCurItemPix;
	slim_int fCurItemType;
};
typedef struct TRSSTransformer_ TRSSTransformer;

#endif
