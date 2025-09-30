/*
	xmlread.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef SLIM_XML_READER_H_PRIVATE
#define SLIM_XML_READER_H_PRIVATE

#include <slim/libinet.h>

SLIM_BEGIN_C_LINKAGE

/* Attributes */
struct TXMLAttrItem_ {
	TFixedString fURI; /* name space */
	slim_offlen fLocalName;
	slim_offlen fQName; /* prefixed name */
	slim_offlen fValue;
};

enum {
	SLIM_XMLATTR_E_OK = 0,
	SLIM_XMLATTR_E_NOTFOUND = -1,
	SLIM_XMLATTR_E_COLLISION = -2,
	SLIM_XMLATTR_E_INVAL = -3,
	SLIM_XMLATTR_E_NOMEM = -4,
	SLIM_XMLATTR_EXCEPTIONS
};

/* ElementStack/NSMap */
typedef struct TXMLReader_ElementStackRoot_ TXMLReader_ElementStackRoot;
struct TXMLReader_ElementStackRoot_ {
	slim_int fDepth;
};

typedef struct TXMLReader_ElementStackItem_ TXMLReader_ElementStackItem;
struct TXMLReader_ElementStackItem_ {
	TFixedString fQName;
};

#define TXMLReader_ElementStackItem_Initialize(self) ((self)->fQName = slim_nil)
#define TXMLReader_ElementStackItem_Finalize(self) { if((self)->fQName) TFixedString_Delete((self)->fQName); }

typedef struct TXMLReader_NSMapItem_ TXMLReader_NSMapItem;
struct TXMLReader_NSMapItem_ {
	TFixedString fPrefix;
	TFixedString fURI;
	slim_pix fOverridingItem;	/* this mapping is overriding fOverridingItem (ancestor) */
	slim_pix fOverriddenItem;	/* this mapping is overridden by fOverriddenItem (descendant) */
};

#define TXMLReader_NSMapItem_Initialize(self) ((self)->fPrefix = (self)->fURI = slim_nil)


/* XMLReader */

#define SLIM_XML_SAX_STATE_NONE	SLIM_FLAG_NONE
#define SLIM_XML_SAX_STATE_BeforeRoot	0x00000001
#define SLIM_XML_SAX_STATE_StartTag	0x00000002
#define SLIM_XML_SAX_STATE_EndTag	0x00000004
#define SLIM_XML_SAX_STATE_Content	0x00000008
#define SLIM_XML_SAX_STATE_AfterRoot	0x00000010
#define SLIM_XML_SAX_STATE_EOF	0x00000020

#define SLIM_XML_SAX_STATE_MASK (\
	SLIM_XML_SAX_STATE_BeforeRoot |\
	SLIM_XML_SAX_STATE_StartTag |\
	SLIM_XML_SAX_STATE_EndTag |\
	SLIM_XML_SAX_STATE_Content |\
	SLIM_XML_SAX_STATE_AfterRoot |\
	SLIM_XML_SAX_STATE_EOF \
)

#define SLIM_XMLREADER_RESOLVE_REF_BUF_LEN 24

#define TXMLReader_GetParseException(self) ((self)->fException)
#define TXMLReader_State(self) ((self)->fFlag & SLIM_XML_SAX_STATE_MASK)
#define TXMLReader_SetState(self, state) ((self)->fFlag = ((self)->fFlag & ~SLIM_XML_SAX_STATE_MASK) | (state))

#define TXMLReader_GetACSProperty_Callbacks(self) ((self)->fACSProperty.fCallbacks)

#define TXMLReader_IncrElementStackDepth(self) TXMLReader_IncrDecrElementStackDepth((self), 1)
#define TXMLReader_DecrElementStackDepth(self) TXMLReader_IncrDecrElementStackDepth((self), -1)
#define TXMLReader_ElementStackDepth(self) TXMLReader_IncrDecrElementStackDepth((self), 0)

#define TXMLReader_DoesIgnoreGrammerError(self) ((self)->fACSFeature.fIgnoreGrammerError)
#define TXMLReader_DoesPermitInvalidReference(self)	((self)->fACSFeature.fPermitInvalidReference)
#define TXMLReader_DoesResolveInternalEntity(self)	((self)->fACSFeature.fResolveInternalEntity)

SLIM_END_C_LINKAGE

#endif
