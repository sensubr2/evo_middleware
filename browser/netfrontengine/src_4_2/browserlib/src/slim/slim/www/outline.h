/*
	outline.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_OUTLINE_H
#define SLIM_WWW_OUTLINE_H

#include <slim/www/xxmlscma.h>

SLIM_BEGIN_C_LINKAGE

/*
 * DocTree
 */

#ifdef SLIM_CONFIG_POINTER_MEMNODE
#define TBaseDocTree TPtrTree
#define TBaseDocTreeVisit TPtrTreeVisit
#define TBaseDocTreeTraverse TPtrTreeTraverse
#define TBaseDocTreeTraverseVisit TPtrTreeTraverseVisit
#else
#define TBaseDocTree TTree
#define TBaseDocTreeVisit TTreeVisit
#define TBaseDocTreeTraverse TTreeTraverse
#define TBaseDocTreeTraverseVisit TTreeTraverseVisit
#endif
	
struct TDocTree_ {
	TBaseDocTree fBase;
};
typedef struct TDocTree_ TDocTree;

typedef TBaseDocTreeTraverse TDocTreeTraverse;
typedef TDocTreeTraverse TPageOutlineTraverse;
typedef TBaseDocTreeTraverseVisit TDocTreeTraverseVisit;
typedef TDocTreeTraverseVisit TPageOutlineTraverseVisit;
typedef TBaseDocTreeVisit TDocTreeVisit;
typedef TDocTreeVisit TPageOutlineVisit;

/*
 * OutlineNameID
 */
typedef struct TOutlineNameID_ TOutlineNameID;
struct TOutlineNameID_ {
	TxxMLInfo *fxxMLInfo;
	TxxMLItem fNameItem;
};

/*
 * OutlinePrefixInfo
 */

struct TOutlinePrefixInfo_ {
	TFixedString fURI;
	TFixedString fPrefix;
};
typedef struct TOutlinePrefixInfo_ TOutlinePrefixInfo;

/*
 * OutlineItem
 */

enum {
	SLIM_OUTLINE_TYPEID_ROOT,
	SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT,
	SLIM_OUTLINE_TYPEID_ELEMENT,
	SLIM_OUTLINE_TYPEID_TEXT,
	SLIM_OUTLINE_TYPEID_COMMENT,
	SLIM_OUTLINE_TYPEID_CDATASECTION,
	SLIM_OUTLINE_TYPEID_PI,
	SLIM_OUTLINE_TYPEIDS
};

#define SLIM_OUTLINEITEM_BY_SCRIPT	0x00000001 /* to identify whether TOutlineItem_Element is created by script, if YES, DONNOT recall input history. */
#define SLIM_OUTLINEITEM_COMPAREDOCUMENT_FOUND	0x00001000
#define SLIM_OUTLINEITEM_COMPAREDOCUMENT_THIS	0x00002000
#define SLIM_OUTLINEITEM_BY_CREATELEMENTNS	0x00004000

typedef struct TOutlineItemType_ TOutlineItemType;
struct TOutlineItemType_ {
	slim_int fID;
	slim_int fVariantFlag;	/* do not use this field except the wizards */
};

#define SLIM_OUTLINEITEM_MEMBER_COMMON						\
	SLIM_ROM TOutlineItemType *fType;						\
	slim_int fInputOffset;	/* offset in data fed by ContentReader */

#define SLIM_OUTLINEITEM_MEMBER_ELEMENTBASE					\
	SLIM_OUTLINEITEM_MEMBER_COMMON							\
	TOutlineNameID fNameID;									\
	slim_pix fPrefixInfo;									\
	slim_pix fAttrPix;

#define SLIM_OUTLINEITEM_MEMBER_CHARACTERDATA				\
	SLIM_OUTLINEITEM_MEMBER_COMMON							\
	slim_int fOffset;		/* offset in ContentString */	\
	slim_int fLength;

struct TOutlineItem_Object_ {
	SLIM_OUTLINEITEM_MEMBER_COMMON
};
typedef struct TOutlineItem_Object_ TOutlineItem_Object;

struct TOutlineItem_Root_ {
	SLIM_OUTLINEITEM_MEMBER_COMMON
	slim_int fFlag;
};
typedef struct TOutlineItem_Root_ TOutlineItem_Root;

struct TOutlineItem_SimpleElement_ {
	SLIM_OUTLINEITEM_MEMBER_ELEMENTBASE
};
typedef struct TOutlineItem_SimpleElement_ TOutlineItem_SimpleElement;

struct TOutlineItem_Element_ {
	SLIM_OUTLINEITEM_MEMBER_ELEMENTBASE
	slim_pix fEditorElement;
	slim_int fFlag;
};
typedef struct TOutlineItem_Element_ TOutlineItem_Element;

struct TOutlineItem_CharacterData_ {	/* virtual */
	SLIM_OUTLINEITEM_MEMBER_CHARACTERDATA
};
typedef struct TOutlineItem_CharacterData_ TOutlineItem_CharacterData;

struct TOutlineItem_Text_ {
	SLIM_OUTLINEITEM_MEMBER_CHARACTERDATA
};
typedef struct TOutlineItem_Text_ TOutlineItem_Text;

struct TOutlineItem_Comment_ {
	SLIM_OUTLINEITEM_MEMBER_CHARACTERDATA
};
typedef struct TOutlineItem_Comment_ TOutlineItem_Comment;

/*
	Implementation of struct THTMLBoxHandlers (member struct fText) assumes that 
	Text and CDATASection is the same.
*/
struct TOutlineItem_CDATASection_ {
	SLIM_OUTLINEITEM_MEMBER_CHARACTERDATA
};
typedef struct TOutlineItem_CDATASection_ TOutlineItem_CDATASection;

enum {
	SLIM_OUTLINE_PI_TARGET_ANON,
	SLIM_OUTLINE_PI_TARGET_XMLSTYLESHEET,
	SLIM_OUTLINE_PI_TARGETS
};

struct TOutlineItem_PI_ {
	SLIM_OUTLINEITEM_MEMBER_COMMON
	slim_offlen fTarget;
	slim_offlen fData;
	slim_int fTargetType;
	slim_opaque fAuxData;
};
typedef struct TOutlineItem_PI_ TOutlineItem_PI;

#define SLIM_OUTLINE_TEXTVARIANT_NBSP		0x00000001
#define SLIM_OUTLINE_TEXTVARIANT_SHY		0x00000002
#define SLIM_OUTLINE_VARIANT_LEAF			0x00000004
#define SLIM_OUTLINE_VARIANT_IMPLICIT		0x00000008

typedef union TOutlineItem_ TOutlineItem;
union TOutlineItem_ {
	TOutlineItem_Object uObject;
	TOutlineItem_Root uRoot;
	TOutlineItem_SimpleElement uSimpleElement;
	TOutlineItem_Element uElement;
	TOutlineItem_CharacterData uCharacterData;
	TOutlineItem_Text uText;
	TOutlineItem_Comment uComment;
	TOutlineItem_CDATASection uCDATASection;
	TOutlineItem_PI uPI;
};

#define SLIM_OUTLINEITEM_DOCUMENT_POSITION_NONE			0x00
#define SLIM_OUTLINEITEM_DOCUMENT_POSITION_DISCONNECTED 0x01
#define SLIM_OUTLINEITEM_DOCUMENT_POSITION_PRECEDING    0x02
#define SLIM_OUTLINEITEM_DOCUMENT_POSITION_FOLLOWING    0x04
#define SLIM_OUTLINEITEM_DOCUMENT_POSITION_CONTAINS     0x08
#define SLIM_OUTLINEITEM_DOCUMENT_POSITION_CONTAINED_BY 0x10
#define SLIM_OUTLINEITEM_DOCUMENT_POSITION_IMPLEMENTATION_SPECIFIC 0x20

/*
 * PageOutline
 */
struct TPageOutlineClass_ {
	TxxMLSchemaStore *fSchemaStore;
	slim_int fTabWidth;
};
typedef struct TPageOutlineClass_ TPageOutlineClass;

typedef slim_int (*PageOutline_ItemSizeProc)(slim_int in_outline_item_type, TOutlineNameID *in_nameid, slim_int in_default_size);

#ifndef SLIM_CONFIG_OL_HASHSIZE_NAMED
#define SLIM_CONFIG_OL_HASHSIZE_NAMED	89
#endif
#ifndef SLIM_CONFIG_OL_HASHSIZE_CLASSED
#define SLIM_CONFIG_OL_HASHSIZE_CLASSED	89
#endif

struct TPageOutline_ {
	TDocTree fTree;
	TPageOutlineClass *fClass;
	PageOutline_ItemSizeProc fItemSizeProc;
	slim_int fFlag;
	slim_int fMIMEType;
#ifdef CR_NDS_PLUGIN_MIMETYPE_ADD
	TFixedString fMimeType;
#endif /* CR_NDS_PLUGIN_MIMETYPE_ADD*/
	TFixedString fLanguage;
	TFixedString fDocTypeName;
	TFixedString fDocTypePublicID;
	TFixedString fDocTypeSystemID;
	slim_int fContentLen;
	TContentString fContentString;
	slim_int fOriginalCharSet;
	slim_pix fUnreadablePix;
	slim_int fUnreadableDir;
	slim_pix fDOMUnreadablePix;
	slim_int fDOMUnreadableDir;
	slim_int fDOMUnreadableOffset;	/* offset in data fed by ContentReader */
	slim_pix fUnchainRoot;
	slim_pix fDeleteRoot;
	slim_pix fPrefixInfoList;

	slim_pix fNamedElementTree;
	THash fNamedElemCIHash;
	slim_opaque fNamedElemCIHashTable[SLIM_CONFIG_OL_HASHSIZE_NAMED];
	THash fNamedElemCSHash;
	slim_opaque fNamedElemCSHashTable[SLIM_CONFIG_OL_HASHSIZE_NAMED];

	slim_pix fClassedElementTree;
	THash fClassedElemCIHash;
	slim_opaque fClassedElemCIHashTable[SLIM_CONFIG_OL_HASHSIZE_CLASSED];
	THash fClassedElemCSHash;
	slim_opaque fClassedElemCSHashTable[SLIM_CONFIG_OL_HASHSIZE_CLASSED];
};
typedef struct TPageOutline_ TPageOutline;

/*
 * OutlineAttributes
 */
typedef struct TOutlineAttrItem_ TOutlineAttrItem;
struct TOutlineAttrItem_ {
	TOutlineNameID fNameID;
	slim_offlen fValue;
	slim_pix fPrefixInfo;
	slim_pix fNextItemPix;
};

typedef struct TOutlineAttributes_ TOutlineAttributes;
struct TOutlineAttributes_ {
	slim_int fAttrsFlag;
	slim_pix fLastItemPix; /* Used when append */
	slim_pix fItemList; /* a list of TOutlineAttrItem */
/* add two parameter, in order to compile browserlib*/
	slim_int fLength;
	TOutlineAttrItem fList[1];
};

struct TOutlineAttributesWriter_ {
	TPageOutline *fOutline;
	slim_pix fAttrPix;
	slim_pix fCurrentPix;
	TOutlineAttributes *fCurrent;
};
typedef struct TOutlineAttributesWriter_ TOutlineAttributesWriter;

typedef struct TOutlineAttributesReader_ TOutlineAttributesReader;
struct TOutlineAttributesReader_ {
	slim_pix fEndItemPix; /* Check whether fEndItemPix equeals fCurrentItemPix, to find out if it is the end */
	slim_pix fCurrentItemPix;
	TOutlineNameID *fNameID;
	slim_split_ss fValue;
	slim_char *fContentString;
	slim_int fAttrsFlag;
	TPageOutline *fOutline;
	slim_pix fPrefixInfo; /* fPrefixInfo has been used outside. It was gained through TOutlineAttrItem *fAttrItem */
};


/*
 * OutlineNodeList 
 */

typedef struct TOutlineNodeList_ TOutlineNodeList;
struct TOutlineNodeList_ {
	slim_int fLength;
	slim_pix fRootPix;
	TPageOutline *fOutline;
};

#define TOutlineNodeList_Length(self) ((self)->fLength)

/*
 * OutlineGroupedElem
 */

struct TOutlineGroupedElemList_ {
	slim_opaque fHashNext;
	TFixedString fValue;
	slim_int fNumOfInfo;
};
typedef struct TOutlineGroupedElemList_ TOutlineGroupedElemList;

struct TOutlineGroupedElemInfo_ {
	slim_pix fElemPix;
	slim_pix fAttrPix;
	slim_pix fAttrIdx;
	slim_short fSrc;
	slim_int fFlag;
	slim_int fGeneration;
};
typedef struct TOutlineGroupedElemInfo_ TOutlineGroupedElemInfo;

SLIM_END_C_LINKAGE

#endif
