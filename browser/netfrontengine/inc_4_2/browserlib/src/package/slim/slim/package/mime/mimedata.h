/*
	mimedata.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_MIME_MIMEDATA_H
#define SLIM_MIME_MIMEDATA_H

SLIM_BEGIN_C_LINKAGE

/* MIME tree */
typedef TTree TMIMETree;

/* MIME class */
typedef struct TMIMEDataClass_ {
  TMIMETree fTree;
} TMIMEDataClass;

typedef struct iTMIMEData_ iTMIMEData, **TMIMEData;

/* MIME Visitor */
typedef struct TMIMEIterator_ {
  TMIMETree *fMIMETree;
  slim_int  fState;
  slim_pix  fRoot; /* it's a dummy-item, not MIME-part. */
  slim_pix  fCurrentPart;
} TMIMEIterator;

enum {
    SLIM_MIMEVISITOR_REL_UNKNOWN = 0,
    SLIM_MIMEVISITOR_REL_CURRENT,
    SLIM_MIMEVISITOR_REL_PARENT,
    SLIM_MIMEVISITOR_REL_PREV,
    SLIM_MIMEVISITOR_REL_NEXT,
    SLIM_MIMEVISITOR_REL_FIRSTCHILD,
    SLIM_MIMEVISITOR_REL_LASTCHILD,

    SLIM_MIMEVISITOR_RELS
};

/* MIME opaque */
typedef struct TMIMEOpaque_ TMIMEOpaque, TMIMEParts, TMIMEHeaders, TMIMEParams;
struct TMIMEOpaque_ {
    TMIMETree   *fMIMETree;
    slim_pix    fRoot; /* dummy root of TMIMEData OR duumy root of MIME-Header Tree OR parent of the params */
};

/* MIME Fragment */
enum {
    SLIM_MIMEFRAG_REG_UNKNOWN = 0,
    SLIM_MIMEFRAG_REG_MAILHEADER, /* ugh!: 2003/03/07 */
    SLIM_MIMEFRAG_REG_MIMEHEADER,
    SLIM_MIMEFRAG_REG_MIMETYPE,
    SLIM_MIMEFRAG_REG_CODEC,
    SLIM_MIMEFRAG_REG_CHARSET,

    SLIM_MIMEFRAG_REGS
};

typedef union TMIMEFragmentData_ {
    slim_opaque     fOpaque;  /* for any data */
    slim_char       *fPtr;
#if 0 /* mime-export */
    THStream        fStream;
#endif
    TMIMEData       fReference; /* refers the content of TMIMEData */
    TMIMEData       fDigested; /* refers the digested contents of TMIMEData */
    TMIMEData       fObject;
    slim_vhandle    fVHandle; /* vhandle */
    TString         fString;
    struct {
        slim_short fRegion;
        slim_short fIdx;
    } fSpecID;
} TMIMEFragmentData;

typedef struct TMIMEFragment_ {
  slim_int          fFlag; /* contains Type, RefSwitch, and Length */
  slim_int          fOffset;
  TMIMEFragmentData fData;
} TMIMEFragment;

/* MIME Header : an element in MIMETree */
typedef struct TMIMEHeader_ {
  TMIMEFragment fName;
  TMIMEFragment fValue;
  slim_int      fCharset; /* charset of value */
} TMIMEHeader, TMIMEHeaderParam;

#define TMIMEParts_Length(self) TMIMEOpaque_Length((self))
SLIM_API slim_int TMIMEParts_GetMIMEParts(TMIMEParts *self, slim_int in_idx, TMIMEParts *out_parts);
slim_int TMIMEParts_TotalMIMEParts(TMIMEParts *self);
SLIM_API slim_int TMIMEParts_GetMIMEHeaders(TMIMEParts *self, slim_int in_idx, TMIMEHeaders *out_headers);
void* TMIMEParts_RefBody(TMIMEParts *self, slim_int in_idx, slim_bool in_lock, slim_int *out_len, slim_int *out_charset, slim_int *out_codec);
void TMIMEParts_UnrefBody(TMIMEParts *self, slim_int in_idx, slim_bool in_lock);
#define TMIMEParts_LocateBody(self,idx,out_len,out_charset,out_codec) TMIMEParts_RefBody((self),(idx),slim_false,(out_len),(out_charset),(out_codec))
#define TMIMEParts_UnlocateBody(self,idx) TMIMEParts_UnrefBody((self),(idx),slim_false)
#define TMIMEParts_LockBody(self,idx,out_len,out_charset,out_codec) TMIMEParts_RefBody((self),(idx),slim_true,(out_len),(out_charset),(out_codec))
#define TMIMEParts_UnlockBody(self,idx) TMIMEParts_UnrefBody((self),(idx),slim_true)

#define TMIMEHeaders_Length(self) TMIMEOpaque_Length((self))
SLIM_API void *TMIMEHeaders_RefSrc(TMIMEHeaders *self, slim_int in_idx, slim_int in_src, slim_bool in_lock, slim_int *out_len, slim_int *out_charset);
SLIM_API void TMIMEHeaders_UnrefSrc(TMIMEHeaders *self, slim_int in_idx, slim_int in_src, slim_bool in_lock);
slim_bool TMIMEHeaders_SrcID(TMIMEHeaders *self, slim_int in_idx, slim_int in_src, slim_short *out_reg, slim_short *out_idx);
SLIM_API slim_int TMIMEHeaders_GetMIMEParams(TMIMEHeaders *self, slim_int in_idx, TMIMEParams *out_params);
#define TMIMEHeaders_FindHeaderIdxWithCase(self, in_src, in_str, in_len, in_case) TMIMEHeaders_FindHeaderIdxWithCaseNth((self),(in_src),(in_str),(in_len),(in_case),0)
#define TMIMEHeaders_FindHeaderIdxBySpecID(self, in_src, in_reg, in_id) TMIMEHeaders_FindHeaderIdxBySpecIDNth((self),(in_src),(in_reg),(in_id),0)
SLIM_API slim_int TMIMEHeaders_FindHeaderIdxWithCaseNth(TMIMEHeaders *self, slim_int in_src, slim_char *in_str, slim_int in_len, slim_bool in_case, slim_int in_nth);
slim_int TMIMEHeaders_FindHeaderIdxBySpecIDNth(TMIMEHeaders *self, slim_int in_src, slim_short in_reg, slim_short in_id, slim_int in_nth); /* implicit case-distinguished search */
#define TMIMEHeaders_LocateName(self,idx,out_len) TMIMEHeaders_RefSrc((self),(idx),SLIM_MIMEHEADER_SRC_NAME,slim_false,(out_len),slim_nil)
#define TMIMEHeaders_UnlocateName(self,idx) TMIMEHeaders_UnrefSrc((self),(idx),SLIM_MIMEHEADER_SRC_NAME,slim_false)
#define TMIMEHeaders_LockName(self,idx,out_len) TMIMEHeaders_RefSrc((self),(idx),SLIM_MIMEHEADER_SRC_NAME,slim_true,(out_len),slim_nil)
#define TMIMEHeaders_UnlockName(self,idx) TMIMEHeaders_UnrefSrc((self),(idx),SLIM_MIMEHEADER_SRC_NAME,slim_true)
#define TMIMEHeaders_LocateValue(self,idx,out_len,out_charset) TMIMEHeaders_RefSrc((self),(idx),SLIM_MIMEHEADER_SRC_VALUE,slim_false,(out_len),(out_charset))
#define TMIMEHeaders_UnlocateValue(self,idx) TMIMEHeaders_UnrefSrc((self),(idx),SLIM_MIMEHEADER_SRC_VALUE,slim_false)
#define TMIMEHeaders_LockValue(self,idx,out_len,out_charset) TMIMEHeaders_RefSrc((self),(idx),SLIM_MIMEHEADER_SRC_VALUE,slim_true,(out_len),(out_charset))
#define TMIMEHeaders_UnlockValue(self,idx) TMIMEHeaders_UnrefSrc((self),(idx),SLIM_MIMEHEADER_SRC_VALUE,slim_true)
#define TMIMEHeaders_NameID(self,idx,out_idx) TMIMEHeaders_SrcID((self),(idx),SLIM_MIMEHEADER_SRC_NAME,slim_nil,(out_idx))
#define TMIMEHeaders_ValueID(self,idx,out_reg,out_idx) TMIMEHeaders_SrcID((self),(idx),SLIM_MIMEHEADER_SRC_VALUE,(out_reg),(out_idx))
#define TMIMEHeaders_FindHeaderName(self,in_name,in_len) TMIMEHeaders_FindHeaderIdxWithCase((self),SLIM_MIMEHEADER_SRC_NAME,(in_name),(in_len),slim_false)
#define TMIMEHeaders_FindHeaderByValue(self,in_val,in_len) TMIMEHeaders_FindHeaderIdxWithCase((self),SLIM_MIMEHEADER_SRC_VALUE,(in_val),(in_len),slim_true)
#define TMIMEHeaders_FindHeaderNameID(self,in_id) TMIMEHeaders_FindHeaderIdxBySpecID((self),SLIM_MIMEHEADER_SRC_NAME,SLIM_MIMEFRAG_REG_MIMEHEADER,(in_id))
#define TMIMEHeaders_FindHeaderValueID(self,in_reg,in_id) TMIMEHeaders_FindHeaderIdxBySpecID((self),SLIM_MIMEHEADER_SRC_VALUE,(in_reg),(in_id))
#define TMIMEHeaders_FindHeaderNameNth(self,in_name,in_len,in_nth) TMIMEHeaders_FindHeaderIdxWithCaseNth((self),SLIM_MIMEHEADER_SRC_NAME,(in_name),(in_len),slim_false,(in_nth))
#define TMIMEHeaders_FindHeaderByValueNth(self,in_val,in_len,in_nth) TMIMEHeaders_FindHeaderIdxWithCaseNth((self),SLIM_MIMEHEADER_SRC_VALUE,(in_val),(in_len),slim_true,(in_nth))
#define TMIMEHeaders_FindHeaderNameIDNth(self,in_id,in_nth) TMIMEHeaders_FindHeaderIdxBySpecIDNth((self),SLIM_MIMEHEADER_SRC_NAME,SLIM_MIMEFRAG_REG_MIMEHEADER,(in_id),(in_nth))
#define TMIMEHeaders_FindHeaderValueIDNth(self,in_reg,in_id,in_nth) TMIMEHeaders_FindHeaderIdxBySpecIDNth((self),SLIM_MIMEHEADER_SRC_VALUE,(in_reg),(in_id),(in_nth))
/* they do nothing now */
#define TMIMEHeaders_StartRead(self) (slim_true)
#define TMIMEHeaders_EndRead(self)

/* Alias for TMIMEParams */
#define TMIMEParams_Length(self) TMIMEOpaque_Length((self))
#define TMIMEParams_MIMETree(self) TMIMEOpaque_MIMETree((self))

#define TMIMEParams_LocateName(self,idx,out_len) TMIMEHeaders_RefSrc((self),(idx),SLIM_MIMEHEADER_SRC_NAME,slim_false,(out_len),slim_nil)
#define TMIMEParams_UnlocateName(self,idx) TMIMEHeaders_UnrefSrc((self),(idx),SLIM_MIMEHEADER_SRC_NAME,slim_false)
#define TMIMEParams_LockName(self,idx,out_len) TMIMEHeaders_RefSrc((self),(idx),SLIM_MIMEHEADER_SRC_NAME,slim_true,(out_len),slim_nil)
#define TMIMEParams_UnlockName(self,idx) TMIMEHeaders_UnrefSrc((self),(idx),SLIM_MIMEHEADER_SRC_NAME,slim_true)
#define TMIMEParams_LocateValue(self,idx,out_len,out_charset) TMIMEHeaders_RefSrc((self),(idx),SLIM_MIMEHEADER_SRC_VALUE,slim_false,(out_len),(out_charset))
#define TMIMEParams_UnlocateValue(self,idx) TMIMEHeaders_UnrefSrc((self),(idx),SLIM_MIMEHEADER_SRC_VALUE,slim_false)
#define TMIMEParams_LockValue(self,idx,out_len,out_charset) TMIMEHeaders_RefSrc((self),(idx),SLIM_MIMEHEADER_SRC_VALUE,slim_true,(out_len),(out_charset))
#define TMIMEParams_UnlockValue(self,idx) TMIMEHeaders_UnrefSrc((self),(idx),SLIM_MIMEHEADER_SRC_VALUE,slim_true)
#define TMIMEParams_NameID(self,idx) TMIMEHeaders_SrcID((self),(idx),SLIM_MIMEHEADER_SRC_NAME)
#define TMIMEParams_ValueID(self,idx,out_reg,out_idx) TMIMEHeaders_SrcID((self),(idx),SLIM_MIMEHEADER_SRC_VALUE,(out_reg),(out_idx))
#define TMIMEParams_FindParamName(self,in_name,in_len) TMIMEHeaders_FindHeaderName((self),(in_name),(in_len))
#define TMIMEParams_FindParamByValue(self,in_val,in_len) TMIMEHeaders_FindHeaderByValue((self),(in_val),(in_len))
#define TMIMEParams_FindParamNameID(self,in_id) TMIMEHeaders_FindHeaderNameID((self),(in_id))
#define TMIMEParams_FindParamValueID(self,in_reg,in_id) TMIMEHeaders_FindHeaderNameID((self),(in_reg),(in_id))
#define TMIMEParams_StartRead(self) (slim_true)
#define TMIMEParams_EndRead(self)

SLIM_API void* TMIMETree_RefBodyByPart(TMIMETree *self, slim_pix in_part, slim_bool in_lock, slim_int *out_len, slim_int *out_charset, slim_int *out_codec);
SLIM_API void  TMIMETree_UnrefBodyByPart(TMIMETree *self, slim_pix in_part, slim_bool in_lock);

SLIM_API slim_bool MIMEData_Initialize(TMIMEDataClass *classe);
SLIM_API void MIMEData_Finalize(TMIMEDataClass *classe);

SLIM_API TMIMEData MIMEData_New(TMIMEDataClass *classe);
SLIM_API void TMIMEData_Delete(TMIMEData self);
SLIM_API slim_int TMIMEData_GetMIMEParts(TMIMEData self, TMIMEParts *out_parts);

enum {
  SLIM_MIMEHEADER_SRC_NAME = 0,
  SLIM_MIMEHEADER_SRC_VALUE = 1
};

/* visitor */
SLIM_API slim_bool TMIMEIterator_Initialize(TMIMEIterator *self, TMIMEData in_mime);
SLIM_API void TMIMEIterator_Finalize(TMIMEIterator *self);

/* getter */
#define TMIMEIterator_MIMETree(self) (((TMIMEIterator*)(self))->fMIMETree)
#define TMIMEIterator_State(self) (((TMIMEIterator*)(self))->fState)
#define TMIMEIterator_Root(self) (((TMIMEIterator*)(self))->fRoot)
#define TMIMEIterator_CurrentPart(self) (((TMIMEIterator*)(self))->fCurrentPart)
/* settet */
#define TMIMEIterator_SetMIMETree(self,tree) (((TMIMEIterator*)(self))->fMIMETree=(tree))
#define TMIMEIterator_SetState(self,state) (((TMIMEIterator*)(self))->fState=(state))
#define TMIMEIterator_SetRoot(self,root) (((TMIMEIterator*)(self))->fRoot=(root))
#define TMIMEIterator_SetCurrentPart(self,part) (((TMIMEIterator*)(self))->fCurrentPart=(part))

slim_pix TMIMEIterator_RelPart(TMIMEIterator *self, slim_int in_rel);
#define TMIMEIterator_Parent(self) TMIMEIterator_RelPart((self),SLIM_MIMEVISITOR_REL_PARENT)
#define TMIMEIterator_Prev(self) TMIMEIterator_RelPart((self),SLIM_MIMEVISITOR_REL_PREV)
#define TMIMEIterator_Next(self) TMIMEIterator_RelPart((self),SLIM_MIMEVISITOR_REL_NEXT)
#define TMIMEIterator_FirstChild(self) TMIMEIterator_RelPart((self),SLIM_MIMEVISITOR_REL_FIRSTCHILD)
#define TMIMEIterator_LastChild(self) TMIMEIterator_RelPart((self),SLIM_MIMEVISITOR_REL_LASTCHILD)
SLIM_API slim_bool TMIMEIterator_Visit(TMIMEIterator *self, slim_int in_rel);
#define TMIMEIterator_VisitParent(self) TMIMEIterator_Visit((self),SLIM_MIMEVISITOR_REL_PARENT)
#define TMIMEIterator_VisitPrev(self) TMIMEIterator_Visit((self),SLIM_MIMEVISITOR_REL_PREV)
#define TMIMEIterator_VisitNext(self) TMIMEIterator_Visit((self),SLIM_MIMEVISITOR_REL_NEXT)
#define TMIMEIterator_VisitFirstChild(self) TMIMEIterator_Visit((self),SLIM_MIMEVISITOR_REL_FIRSTCHILD)
#define TMIMEIterator_VisitLastChild(self) TMIMEIterator_Visit((self),SLIM_MIMEVISITOR_REL_LASTCHILD)
#define TMIMEIterator_VisitTo(self,pix) TMIMEIterator_SetCurrentPart((self),(pix))

#define TMIMEIterator_FirstHeader(self) TMIMETree_FirstHeaderByPart(TMIMEIterator_MIMETree((self)),TMIMEIterator_CurrentPart((self)))
#define TMIMEIterator_NextHeader(self,in_header) TMIMETree_Next(TMIMEIterator_MIMETree((self)),(in_header))
#define TMIMEIterator_LocateHeader(self,in_header) TMIMETree_LocateHeader(TMIMEIterator_MIMETree((self)),(in_header))
#define TMIMEIterator_UnlocateHeader(self,in_header) TMIMETree_UnlocateHeader(TMIMEIterator_MIMETree((self)),(in_header))
#define TMIMEIterator_LockHeader(self,in_header) TMIMETree_LockHeader(TMIMEIterator_MIMETree((self)),(in_header))
#define TMIMEIterator_UnlockHeader(self,in_header) TMIMETree_UnlockHeader(TMIMEIterator_MIMETree((self)),(in_header))
#define TMIMEIterator_FirstParam(self,in_header) TMIMETree_FirstChild(TMIMEIterator_MIMETree((self)),(in_header))
#define TMIMEIterator_NextParam(self,in_attr) TMIMETree_Next(TMIMEIterator_MIMETree((self)),(in_attr))
#define TMIMEIterator_LocateParam(self,in_attr) TMIMEIterator_LocateHeader((self),(in_attr))
#define TMIMEIterator_UnlocateParam(self,in_attr) TMIMEIterator_UnlocateHeader((self),(in_attr))
#define TMIMEIterator_LockParam(self,in_attr) TMIMEIterator_LockHeader((self),(in_attr))
#define TMIMEIterator_UnlockParam(self,in_attr) TMIMEIterator_UnlockHeader((self),(in_attr))

#define TMIMEIterator_LocateBody(self,out_len,out_charset,out_codec) TMIMETree_RefBodyByPart(TMIMEIterator_MIMETree((self)),TMIMEIterator_CurrentPart((self)),slim_false,(out_len),(out_charset),(out_codec))
#define TMIMEIterator_UnlocateBody(self) TMIMETree_UnrefBodyByPart(TMIMEIterator_MIMETree((self)),TMIMEIterator_CurrentPart((self)),slim_false)
#define TMIMEIterator_LockBody(self,out_len,out_charset,out_codec) TMIMETree_RefBodyByPart(TMIMEIterator_MIMETree((self)),TMIMEIterator_CurrentPart((self)),slim_true,(out_len),(out_charset),(out_codec))
#define TMIMEIterator_UnlockBody(self) TMIMETree_UnrefBodyByPart(TMIMEIterator_MIMETree((self)),TMIMEIterator_CurrentPart((self)),slim_true)

SLIM_API slim_int TMIMEIterator_GetMIMEHeaders(TMIMEIterator *self, TMIMEHeaders *out_headers);

SLIM_END_C_LINKAGE

#endif /* SLIM_MIME_MIMEDATA_H */
