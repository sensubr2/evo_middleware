/*
	jslex.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSLEX_H
#define SLIM_JSLEX_H

SLIM_BEGIN_C_LINKAGE


/* */

struct TJSLexArray_ {
	TSpecRangedFastArray fBase;
	TJSToken fToken;
	slim_int fParsedItems;
	TJSThread fThread;
};
typedef struct TJSLexArray_ TJSLexArray;

struct TJSLex_ {
	TJSLexArray	*fLexArray;		/* The sequence of tokens. */
	slim_char	*fStr;
	slim_int	fLen;
	slim_int	fRawCharLen;
	slim_char	fChar[16];
	slim_int	fCharLen;
	slim_int	fLine;
	slim_int	fQuote;
	slim_int	fCharSet;
	TI18NCharLenInfo fCharLenInfo;
	TJSClass *fClass;
	slim_char *fScriptStr;
	slim_int fScriptLen;
	slim_char *fHead;
};
typedef struct TJSLex_ TJSLex;

#define TJSLexArray_InitializeX(self) (TSpecRangedFastArray_Initialize((&self->fBase),sizeof(TJSToken)))
#define TJSLexArray_FinalizeX(self) {TSpecRangedFastArray_Finalize(&(self)->fBase);}
#define TJSLexArray_MakeEmpty(self) {TSpecRangedFastArray_MakeEmpty(&(self)->fBase);}
#define TJSLexArray_IsEmpty(self) (TSpecRangedFastArray_IsEmpty(&(self)->fBase))
#define TJSLexArray_Length(self) (TSpecRangedFastArray_Length(&(self)->fBase))
#define TJSLexArray_StartIndex(self) (TSpecRangedFastArray_StartIndex(&(self)->fBase))
#define TJSLexArray_Append(self,item) ((self)->fToken = *(item), TSpecRangedFastArray_Append(&(self)->fBase,(item)))
#define TJSLexArray_AppendX(self,item) (TSpecRangedFastArray_Append(&(self)->fBase,(item)))
#define TJSLexArray_RemoveFirst(self) (TSpecRangedFastArray_RemoveFirst(&(self)->fBase))
#define TJSLexArray_GetItem(self,index,item) (TSpecRangedFastArray_GetItem(&(self)->fBase,(index),(item)))
#define TJSLexArray_SetItem(self,index,item) (TSpecRangedFastArray_SetItem(&(self)->fBase,(index),(item)))
#define TJSLexArray_LockItem(self,index) ((TJSToken*)TSpecRangedFastArray_LockItem(&(self)->fBase,(index)))
#define TJSLexArray_UnlockItem(self,index) (TSpecRangedFastArray_UnlockItem(&(self)->fBase,(index)))
#define TJSLexArray_LocateItem(self,index) ((TJSToken*)TSpecRangedFastArray_LocateItem(&(self)->fBase,(index)))
#define TJSLexArray_UnlocateItem(self,index) (TSpecRangedFastArray_UnlocateItem(&(self)->fBase,(index)))

#define TJSLexArray_BeginVisit(self,index,visit) (TSpecRangedFastArray_BeginVisit(&(self)->fBase,(index),(visit)))
#define TJSLexArray_EndVisit(self,visit) (TSpecRangedFastArray_EndVisit(&(self)->fBase,(visit)))
#define TJSLexArray_VisitAt(self,index,visit) ((TJSToken*)TSpecRangedFastArray_VisitAt((&(self)->fBase),(index),(visit)))

#define TJSLexArray_CheckError(self) (TJSThread_CheckError((self)->fThread))
#define TJSLexArray_Error(self) (TJSThread_CType((self)->fThread))
#define TJSLexArray_SetSyntaxError(self) (TJSThread_SetSyntaxError((self)->fThread))
#define TJSLexArray_SetMemoryError(self) (TJSThread_SetMemoryError((self)->fThread))

#define TJSLexArray_LastToken(self) (&(self)->fToken)

SLIM_END_C_LINKAGE

#endif
