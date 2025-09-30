/*
	xmlwrite.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_XML_XMLWRITE_H_PRIVATE
#define SLIM_XML_XMLWRITE_H_PRIVATE

#include <slim/libcore.h>
#include <slim/xml/xmlwrite.h>

/* workaround against nf32 */
#include <slim/private/version.h>
#if SLIM_VERSION_MAJOR == (3) && SLIM_VERSION_MINOR == (2)
#include <slim/private/www/ml/svg/svgbase.h> /* for TLinearArray */
#endif

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_DEBUG
#define SLIM_XMLW_TRACE()  SLIM_DP(("[SVG Trace] %s:%d", __FILE__, __LINE__))
#define SLIM_XMLW_TRACE_IF(exp) {if (exp) { SLIM_XMLW_TRACE(); }}
#else
#define SLIM_XMLW_TRACE() ((void)0)
#define SLIM_XMLW_TRACE_IF(exp) ((void)0)
#endif

/**
 * entity of TXMLWStringOutput
 */
struct iTXMLWStringOutput_ {
	TLinearArray fString;
	slim_int fCharset;
};
typedef struct iTXMLWStringOutput_  iTXMLWStringOutput;

#define TXMLWStringOutput_Lock(self) ((iTXMLWStringOutput*)slim_handle_lock((slim_handle)(self)))
#define TXMLWStringOutput_Unlock(self) slim_handle_unlock((slim_handle)(self))
slim_int TXMLWStringOutput_WriteEscapeSS(TXMLWStringOutput self, slim_char* in_s, slim_int in_len);
/**
 * the xml attribute that has a pair of name and value.
 * 
 */
struct TXMLWAttributeItem_ {
	TFixedString fName; /* attribute name */
	TString fValue; /* attribute value */
	TFixedString fNamespace;  /* namespace uri : can be nil */
};
typedef struct TXMLWAttributeItem_ TXMLWAttributeItem;

/**
 * TXMLWAttributeItem initializer
 *
 * @param in_name attribute name
 * @param in_name_len length of in_name
 * @param in_val attribute value 
 * @param in_val_len length of in_val
 * @param in_nsuri namespace uri of the attribute. can be nil.
 * @param in_nsuri_len length of in_nsuri
 * @retval !=slim_false successfully initialized
 * @retval ==slim_false short of memory
 */
slim_bool TXMLWAttributeItem_InitSS(TXMLWAttributeItem* self, slim_char* in_name, slim_int in_name_len, slim_char* in_val, slim_int in_val_len, slim_char* in_nsuri, slim_int in_nsuri_len);

/**
 * TXMLWAttributeItem finalizer
 */
void TXMLWAttributeItem_Tidy(TXMLWAttributeItem* self);

#define TXMLWAttributeItem_Name(self) ((self)->fName)
#define TXMLWAttributeItem_Value(self) ((self)->fValue)
#define TXMLWAttributeItem_Namespace(self) ((self)->fNamespace)

/**
 * the xml namespace declaration to put on xml start tag
 * 
 */
struct TXMLWNamespaceDeclItem_ {
	TFixedString fURI; /** namespace uri */
	TString fPrefix; /** namespace prefix: allows nil. */
};
typedef struct TXMLWNamespaceDeclItem_ TXMLWNamespaceDeclItem;

/**
 * TXMLWNamespaceDeclItem initializer
 *
 * @param in_uri namespace uri
 * @param in_uri_len length of in_uri
 * @param in_prefix namespace prefix. can be nil.
 * @param in_prefix_len length of in_prefix. ignored if in_prefix is nil.
 * @retval !=slim_false successfully initialized
 * @retval ==slim_false short of memory
 */
slim_bool TXMLWNamespaceDeclItem_InitSS(TXMLWNamespaceDeclItem* self, slim_char* in_uri, slim_int in_uri_len, slim_char* in_prefix, slim_int in_prefix_len);

/**
 * TXMLWNamespaceDeclItem finalizer
 */
void TXMLWNamespaceDeclItem_Tidy(TXMLWNamespaceDeclItem* self);

#define TXMLWNamespaceDeclItem_URI(self) ((self)->fURI)
#define TXMLWNamespaceDeclItem_Prefix(self) ((self)->fPrefix)


/**
 * the xml namespace declaration to put on xml start tag
 *
 */
struct TXMLWElementItem_ {
	TFixedString fName; /** element name */
	TFixedString fNamespace; /** element namespace. can be nil */
	slim_pix fAttrList; /** list root of TXMLWAttributeItem . pix is from TXMLWStack::fTree */
	slim_pix fNSDeclList; /** list root of TXMLWAttributeItem. pix is from TXMLWStack::fTree */
};
typedef struct TXMLWElementItem_ TXMLWElementItem;

/**
 * stack to track how xml tags are nested.
 */
struct TXMLWStack_ {
	TTree    fTree; 
	slim_pix fStack; /** list root of  TXMLWElementItem */
};
typedef struct TXMLWStack_ TXMLWStack;


/**
 * TXMLElementStack initializer
 */
slim_bool TXMLWStack_Init(TXMLWStack* self);

/**
 * TXMLElementStack finalizer
 */
void TXMLWStack_Tidy(TXMLWStack* self);

/**
 * ask stack has any item
 *
 * @retval !=slim_true stack is empty
 * @retval ==slim_true stack has one or more item(s)
 */
slim_bool TXMLWStack_HasItem(TXMLWStack* self);

/**
 * push an element to the stack
 *
 * @param in_name attribute name
 * @param in_name_len length of in_name
 * @param in_nsuri element namespace uri. can be nil
 * @param in_nsuri_len length of in_nsuri. ignored if in_nsuri is nil
 * @retval SLIM_E_OK successfully apped
 * @retval SLIM_E_NOMEM short of memory
 */
slim_int TXMLWStack_PushSS(TXMLWStack* self, slim_char* in_name, slim_int in_name_len, slim_char* in_nsuri, slim_int in_nsuri_len);
#define  TXMLWStack_PushCS(self, name, ns) TXMLWStack_PushSS((self), (name), slim_strlen(name), (ns), ((ns) ? slim_strlen(ns) : 0))

/**
 * pop an element from the stack
 */
void TXMLWStack_Pop(TXMLWStack* self);

/**
 * clear attributes and namespace declarations of the top element.
 */
void TXMLWStack_TidyAttrs(TXMLWStack* self);


/**
 * top elememnt name
 *
 * @return name string
 */
TFixedString TXMLWStack_ElementName(TXMLWStack* self);

/**
 * top elememnt namespace
 *
 * @return namespace string
 */
TFixedString TXMLWStack_ElementNamespace(TXMLWStack* self);

/**
 * add an attribute to the top element.
 *
 * @param in_name attribute name
 * @param in_name_len length of in_name
 * @param in_val attribute value 
 * @param in_val_len length of in_val
 * @param in_nsri attribute namespace URI : allow nil
 * @param in_nsri_len length of in_nsuri. ignored if in_nsuri is nil.
 * @retval SLIM_E_OK successfully apped
 * @retval SLIM_E_NOMEM short of memory
 * @retval SLIM_E_INVAL TBD
 */
slim_int TXMLWStack_AppendAttrSS(TXMLWStack* self, slim_char* in_name, slim_int in_name_len, slim_char* in_val, slim_int in_val_len, slim_char* in_nsuri, slim_int in_nsuri_len);
#define  TXMLWStack_AppendAttrCS(self, name, val, ns) TXMLWStack_AppendAttrSS((self), (name), slim_strlen(name), (val), slim_strlen(val), (ns), ((ns) ? slim_strlen(ns) : 0))

/**
 * add an namespace declaration to the top element
 *
 * @param in_uri namespace uri
 * @param in_uri_len  length of in_uri_len
 * @param in_prefix namespace prefix
 * @param in_prefix_len length of in_prefix
 * @retval SLIM_E_OK successfully apped
 * @retval SLIM_E_NOMEM short of memory
 * @retval SLIM_E_INVAL TBD
 */
slim_int TXMLWStack_AppendNSDeclSS(TXMLWStack* self, slim_char* in_uri, slim_int in_uri_len, slim_char* in_prefix, slim_int in_prefix_len, slim_int in_charset);
#define  TXMLWStack_AppendNSDeclCS(self, uri, prefix, charset) TXMLWStack_AppendNSDeclSS((self), (uri), slim_strlen(uri), (prefix), ((prefix) ? slim_strlen(prefix) : 0), charset)

slim_pix TXMLWStack_FirstNSDecl(TXMLWStack* self);
#define  TXMLWStack_NextNSDecl(self, pix) TTree_Next(&((self)->fTree), (pix))
slim_pix TXMLWStack_FirstAttr(TXMLWStack* self);
#define  TXMLWStack_NextAttr(self, pix) TTree_Next(&((self)->fTree), (pix))

#define  TXMLWStack_LockAttr(self, pix) ((TXMLWAttributeItem*)TTree_LockItem(&((self)->fTree), (pix)))
#define  TXMLWStack_UnlockAttr(self, pix) TTree_UnlockItem(&((self)->fTree), (pix))
#define  TXMLWStack_LockNSDecl(self, pix) ((TXMLWNamespaceDeclItem*)TTree_LockItem(&((self)->fTree), (pix)))
#define  TXMLWStack_UnlockNSDecl(self, pix) TTree_UnlockItem(&((self)->fTree), (pix))

slim_bool XMLWriter_IsValidNameSS(slim_char *in_str, slim_int in_strlen, slim_int in_charset);
slim_bool XMLWriter_IsValidNameCS(slim_char *in_str, slim_int in_charset);
slim_bool XMLWriter_IsValidCDataSS(slim_char* in_str, slim_int in_strlen, slim_int in_charset);

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_H_PRIVATE*/

