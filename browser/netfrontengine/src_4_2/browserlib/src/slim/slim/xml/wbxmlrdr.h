/*
	wbxmlrdr.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef SLIM_WBXML_READER_H
#define SLIM_WBXML_READER_H

#include <slim/libinet.h>

SLIM_BEGIN_C_LINKAGE

typedef struct TBinaryXMLReader_ TBinaryXMLReader;

/*
 * WBXMLTokenResolver
 */
typedef struct TWBXMLTokenResolver_ TWBXMLTokenResolver;

typedef struct TWBXMLTokenResolverArg_ TWBXMLTokenResolverArg;
struct TWBXMLTokenResolverArg_ {
	slim_int fPage;
	slim_int fID;	
	struct {
		slim_int fCharSet;
		slim_int fNum;
		slim_split_ss fString;
	}fExt;
	struct {
		slim_int fCharSet;
		slim_byte* fData;
		slim_int fLen;
		slim_split_ss fAttrName;
	}fOpaque;
	struct {
		slim_int fCharSet;
		slim_split_ss fString;
		slim_bool fAllocated;
	}fOutput;
	struct {
		slim_int fCharSet;
		slim_split_ss fString;
		slim_bool fAllocated;
	}fValPrefix;
	struct {
		slim_int fCharSet;
		slim_split_ss fString;
	}fStr;
	struct {
		slim_int fCharSet;
		slim_int fEntCode;
	}fEnt;
};

typedef struct TWBXMLTokenResolverClass_ TWBXMLTokenResolverClass;
struct TWBXMLTokenResolverClass_ {
	void (*fTidy)(TWBXMLTokenResolver *in_self);
	slim_bool  (*fSetPublicID)(TWBXMLTokenResolver *in_self, slim_char *in_s, slim_int in_len);
	slim_bool  (*fGetTagString)(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg);
	slim_bool  (*fGetAttrStartString)(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg);
	slim_bool  (*fGetAttrValString)(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg);
	slim_int  (*fGetExtensionAttrValString)(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg);
	slim_int  (*fHandleExtensionTag)(TWBXMLTokenResolver *in_self, TBinaryXMLReader *in_reader, TWBXMLTokenResolverArg *inout_arg);
	slim_int (*fResolveStringInContent)(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg);
	slim_int (*fResolveStringAttrVal)(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg);
	slim_int (*fResolveEntity)(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg);
	slim_int (*fFormatOpaqueAttrVal)(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg);

};

struct TWBXMLTokenResolver_ {
	TWBXMLTokenResolverClass *fClass;
	slim_opaque fUserData;
};

/* API */
#define TWBXMLTokenResolver_GetUserData(self) ((self)->fUserData)

/*
 * BinaryXMLReader
 */

typedef struct TBinaryXMLReaderClass_ TBinaryXMLReaderClass;
struct TBinaryXMLReaderClass_ {
	TXMLReaderClass fBase;
	TWBXMLTokenizerClass *fTokenizerClass;
};

struct TBinaryXMLReader_ {
	TXMLReader fBase;
	TWBXMLTokenizer fTokenizer;
	TXMLTokenizeModule fTokenizeModule;
	slim_split_ss fTagStr;
	slim_split_ss fAttrStartStr;
	slim_split_ss fAttrValStr;
	TString fStrBuf;
	slim_int fOutputEncoding;
	TWBXMLTokenResolver *fTokenResolver;
};

/* API */
#define TBinaryXMLReader_SetOutputEncoding(self, enc) ((self)->fOutputEncoding = (enc))
#define TBinaryXMLReader_GetOutputEncoding(self) ((self)->fOutputEncoding)

SLIM_END_C_LINKAGE

#endif
