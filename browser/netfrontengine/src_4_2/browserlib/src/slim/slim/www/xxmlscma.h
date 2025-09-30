/*
	xxmlscma.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_XXMLSCHEMA_H
#define SLIM_XXMLSCHEMA_H

SLIM_BEGIN_C_LINKAGE

/* config */
#ifndef SLIM_xxMLSCHEMA_MAX_ITEMS
#define SLIM_xxMLSCHEMA_MAX_ITEMS	32
#endif

#ifndef SLIM_xxMLINFO_MAX_ITEMS
#define SLIM_xxMLINFO_MAX_ITEMS		24
#endif

typedef struct TxxMLElementInfo_ TxxMLElementInfo;
typedef struct TxxMLAttrInfo_ TxxMLAttrInfo;
typedef struct TxxMLItem_ TxxMLItem;
typedef struct TxxMLInfo_ TxxMLInfo;
typedef struct TxxMLSchema_ TxxMLSchema;
typedef struct TxxMLSchemaStore_ TxxMLSchemaStore;

/* xxMLElementInfo */
#define SLIM_TKID_xxMLEL_UNKNOWN	-1
#define SLIM_TKID_xxMLEL_ANON		-2
struct TxxMLElementInfo_ {
	TToken fBase;
};

/* xxMLAttrInfo */
#define SLIM_TKID_xxMLAT_UNKNOWN	-1
#define SLIM_TKID_xxMLAT_ANON		-2
struct TxxMLAttrInfo_ {
	TToken fBase;
};

/* xxMLItem */
struct TxxMLItem_ {
	union {
		TFixedString FS;
		TToken *TK;
	} u;
};

/* xxMLInfo */

#define SLIM_xxMLINFO_FLAG_IGNORECASE	0x00000001
#define SLIM_xxMLINFO_FLAG_USE_FS		0x00000002 /* using fixed string instead of TToken */
#define SLIM_xxMLINFO_FLAG_USE_XML_INFO	0x00000004 /* future use: use TXMLApp{Element,Attr}Info instead of TxxML{Element,Attr}Info */
#define SLIM_xxMLINFO_FLAG_HTML			0x00000008

typedef TToken *(*xxMLInfo_GetItemTokenProc)(TxxMLInfo *in_info, TxxMLItem *in_item, slim_split_ss *out_name);
typedef slim_bool (*xxMLInfo_LockItemSSProc)(TxxMLInfo *in_info, TxxMLItem *in_item, slim_split_ss *out_name);
typedef void (*xxMLInfo_UnlockItemSSProc)(TxxMLInfo *in_info, TxxMLItem *in_item);
typedef slim_int (*xxMLInfo_CheckSpecialAttrProc)(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item, TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item, slim_int *out_ex_flag);
typedef slim_int (*xxMLInfo_AttrValInfoProc)(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item, TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item, slim_char *in_attr_val, slim_int in_attr_val_len);

struct TxxMLInfo_ {
	slim_int fxxMLID;
	slim_int fFlag;
	xxMLInfo_GetItemTokenProc fGetElementInfoProc;
	xxMLInfo_LockItemSSProc fLockElementProc;
	xxMLInfo_UnlockItemSSProc fUnlockElementProc;
	xxMLInfo_GetItemTokenProc fGetAttrInfoProc;
	xxMLInfo_LockItemSSProc fLockAttrProc;
	xxMLInfo_UnlockItemSSProc fUnlockAttrProc;
	xxMLInfo_CheckSpecialAttrProc fCheckSpecialAttrProc;
	xxMLInfo_AttrValInfoProc fAttrValInfoProc;
	TxxMLSchema *fDefaultSchema;
};

/* xxMLSchema */

typedef TxxMLElementInfo *(*xxMLSchema_FindElementByXProc)(slim_char *in_s, slim_int in_len_or_id);
typedef TxxMLAttrInfo *(*xxMLSchema_FindAttributeByXProc)(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_attr_s, slim_int in_attr_len_or_id);
typedef slim_int (*xxMLSchema_FindAttribute2ByXProc)(TxxMLSchema *self, slim_char *in_elem_uri_s, slim_int in_elem_uri_len, slim_char *in_elem_s, slim_int in_elem_len_or_id,
	TxxMLSchema *in_attr_schema_info, slim_char *in_attr_uri_s, slim_int in_attr_uri_len, slim_char *in_attr_s, slim_int in_attr_len_or_id,
	TxxMLSchema **out_schema_info, TxxMLAttrInfo **out_attr_info);
typedef slim_bool (*xxMLSchema_IsKnownXProc)(slim_char *in_s, slim_int in_len);

struct TxxMLSchema_ {
	slim_int fSchemaID;
	slim_int fxxMLID;
	xxMLSchema_FindElementByXProc fFindElementByX;
	xxMLSchema_FindAttributeByXProc fFindAttrByX;
	xxMLSchema_FindAttribute2ByXProc fFindAttr2ByX;
	xxMLSchema_IsKnownXProc fIsKnownNameSpaceProc;
	xxMLSchema_IsKnownXProc fIsKnownPublicIDProc;
};

/* TxxMLSchemaStore */

struct TxxMLSchemaStore_ {
	TxxMLInfo fAnonInfo;	/* must be first item for the reference to SchemaStore from AnonInfo */
	TxxMLInfo fUnknownInfo;
	TxxMLInfo fInfo[SLIM_xxMLINFO_MAX_ITEMS];
	TxxMLSchema fUnknownSchema;
	slim_int fSchemaLength;
	TxxMLSchema fSchema[SLIM_xxMLSCHEMA_MAX_ITEMS];
};

SLIM_END_C_LINKAGE
#endif
