/*
	wmlinfo.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_WML_INFO_H_PRIVATE
#define SLIM_WWW_WML_INFO_H_PRIVATE

#include <slim/private/token/hten.h>
typedef THTMLEntityInfo TWMLEntityInfo;

#include <slim/private/token/htcl.h>
typedef THTMLColorInfo TWMLColorInfo;

SLIM_BEGIN_C_LINKAGE

/*
 * dummy 
 */

extern SLIM_ROM TWMLElementInfo cSlim_Token_WMLEL_tbody;
extern SLIM_ROM TWMLElementInfo cSlim_Token_WMLEL_caption;
extern SLIM_ROM TWMLElementInfo cSlim_Token_WMLEL_colgroup;
extern SLIM_ROM TWMLElementInfo cSlim_Token_WMLEL_CDSECT;
extern SLIM_ROM TWMLElementInfo cSlim_Token_WMLEL_radiosel;
extern SLIM_ROM TWMLElementInfo cSlim_Token_WMLEL_radioopt;
extern SLIM_ROM TWMLElementInfo cSlim_Token_WMLEL_text_node;
extern SLIM_ROM TWMLElementInfo cSlim_Token_WMLEL_UNKNOWN;

#define SLIM_TOKEN_WMLEL_tbody ((TWMLElementInfo *)&cSlim_Token_WMLEL_tbody)
#define SLIM_TOKEN_WMLEL_caption ((TWMLElementInfo *)&cSlim_Token_WMLEL_caption)
#define SLIM_TOKEN_WMLEL_colgroup ((TWMLElementInfo *)&cSlim_Token_WMLEL_colgroup)
#define SLIM_TOKEN_WMLEL_CDSECT ((TWMLElementInfo *)&cSlim_Token_WMLEL_CDSECT)
#define SLIM_TOKEN_WMLEL_radiosel ((TWMLElementInfo *)&cSlim_Token_WMLEL_radiosel)
#define SLIM_TOKEN_WMLEL_radioopt ((TWMLElementInfo *)&cSlim_Token_WMLEL_radioopt)
#define SLIM_TOKEN_WMLEL_text_node ((TWMLElementInfo *)&cSlim_Token_WMLEL_text_node)
#define SLIM_TOKEN_WMLEL_UNKNOWN ((TWMLElementInfo *)&cSlim_Token_WMLEL_UNKNOWN)

#define SLIM_TKID_WMLEL_UNKNOWN	SLIM_TKID_xxMLEL_UNKNOWN
enum {
	SLIM_TKID_WMLEL_DUMMY_START = SLIM_TOKEN_WMLEL_ENUMS,
	SLIM_TKID_WMLEL_tbody,
	SLIM_TKID_WMLEL_caption,
	SLIM_TKID_WMLEL_colgroup,
	SLIM_TKID_WMLEL_CDSECT,
	SLIM_TKID_WMLEL_radiosel,
	SLIM_TKID_WMLEL_radioopt,
	SLIM_TKID_WMLEL_text_node,
	SLIM_TKID_WMLEL_DUMMY_END
};

extern SLIM_ROM TWMLAttrInfo cSlim_Token_WMLAT_UNKNOWN;
#define SLIM_TOKEN_WMLAT_UNKNOWN ((TWMLAttrInfo *)&cSlim_Token_WMLAT_UNKNOWN)

#define SLIM_TKID_WMLAT_UNKNOWN	SLIM_TKID_xxMLAT_UNKNOWN
enum {
	SLIM_TKID_WMLAT_DUMMY_START = SLIM_TOKEN_WMLAT_ENUMS,
	SLIM_TKID_WMLAT_DUMMY_END
};
SLIM_END_C_LINKAGE	

#endif
