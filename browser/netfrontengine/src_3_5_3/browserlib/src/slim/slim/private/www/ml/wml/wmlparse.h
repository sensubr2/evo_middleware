/*
	wmlparser.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_WML_PARSER_H_PRIVATE
#define SLIM_WWW_WML_PARSER_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/* WMLSchema */

/*
 * WMLTokenResolver
 */


/*
 * WMLParser
 */

/* parse context flag */
#define SLIM_WMLPARSER_CTXFLAG_IN_WML		0x00000001
#define SLIM_WMLPARSER_CTXFLAG_IN_HEAD		0x00000002
#define SLIM_WMLPARSER_CTXFLAG_IN_TEMPLATE	0x00000004
#define SLIM_WMLPARSER_CTXFLAG_IN_CARD		0x00000008
#define SLIM_WMLPARSER_CTXFLAG_IN_P			0x00000010
#define SLIM_WMLPARSER_CTXFLAG_IN_PRE			0x00000020
#define SLIM_WMLPARSER_CTXFLAG_IN_A 			0x00000040
#define SLIM_WMLPARSER_CTXFLAG_IN_NAVELEM	0x00000080
#define SLIM_WMLPARSER_CTXFLAG_IN_TASK		0x00000100
#define SLIM_WMLPARSER_CTXFLAG_TIMER_EXIST	0x00000200
#define SLIM_WMLPARSER_CTXFLAG_IS_REFERENCE	0x00000400
#define SLIM_WMLPARSER_CTXFLAG_IN_TABLE		0x00000800
#define SLIM_WMLPARSER_CTXFLAG_IN_TR			0x00001000
#define SLIM_WMLPARSER_CTXFLAG_IN_TD			0x00002000
#define SLIM_WMLPARSER_CTXFLAG_IN_SELECT		0x00004000
#define SLIM_WMLPARSER_CTXFLAG_IN_OPTGROUP	0x00008000
#define SLIM_WMLPARSER_CTXFLAG_IN_OPTION		0x00010000

#define SLIM_WMLPARSER_CTXFLAG_INCARDMASK \
(\
	SLIM_WMLPARSER_CTXFLAG_IN_CARD\
	| SLIM_WMLPARSER_CTXFLAG_IN_P\
	| SLIM_WMLPARSER_CTXFLAG_IN_PRE\
	| SLIM_WMLPARSER_CTXFLAG_IN_A\
	| SLIM_WMLPARSER_CTXFLAG_IN_NAVELEM\
	| SLIM_WMLPARSER_CTXFLAG_IN_TASK\
	| SLIM_WMLPARSER_CTXFLAG_IN_TABLE\
	| SLIM_WMLPARSER_CTXFLAG_IN_TR\
	| SLIM_WMLPARSER_CTXFLAG_IN_TD\
	| SLIM_WMLPARSER_CTXFLAG_IN_SELECT\
	| SLIM_WMLPARSER_CTXFLAG_IN_OPTGROUP\
	| SLIM_WMLPARSER_CTXFLAG_IN_OPTION\
)

#define SLIM_WMLPARSER_CTXFLAG_INWMLMASK \
(\
	SLIM_WMLPARSER_CTXFLAG_IN_WML\
	|SLIM_WMLPARSER_CTXFLAG_IN_HEAD\
	|SLIM_WMLPARSER_CTXFLAG_IN_TEMPLATE\
	|SLIM_WMLPARSER_CTXFLAG_INCARDMASK\
)

#define TWMLParser_Ctx_SetFlag(self, flag) ((self)->fContext.fFlag |= (flag))
#define TWMLParser_Ctx_CheckFlag(self, flag) ((self)->fContext.fFlag & (flag))
#define TWMLParser_Ctx_ClearFlag(self, flag) ((self)->fContext.fFlag &= ~(flag))

#define TWMLParser_Ctx_InWML(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_WML)
#define TWMLParser_Ctx_InHEAD(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_HEAD)
#define TWMLParser_Ctx_InTEMPLATE(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_TEMPLATE)
#define TWMLParser_Ctx_InCARD(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_CARD)
#define TWMLParser_Ctx_InP(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_P)
#define TWMLParser_Ctx_InPRE(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_PRE)
#define TWMLParser_Ctx_InA(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_A)
#define TWMLParser_Ctx_InNAVELEM(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_NAVELEM)
#define TWMLParser_Ctx_InTASK(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_TASK)
#define TWMLParser_Ctx_InTABLE(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_TABLE)
#define TWMLParser_Ctx_InTR(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_TR)
#define TWMLParser_Ctx_InTD(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_TD)
#define TWMLParser_Ctx_InSELECT(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_SELECT)
#define TWMLParser_Ctx_InOPTGROUP(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_OPTGROUP)
#define TWMLParser_Ctx_InOPTION(self) ((self)->fContext.fFlag & SLIM_WMLPARSER_CTXFLAG_IN_OPTION)

#define TWMLParser_Class(self) ((TWMLParserClass *)(self)->fBase.fClass)
#define TWMLParser_PageOutline(self) ((self)->fBase.fPageOutline)
#define TWMLParser_DoesIgnoreUnknowns(self) (TWMLParser_Class((self))->fFlag & SLIM_WMLPARSERCLS_FLAG_IGNORE_UNKNOWNS)
#define TWMLParser_DoesOmitValidation(self) (TWMLParser_Class((self))->fFlag & SLIM_WMLPARSERCLS_FLAG_OMIT_VALIDATE)
#define TWMLParser_DoesIgnoreGrammarError(self) (TWMLParser_Class((self))->fFlag & SLIM_WMLPARSERCLS_FLAG_IGNORE_GRAMMARERROR)
#define TWMLParser_DoesPermitInvalidReference(self) (TWMLParser_Class((self))->fFlag & SLIM_WMLPARSERCLS_FLAG_PERMIT_INVALIDREFS)

#define TWMLParser_FindAncestor(self, tk, oinfo) TWMLParser_FindAncestorX((self), (slim_opaque)(tk), (oinfo), SLIM_FLAG_NONE)

/* parser flags */
#define SLIM_WML_PARSER_FLAG_DONE		0x00000001
#define SLIM_WML_PARSER_FLAG_NOTIFYRESTART	0x00000002
#define SLIM_WML_PARSER_FLAG_STOPREADABLE	0x00000004
#define SLIM_WML_PARSER_FLAG_CHSETREADY		0x00000008
#define SLIM_WML_PARSER_FLAG_NOTIFYCHSET		0x00000010
#define SLIM_WML_PARSER_FLAG_DETERMINEDCHSET	0x00000020
#define SLIM_WML_PARSER_FLAG_ERROR_SYNTAX	0x00000040
#define SLIM_WML_PARSER_FLAG_ERROR_NOMEM	0x00000080
#define SLIM_WML_PARSER_FLAG_ERROR_PARSER	0x00000100

#define SLIM_WML_PARSER_FLAG_ERRORMASK \
(\
	SLIM_WML_PARSER_FLAG_ERROR_SYNTAX\
	| SLIM_WML_PARSER_FLAG_ERROR_NOMEM\
	| SLIM_WML_PARSER_FLAG_ERROR_PARSER\
)

#define TWMLParser_ErrorCallback(self, cmd) ((self)->fErrorCallback ? (self)->fErrorCallback((self)->fErrorCallbackArg, (self), (slim_opaque)(cmd)) : (void)0)
#define TWMLParser_SetErrorCallback(self, proc, arg) ((self)->fErrorCallback = (proc), (self)->fErrorCallbackArg = (arg))

#define TWMLParser_RestartCallback(self, cmd) ((self)->fRestartCallback ? (self)->fRestartCallback((self)->fRestartCallbackArg, (self), (slim_opaque)(cmd)) : (void)0)
#define TWMLParser_SetRestartCallback(self, proc, arg) ((self)->fRestartCallback = (proc), (self)->fRestartCallbackArg = (arg))

#define TWMLParser_FindElementInfoBySS(self,s,len) ((TWMLElementInfo *)TContentParser_FindElementInfoBySS(&(self)->fBase,slim_nil,(s),(len)))
#define TWMLParser_FindElementInfoByID(self,id) ((TWMLElementInfo *)TContentParser_FindElementInfoByID(&(self)->fBase,slim_nil,(id)))
#define TWMLParser_FindAttrInfoBySSSS(self,es,eli,as,ali) ((TWMLAttrInfo *)TContentParser_FindAttrInfoBySSSS(&(self)->fBase,slim_nil,(es),(eli),(as),(ali)))
#define TWMLParser_FindAttrInfoBySSID(self,es,eli,ali) ((TWMLAttrInfo *)TContentParser_FindAttrInfoBySSID(&(self)->fBase,slim_nil,(es),(eli),(ali)))
#define TWMLParser_FindAttrInfoByIDSS(self,eli,as,ali) ((TWMLAttrInfo *)TContentParser_FindAttrInfoByIDSS(&(self)->fBase,slim_nil,(eli),(as),(ali)))
#define TWMLParser_FindAttrInfoByIDID(self,eli,ali) ((TWMLAttrInfo *)TContentParser_FindAttrInfoByIDID(&(self)->fBase,slim_nil,(eli),(ali)))



/* Ugh! deprecated */
#define TWMLParser_FindAttribute(self, item, id, off, len) TPageOutline_FindWMLAttributeByTKID(TWMLParser_PageOutline((self)), ((TOutlineItem_Element *)(item))->fAttrPix, (id), (off), (len))
#define TWMLParser_FindAttribute2(self, pix, id, off, len) TPageOutline_FindWMLElementAttributeByTKID(TWMLParser_PageOutline((self)), (pix), (id), (off), (len))
#define TPageOutline_FindAncestorByTKID_WMLELEM(self, pix, ID, out) TPageOutline_FindAncestorWMLElementByTKID((self), (pix), (ID), (out))
#define TPageOutline_FindDescendantByTKID_WMLELEM(self, pix, ID, out) TPageOutline_FindDescendantWMLElementByTKID((self), (pix), (ID), (out))
#define TWMLParser_FindAncestorByTKID(self, pix, ID, out) TPageOutline_FindAncestorByTKID_WMLELEM(TWMLParser_PageOutline((self)), (pix), (ID), (out))
#define TWMLParser_FindDescendantByTKID(self, pix, ID, out) TPageOutline_FindDescendantByTKID_WMLELEM(TWMLParser_PageOutline((self)), (pix), (ID), (out))

#define TWMLParser_ChainChildFirst(self, ppix, pix) TPageOutline_ChainChildFirst(TWMLParser_PageOutline((self)), (ppix), (pix))
#define TWMLParser_ChainChildLast(self, ppix, pix) TPageOutline_ChainChildLast(TWMLParser_PageOutline((self)), (ppix), (pix))
#define TWMLParser_ChainChildBefore(self, ppix, bpix, pix) TPageOutline_ChainChildBefore(TWMLParser_PageOutline((self)), (ppix), (bpix), (pix))
#define TWMLParser_ChainChildAfter(self, ppix, bpix, pix) TPageOutline_ChainChildAfter(TWMLParser_PageOutline((self)), (ppix), (bpix), (pix))

#define TWMLParser_ParentItem(self, pix) TPageOutline_ParentItem(TWMLParser_PageOutline((self)), (pix))
#define TWMLParser_FirstChild(self, pix) TPageOutline_FirstChild(TWMLParser_PageOutline((self)), (pix))
#define TWMLParser_RemoveItem(self, pix) TPageOutline_RemoveItem(TWMLParser_PageOutline((self)), (pix))
#define TWMLParser_LockItem(self, pix) TPageOutline_LockItem(TWMLParser_PageOutline((self)), (pix))
#define TWMLParser_UnlockItem(self, pix) TPageOutline_UnlockItem(TWMLParser_PageOutline((self)), (pix))
#define TWMLParser_LocateItem(self, pix) TPageOutline_LocateItem(TWMLParser_PageOutline((self)), (pix))
#define TWMLParser_UnlocateItem(self, pix) TPageOutline_UnlocateItem(TWMLParser_PageOutline((self)), (pix))

SLIM_END_C_LINKAGE

#endif
