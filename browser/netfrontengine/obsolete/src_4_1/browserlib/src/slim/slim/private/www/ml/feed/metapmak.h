/*
	metapmak.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_META_PAGEMAKE_H_PRIVATE
#define SLIM_WWW_META_PAGEMAKE_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/* data pool */

struct TOutlineDataPoolItem_ {
	slim_int fSize;
	slim_handle fHandle;
};
typedef struct TOutlineDataPoolItem_ TOutlineDataPoolItem;

/*
 * TMetaBox
 */

#define TOutlineNameID_IsMeta(self)  (TOutlineNameID_xxMLID(self) == SLIM_xxML_META)
#define TOutlineItem_IsMetaElement(item)	((item)->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && TOutlineNameID_IsMeta(&(item)->uElement.fNameID))
#define TOutlineItem_GetMetaElementInfo(item)	(TOutlineItem_GetMetaElementInfoX((item),slim_nil))

enum {
	SLIM_TKID_METAEL_UNKNOWN = SLIM_TKID_xxMLEL_UNKNOWN,
	SLIM_TKID_METAEL_ITEM = 0,
	SLIM_TKID_METAEL_TEXT,
	SLIM_TKID_METAEL_LINK,
	SLIM_TKID_METAEL_CONTENT,
	SLIM_TKID_METAEL_CATEGORY,
	SLIM_TKID_METAEL_PERSON,
	SLIM_TKID_METAEL_DATE,
	SLIM_TKID_METAEL_INTEGER,
	SLIM_TKID_METAEL_HEADER,
	SLIM_TKID_METAEL_BODY,
	SLIM_TKID_METAEL_FOOTER,
	SLIM_TKID_METAEL_BLOCK,
	SLIM_TKID_METAEL_ANCHOR,
	SLIM_TKID_METAEL_IFRAME,

	SLIM_TKID_META_enums
};

enum {
	SLIM_TKID_METAAT_UNKNOWN = SLIM_TKID_xxMLAT_UNKNOWN,
	SLIM_TKID_METAAT_DUMMY = 0
};

struct TMetaBox_Object_ {
	TOutlineItem_Object fBase;
};
typedef struct TMetaBox_Object_ TMetaBox_Object;

struct TMetaBox_Element_ {
	TOutlineItem_Element fBase;
};
typedef struct TMetaBox_Element_ TMetaBox_Element;

struct TMetaBox_Text_ {
	TOutlineItem_Text fBase;
	slim_pix fEditorTextNode;
};
typedef struct TMetaBox_Text_ TMetaBox_Text;

/* meta info object */

#define SLIM_METABOX_ITEM_FLAG_DOCUMENT			0x00000001
#define SLIM_METABOX_ITEM_FLAG_HIDE_HEADER		0x00000002
#define SLIM_METABOX_ITEM_FLAG_HIDE_BODY		0x00000004
#define SLIM_METABOX_ITEM_FLAG_HIDE_FOOTER		0x00000008
#define SLIM_METABOX_ITEM_FLAG_FOLDED			0x00000010
#define SLIM_METABOX_ITEM_FLAG_SEPARATOR		0x00000020
#define SLIM_METABOX_ITEM_FLAG_INVISIBLE		(SLIM_METABOX_ITEM_FLAG_HIDE_HEADER|SLIM_METABOX_ITEM_FLAG_HIDE_BODY|SLIM_METABOX_ITEM_FLAG_HIDE_FOOTER)
struct TMetaBox_ItemElement_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
	slim_pix fParentItemPix;
	slim_pix fSrcItemPix;
};
typedef struct TMetaBox_ItemElement_ TMetaBox_ItemElement;

enum {
	SLIM_METABOX_TEXT_TYPE_ANON = 0,
	SLIM_METABOX_TEXT_TYPE_TITLE,
	SLIM_METABOX_TEXT_TYPE_DESCRIPTION,
	SLIM_METABOX_TEXT_TYPE_COPYRIGHT,
	SLIM_METABOX_TEXT_TYPE_NAME,
	SLIM_METABOX_TEXT_TYPE_LANGUAGE,
	SLIM_METABOX_TEXT_TYPE_ID,
	SLIM_METABOX_TEXT_TYPEs
};
struct TMetaBox_TextElement_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
	slim_int fType;
	slim_pix fStringPix;
};
typedef struct TMetaBox_TextElement_ TMetaBox_TextElement;

#define SLIM_METABOX_LINK_FLAG_ALTERNATIVE	0x00000001
#define SLIM_METABOX_LINK_FLAG_REVERSE		0x00000002
#define SLIM_METABOX_LINK_FLAG_REPLACED		0x00000004
#define SLIM_METABOX_LINK_FLAG_ATTACHEMENT	0x00000008
enum {
	SLIM_METABOX_LINK_TYPE_ANON = 0,
	SLIM_METABOX_LINK_TYPE_HYPERLINK,
	SLIM_METABOX_LINK_TYPE_SUBMIT_GET,
	SLIM_METABOX_LINK_TYPE_SUBMIT_POST,
	SLIM_METABOX_LINK_TYPE_IMAGE,
	SLIM_METABOX_LINK_TYPE_STYLESHEET,
	SLIM_METABOX_LINK_TYPE_SCRIPT,
	SLIM_METABOX_LINK_TYPE_ICON,
	SLIM_METABOX_LINK_TYPE_TEXT,
	SLIM_METABOX_LINK_TYPE_OBJECT,
	SLIM_METABOX_LINK_TYPE_META,
	SLIM_METABOX_LINK_TYPE_PREV,
	SLIM_METABOX_LINK_TYPE_NEXT,
	SLIM_METABOX_LINK_TYPE_START,
	SLIM_METABOX_LINK_TYPE_END,
	SLIM_METABOX_LINK_TYPE_UP,
	SLIM_METABOX_LINK_TYPE_HOME,
	SLIM_METABOX_LINK_TYPE_TOP,
	SLIM_METABOX_LINK_TYPE_PARENT,
	SLIM_METABOX_LINK_TYPE_CHILD,
	SLIM_METABOX_LINK_TYPE_SIBLING,
	SLIM_METABOX_LINK_TYPE_CONTENTS,
	SLIM_METABOX_LINK_TYPE_INDEX,
	SLIM_METABOX_LINK_TYPE_GLOSSARY,
	SLIM_METABOX_LINK_TYPE_COPYRIGHT,
	SLIM_METABOX_LINK_TYPE_CHAPTER,
	SLIM_METABOX_LINK_TYPE_SECTION,
	SLIM_METABOX_LINK_TYPE_SUBSECTION,
	SLIM_METABOX_LINK_TYPE_APPENDIX,
	SLIM_METABOX_LINK_TYPE_HELP,
	SLIM_METABOX_LINK_TYPE_BOOKMARK,
	SLIM_METABOX_LINK_TYPE_FOOTNOTE,
	SLIM_METABOX_LINK_TYPE_CITATION,
	SLIM_METABOX_LINK_TYPE_BIBLIOGRAPHY,
	SLIM_METABOX_LINK_TYPE_NAVIGATION,
	SLIM_METABOX_LINK_TYPE_SEARCH,
	SLIM_METABOX_LINK_TYPE_BANNER,
	SLIM_METABOX_LINK_TYPE_TRADEMARK,
	SLIM_METABOX_LINK_TYPE_AUTHOR,
	SLIM_METABOX_LINK_TYPE_EDITOR,
	SLIM_METABOX_LINK_TYPE_PUBLISHER,
	SLIM_METABOX_LINK_TYPE_MADE,
	SLIM_METABOX_LINK_TYPEs
};
struct TMetaBox_LinkElement_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
	slim_int fType;
	slim_int fMedia;
	slim_pix fURLStringPix;
};
typedef struct TMetaBox_LinkElement_ TMetaBox_LinkElement;

enum {
	SLIM_METABOX_CONTENT_TYPE_ANON = 0,
	SLIM_METABOX_CONTENT_TYPE_CONTENT,
	SLIM_METABOX_CONTENT_TYPE_TITLE,
	SLIM_METABOX_CONTENT_TYPE_DESCRIPTION,
	SLIM_METABOX_CONTENT_TYPE_ATTACHEMENT,
	SLIM_METABOX_CONTENT_TYPEs
};
struct TMetaBox_ContentElement_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
	slim_int fType;
	slim_int fMIMEType;
	slim_pix fContentDataPix;
	slim_pix fBaseURLStringPix;
};
typedef struct TMetaBox_ContentElement_ TMetaBox_ContentElement;

struct TMetaBox_CategoryElement_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
	slim_pix fStringPix;
};
typedef struct TMetaBox_CategoryElement_ TMetaBox_CategoryElement;

enum {
	SLIM_METABOX_PERSON_TYPE_ANON = 0,
	SLIM_METABOX_PERSON_TYPE_AUTHOR,
	SLIM_METABOX_PERSON_TYPE_EDITOR,
	SLIM_METABOX_PERSON_TYPE_PUBLISHER,
	SLIM_METABOX_PERSON_TYPE_CONTRIBUTOR,
	SLIM_METABOX_PERSON_TYPEs
};
struct TMetaBox_PersonElement_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
	slim_int fType;
	slim_pix fStringPix;
};
typedef struct TMetaBox_PersonElement_ TMetaBox_PersonElement;

enum {
	SLIM_METABOX_DATE_TYPE_ANON = 0,
	SLIM_METABOX_DATE_TYPE_MODIFIED,
	SLIM_METABOX_DATE_TYPE_PUBLISHED,
	SLIM_METABOX_DATE_TYPE_CREATED,
	SLIM_METABOX_DATE_TYPE_VISITED,
	SLIM_METABOX_DATE_TYPE_AGGREGATED,
	SLIM_METABOX_DATE_TYPE_EXPIRED,
	SLIM_METABOX_DATE_TYPEs
};
struct TMetaBox_DateElement_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
	slim_int fType;
	slim_pix fStringPix;
	/* slim_date fDate; */
};
typedef struct TMetaBox_DateElement_ TMetaBox_DateElement;

#define SLIM_METABOX_INT_FLAG_PERCENT	0x00000001
enum {
	SLIM_METABOX_INT_TYPE_ANON = 0,
	SLIM_METABOX_INT_TYPE_SIZE,
	SLIM_METABOX_INT_TYPE_WIDTH,
	SLIM_METABOX_INT_TYPE_HEIGHT,
	SLIM_METABOX_INT_TYPE_MIMETYPE,
	SLIM_METABOX_INT_TYPE_DESCENDANTS,
	SLIM_METABOX_INT_TYPE_READ,
	SLIM_METABOX_INT_TYPEs
};
struct TMetaBox_IntegerElement_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
	slim_int fType;
	slim_int fInteger;
};
typedef struct TMetaBox_IntegerElement_ TMetaBox_IntegerElement;

/* abstract format object */

struct TMetaBox_Header_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
};
typedef struct TMetaBox_Header_ TMetaBox_Header;

struct TMetaBox_Body_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
};
typedef struct TMetaBox_Body_ TMetaBox_Body;

struct TMetaBox_Footer_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
};
typedef struct TMetaBox_Footer_ TMetaBox_Footer;

struct TMetaBox_Block_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
};
typedef struct TMetaBox_Block_ TMetaBox_Block;

struct TMetaBox_Anchor_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
	slim_pix fURLStringPix;
};
typedef struct TMetaBox_Anchor_ TMetaBox_Anchor;

struct TMetaBox_IFrame_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
	slim_pix fContentDataPix;
	slim_int fMIMEType;
	slim_pix fBaseURLStringPix;
	slim_pix fPageFrame;
};
typedef struct TMetaBox_IFrame_ TMetaBox_IFrame;

struct TMetaBox_HorizontalLine_ {
	TOutlineItem_Element fBase;
	slim_int fFlag;
};
typedef struct TMetaBox_HorizontalLine_ TMetaBox_HorizontalLine;

union TMetaBox_ {
	TMetaBox_Object uObject;
	TMetaBox_Element uElement;
	TMetaBox_Text uText;

	TMetaBox_ItemElement uItemElement;
	TMetaBox_TextElement uTextElement;
	TMetaBox_LinkElement uLinkElement;
	TMetaBox_ContentElement uContentElement;
	TMetaBox_CategoryElement uCategoryElement;
	TMetaBox_PersonElement uPersonElement;
	TMetaBox_DateElement uDateElement;
	TMetaBox_IntegerElement uIntegerElement;

	TMetaBox_Header uHeader;
	TMetaBox_Body uBody;
	TMetaBox_Footer uFooter;
	TMetaBox_Block uBlock;
	TMetaBox_Anchor uAnchor;
	TMetaBox_IFrame uIFrame;
};

/*
 * MetaPageMaker
 */

#define SLIM_METAPMAKER_FLAG_DONE	0x00000001
#define SLIM_METAPMAKER_FLAG_ERROR	0x00000002


SLIM_END_C_LINKAGE
#endif
