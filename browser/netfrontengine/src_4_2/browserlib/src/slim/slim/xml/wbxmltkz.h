/*
	wbxmltkz.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WBXML_TOKENIZER_H
#define SLIM_WBXML_TOKENIZER_H

SLIM_BEGIN_C_LINKAGE

#define SLIM_WBXML_GLOBALTK_SWITCH_PAGE	0x00
#define SLIM_WBXML_GLOBALTK_END	0x01
#define SLIM_WBXML_GLOBALTK_ENTITY	0x02
#define SLIM_WBXML_GLOBALTK_PI	0x43
#define SLIM_WBXML_GLOBALTK_STR_I	0x03
#define SLIM_WBXML_GLOBALTK_STR_T	0x83
#define SLIM_WBXML_GLOBALTK_EXT_I_0	0x40
#define SLIM_WBXML_GLOBALTK_EXT_I_1	0x41
#define SLIM_WBXML_GLOBALTK_EXT_I_2	0x42
#define SLIM_WBXML_GLOBALTK_EXT_T_0	0x80
#define SLIM_WBXML_GLOBALTK_EXT_T_1	0x81
#define SLIM_WBXML_GLOBALTK_EXT_T_2	0x82
#define SLIM_WBXML_GLOBALTK_EXT_0	0xC0
#define SLIM_WBXML_GLOBALTK_EXT_1	0xC1
#define SLIM_WBXML_GLOBALTK_EXT_2	0xC2
#define SLIM_WBXML_GLOBALTK_LITERAL	0x04
#define SLIM_WBXML_GLOBALTK_LITERAL_C	0x44
#define SLIM_WBXML_GLOBALTK_LITERAL_A	0x84
#define SLIM_WBXML_GLOBALTK_LITERAL_AC	0xC4
#define SLIM_WBXML_GLOBALTK_OPAQUE	0xC3


enum {
	SLIM_WBXMLTK_TYPE_Unknown = SLIM_XXTOKEN_TYPE_UNKNOWN,
	SLIM_WBXMLTK_TYPE_Tag,
	SLIM_WBXMLTK_TYPE_LiteralTag,
	SLIM_WBXMLTK_TYPE_AttrStart,
	SLIM_WBXMLTK_TYPE_LiteralAttrStart,
	SLIM_WBXMLTK_TYPE_AttrVal,
	SLIM_WBXMLTK_TYPE_Inline,
	SLIM_WBXMLTK_TYPE_TableRef,
	SLIM_WBXMLTK_TYPE_Ext_I,
	SLIM_WBXMLTK_TYPE_Ext_T,
	SLIM_WBXMLTK_TYPE_Ext,
	SLIM_WBXMLTK_TYPE_Entity,
	SLIM_WBXMLTK_TYPE_PI,
	SLIM_WBXMLTK_TYPE_Opaque,
	SLIM_WBXMLTK_TYPE_Header,
	SLIM_WBXMLTK_TYPE_ContentEnd,
	SLIM_WBXMLTK_TYPEs
};

typedef struct TWBXMLToken_ TWBXMLToken;
struct TWBXMLToken_ {
	TxxToken fBase;
	union{
		slim_int Offset;
		slim_int Entcode;
		slim_split_ss Inline;
		slim_split_ss Opaque;
		struct {
			slim_int fPage;
			slim_split_ss fAttr;
		}PI;
		struct {
			slim_int fPage;
			slim_int fNum;
			union {
				slim_int ID;
				slim_int Offset;
				slim_split_ss Inline;
			}u;
		}Ext;
		struct {
			union {
				slim_int ID;
				slim_int Offset;
			}u;
			slim_short fTagPage;
			slim_short fAttrPage;
			slim_split_ss fAttrs;
			slim_bool fHasContent;
		}Tag;
		struct {
			slim_int fPage;
			union {
				slim_int ID;
				slim_int Offset;
			}u;
		}Attr;
	}u;
};

typedef struct TWBXMLStringTable_ TWBXMLStringTable;
struct TWBXMLStringTable_ {
	slim_vhandle fStringTable;
	slim_int fStringTableLen;
	slim_int fCharSet;
	slim_char * fTermChar;
};

typedef struct TWBXMLTokenizerClass_ TWBXMLTokenizerClass;
struct TWBXMLTokenizerClass_ {
	TTokenizerClass fBase;
};

typedef struct TWBXMLStateStack_ TWBXMLStateStack;
struct TWBXMLStateStack_ {
	TIntArray fStack;
	slim_int fDepth;
};

typedef struct TWBXMLTokenizer_ TWBXMLTokenizer;
struct TWBXMLTokenizer_ {
	TTokenizer fBase;
	slim_int fFlag;
	slim_int fTagPage;
	slim_int fAttrPage;
	slim_int fMajorVersion;
	slim_int fMinorVersion;
	slim_int fCharSet;
	slim_char * fTermChar;
	TFixedString fPubID;
	TWBXMLStringTable fStringTable;
	TWBXMLToken fCurrentToken;
};

SLIM_END_C_LINKAGE
#endif
