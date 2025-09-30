/*
	mimedata.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_MIME_MIMEDATA_H_PRIVATE
#define SLIM_MIME_MIMEDATA_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/* MIMETree */

/* macro */
#define TMIMETree_Initialize(self) TTree_Initialize((self))
#define TMIMETree_Finalize(self) TTree_Finalize((self))
#define TMIMETree_NewItem(self,in_size) TTree_NewItem((self),(in_size))
#define TMIMETree_ZeroNewItem(self,in_size) TTree_ZeroNewItem((self),(in_size))
#define TMIMETree_LocateItem(self,in_pix) TTree_LocateItem((self),(in_pix))
#define TMIMETree_UnlocateItem(self,in_pix) TTree_UnlocateItem((self),(in_pix))
#define TMIMETree_LockItem(self,in_pix) TTree_LockItem((self),(in_pix))
#define TMIMETree_UnlockItem(self,in_pix) TTree_UnlockItem((self),(in_pix))
#define TMIMETree_ChainChildFirst(self,in_parent,in_pix) TTree_ChainChildFirst((self),(in_parent),(in_pix))
#define TMIMETree_ChainChildLast(self,in_parent,in_pix) TTree_ChainChildLast((self),(in_parent),(in_pix))
#define TMIMETree_ChainChildAfter(self,in_parent,in_before,in_pix) TTree_ChainChildAfter((self),(in_parent),(in_before),(in_pix))
#define TMIMETree_Unchain(self,in_pix) TTree_Unchain((self),(in_pix))
#define TMIMETree_Remove(self,in_pix) TTree_Remove((self),(in_pix))
#define TMIMETree_Parent(self,in_pix) TTree_Parent((self),(in_pix))
#define TMIMETree_FirstChild(self,in_pix) TTree_FirstChild((self),(in_pix))
#define TMIMETree_Prev(self,in_pix) TTree_Prev((self),(in_pix))
#define TMIMETree_Next(self,in_pix) TTree_Next((self),(in_pix))
#define TMIMETree_LastChild(self,in_pix) TTree_LastChild((self),(in_pix))

slim_pix TMIMETree_NewPart(TMIMETree *self);
void TMIMETree_SetBodyToPart(TMIMETree *self, slim_pix in_part, slim_pix in_body);

#define TMIMETree_NewHeader(self) TMIMETree_ZeroNewItem((self),sizeof(TMIMEHeader))
#define TMIMETree_NextHeader(self,in_header) TMIMETree_Next((self),(in_header))
void TMIMETree_AddHeaderToPart(TMIMETree *self, slim_pix in_part, slim_pix in_header);
#define TMIMETree_NewParam(self) TMIMETree_NewHeader((self))
#define TMIMETree_AddParamToHeader(self,in_header,in_param) TMIMETree_ChainChildLast((self),(in_header),(in_param))

#define TMIMETree_LockHeader(self,in_header) TMIMETree_LockItem((self),(in_header))
#define TMIMETree_UnlockHeader(self, in_header) TMIMETree_UnlockItem((self),(in_header))
#define TMIMETree_LocateHeader(self,in_header) TMIMETree_LocateItem((self),(in_header))
#define TMIMETree_UnlocateHeader(self, in_header) TMIMETree_UnlocateItem((self),(in_header))

slim_pix TMIMETree_NewBody(TMIMETree *self);
#define TMIMETree_LockBody(self,in_body) TMIMETree_LockItem((self),(in_body))
#define TMIMETree_UnlockBody(self,in_body) TMIMETree_UnlockItem((self),(in_body))
#define TMIMETree_LocateBody(self,in_body) TMIMETree_LocateItem((self),(in_body))
#define TMIMETree_UnlocateBody(self,in_body) TMIMETree_UnlocateItem((self),(in_body))

#define TMIMETree_LastParamByHeader(self,in_header) TMIMETree_LastChild((self),(in_header))

void* TMIMETree_RefHeaderByPix(TMIMETree *self, slim_pix in_header, slim_int in_src, slim_bool in_lock, slim_int *out_len, slim_int *out_charset);
void  TMIMETree_UnrefHeaderByPix(TMIMETree *self, slim_pix in_header, slim_int in_src, slim_bool in_lock);
TString TMIMETree_HeaderValueString(TMIMETree *self, slim_pix in_header);
#define TMIMETree_ParamValueString(self, in_param) TMIMETree_HeaderValueString((self),(in_param))

#define TMIMETree_LocateHeaderName(self,header,out_len) TMIMETree_RefHeaderByPix((self),(header),SLIM_MIMEHEADER_SRC_NAME,slim_false,(out_len),slim_nil)
#define TMIMETree_UnlocateHeaderName(self,header) TMIMETree_UnrefHeaderByPix((self),(header),SLIM_MIMEHEADER_SRC_NAME,slim_false)
#define TMIMETree_LockHeaderName(self,header,out_len) TMIMETree_RefHeaderByPix((self),(header),SLIM_MIMEHEADER_SRC_NAME,slim_true,(out_len),slim_nil)
#define TMIMETree_UnlockHeaderName(self,header) TMIMETree_UnrefHeaderByPix((self),(header),SLIM_MIMEHEADER_SRC_NAME,slim_true)
#define TMIMETree_LocateHeaderValue(self,header,out_len,out_charset) TMIMETree_RefHeaderByPix((self),(header),SLIM_MIMEHEADER_SRC_VALUE,slim_false,(out_len),(out_charset))
#define TMIMETree_UnlocateHeaderValue(self,header) TMIMETree_UnrefHeaderByPix((self),(header),SLIM_MIMEHEADER_SRC_VALUE,slim_false)
#define TMIMETree_LockHeaderValue(self,header,out_len,out_charset) TMIMETree_RefHeaderByPix((self),(header),SLIM_MIMEHEADER_SRC_VALUE,slim_true,(out_len),(out_charset))
#define TMIMETree_UnlockHeaderValue(self,header) TMIMETree_UnrefHeaderByPix((self),(header),SLIM_MIMEHEADER_SRC_VALUE,slim_true)

slim_pix TMIMETree_FindHeaderWithSpecID(TMIMETree *self, slim_pix in_parent, slim_short in_reg, slim_short in_id);

slim_pix TMIMETree_HeaderByPart(TMIMETree *self, slim_pix in_part, slim_char *in_name, slim_int in_len);
slim_pix TMIMETree_HeaderByPartID(TMIMETree *self, slim_pix in_part, slim_short in_reg, slim_short in_idx);
#define TMIMETree_ParamByHeader(self,in_header,in_name,in_len) TMIMETree_FindHeader((self),(in_header),(in_name),(in_len))
#define TMIMETree_ParamByHeaderID(self,in_header,in_reg,in_idx) TMIMETree_FindHeaderBySpecID((self),(in_header),(in_reg),(in_idx))
slim_pix TMIMETree_ParamByPartSS(TMIMETree *self, slim_pix in_part, slim_char *in_header, slim_int in_hlen, slim_char *in_param, slim_int in_plen);
slim_pix TMIMETree_ParamByPartIS(TMIMETree *self, slim_pix in_part, slim_short in_hreg, slim_short in_hidx, slim_char *in_param, slim_int in_plen);
slim_pix TMIMETree_ParamByPartII(TMIMETree *self, slim_pix in_part, slim_short in_hreg, slim_short in_hidx, slim_short in_preg, slim_short in_pidx);

slim_bool TMIMETree_SpecIDByHeader(TMIMETree *self, slim_pix in_header, slim_int in_src, slim_short *out_reg, slim_short *out_idx);
#define TMIMETree_NameIDByHeader(self,in_header,out_reg,out_idx) TMIMETree_SpecIDByHeader((self),(in_header),SLIM_MIMEHEADER_SRC_NAME,(out_reg),(out_idx))
#define TMIMETree_ValueIDByHeader(self,in_header,out_reg,out_idx) TMIMETree_SpecIDByHeader((self),(in_header),SLIM_MIMEHEADER_SRC_VALUE,(out_reg),(out_idx))
#define TMIMETree_NameIDByParam(self,in_param,out_reg,out_idx) TMIMETree_NameIDByHeader((self),(in_param),(out_reg),(out_idx))
#define TMIMETree_ValueIDByParam(self,in_param,out_reg,out_idx) TMIMETree_ValueIDByHeader((self),(in_param),(out_reg),(out_idx))
slim_short TMIMETree_ContentTypeByPart(TMIMETree *self, slim_pix in_part);
slim_short TMIMETree_CharsetByPart(TMIMETree *self, slim_pix in_part);
slim_short TMIMETree_TransferEncodingByPart(TMIMETree *self, slim_pix in_part);

void* TMIMETree_RefBoundaryByPart(TMIMETree *self, slim_pix in_part, slim_bool in_lock, slim_int *out_len);
void  TMIMETree_UnrefBoundaryByPart(TMIMETree *self, slim_pix in_part, slim_bool in_lock);
#define iTMIMEMaker_LockBoundary(fact,part,out_len) TMIMETree_RefBoundaryByPart(iTMIMEMaker_MIMETree((fact)),(part),slim_true,(out_len))
#define iTMIMEMaker_UnlockBoundary(fact,part) TMIMETree_UnrefBoundaryByPart(iTMIMEMaker_MIMETree((fact)),(part),slim_true)

slim_pix TMIMETree_FirstHeaderByPart(TMIMETree *self, slim_pix in_part);

slim_pix TMIMETree_BodyByPart(TMIMETree *self, slim_pix in_part);

slim_int TMIMETree_CountItem(TMIMETree *self, slim_pix in_pix, slim_bool in_rec);
slim_pix TMIMETree_NthX(TMIMETree *tree, slim_pix in_start, slim_int in_n, slim_pix (*TravProc)(TMIMETree*, slim_pix));
slim_pix TMIMETree_NthPix(TMIMETree *tree, slim_pix in_start, slim_int in_n);
slim_pix TMIMETree_RevNthPix(TMIMETree *tree, slim_pix in_start, slim_int in_n);
slim_pix TMIMETree_NthChild(TMIMETree *tree, slim_pix in_root, slim_int in_n);
slim_pix TMIMETree_RevNthChild(TMIMETree *tree, slim_pix in_root, slim_int in_n);


void TMIMETree_FinalizeParts(TMIMETree *self, slim_pix in_part);

/* MIME class */
#define MIMEData_MIMETree(classe) (TMIMETree*)(&(classe)->fTree)

/*void      MIMEData_Tidy(TMIMEDataClass *classe);*/

/* MIME Fragment */
#define TMIMEFragmentData_Tidy(self) slim_memset((self),0,sizeof(TMIMEFragmentData))

#define TMIMEFragmentData_Opaque(self) (slim_opaque)((self)->fOpaque)
#define TMIMEFragmentData_Ptr(self) ((self)->fPtr)
#define TMIMEFragmentData_Stream(self) (slim_handle)((self)->fStream)
#define TMIMEFragmentData_VHandle(self) (slim_vhandle)((self)->fVHandle)
#define TMIMEFragmentData_String(self) (TString)((self)->fString)
#define TMIMEFragmentData_SpecID(self,out_reg,out_idx) {SET_VAL((out_reg),(self)->fSpecID.fRegion); SET_VAL((out_idx),(self)->fSpecID.fIdx);}
#define TMIMEFragmentData_Object(self) (TMIMEData)((self)->fObject)

#define TMIMEFragmentData_IsEmpty(self) (slim_bool)((self)->fOpaque==slim_nil)

#define TMIMEFragmentData_SetSpecID(self,in_reg,in_idx) {(self)->fSpecID.fRegion=(slim_short)(in_reg); (self)->fSpecID.fIdx=(slim_short)(in_idx);}
#define TMIMEFragmentData_SetData(self,in_data) ((self)->fOpaque=(in_data))

#define TMIMEFragment_Tidy0(self) {slim_memset((self),0,sizeof(TMIMEFragment)); TMIMEFragment_Tidy((self));}
void TMIMEFragment_Tidy(TMIMEFragment *self);
void TMIMEFragment_Finalize(TMIMEFragment *self);
void* TMIMEFragment_Ref(TMIMEFragment *self, slim_int in_off, slim_int in_len, slim_bool in_lock, slim_int *out_len);
void TMIMEFragment_Unref(TMIMEFragment *self, slim_bool in_lock);
#define TMIMEFragment_Locate(self,out_len) TMIMEFragment_Ref((self),0,SLIM_INT_MAX,slim_false,(out_len))
#define TMIMEFragment_Unlocate(self) TMIMEFragment_Unref((self),slim_false)
#define TMIMEFragment_Lock(self,out_len) TMIMEFragment_Ref((self),0,SLIM_INT_MAX,slim_true,(out_len))
#define TMIMEFragment_Unlock(self) TMIMEFragment_Unref((self),slim_true)

#define TMIMEFragment_Data(self) (&(self)->fData)
#define TMIMEFragment_Opaque(self) TMIMEFragmentData_Opaque(TMIMEFragment_Data((self)))
#define TMIMEFragment_ID(self) TMIMEFragmentData_ID(TMIMEFragment_Data((self)))
#define TMIMEFragment_Ptr(self) TMIMEFragmentData_Ptr(TMIMEFragment_Data((self)))
#define TMIMEFragment_Handle(self) TMIMEFragmentData_Handle(TMIMEFragment_Data((self)))
#define TMIMEFragment_VHandle(self) TMIMEFragmentData_VHandle(TMIMEFragment_Data((self)))
#define TMIMEFragment_FS(self) TMIMEFragmentData_FS(TMIMEFragment_Data((self)))
#define TMIMEFragment_String(self) TMIMEFragmentData_String(TMIMEFragment_Data((self)))
#define TMIMEFragment_Time(self) TMIMEFragmentData_Time(TMIMEFragment_Data((self)))
#define TMIMEFragment_SpecID(self,out_reg,out_id) TMIMEFragmentData_SpecID(TMIMEFragment_Data((self)),(out_reg),(out_id))
#define TMIMEFragment_Object(self) TMIMEFragmentData_Object(TMIMEFragment_Data((self)))

#define TMIMEFragment_Offset(self) ((self)->fOffset)
#define TMIMEFragment_SetOffset(self,in_off) (((self)->fOffset)=(in_off))

#define TMIMEFragment_IsEmpty(self) (slim_bool)(TMIMEFragment_Type((self))==SLIM_MIMEFRAGMENT_TYPE_NONE && TMIMEFragmentData_IsEmpty(TMIMEFragment_Data((self)))

    /* for fFlag */
#define TMIMEFragment_Type(self) SLIM_UNPACKFLAG((self)->fFlag,SLIM_MIMEFRAGMENT_TYPEMASK,SLIM_MIMEFRAGMENT_TYPESHIFT)
#define TMIMEFragment_SetType(self,in_type,in_ref) { SLIM_PACKFLAG((self)->fFlag,(in_type),SLIM_MIMEFRAGMENT_TYPEMASK,SLIM_MIMEFRAGMENT_TYPESHIFT); \
    if (in_ref) (self)->fFlag|=SLIM_MIMEFRAGMENT_REF_ON; else (self)->fFlag&=~SLIM_MIMEFRAGMENT_REF_ON;}
#define TMIMEFragment_RefSwitch(self) ((self)->fFlag & SLIM_MIMEFRAGMENT_REFMASK)
#define TMIMEFragment_RefSwitchOff(self) ((self)->fFlag=(((self)->fFlag)&~SLIM_MIMEFRAGMENT_REFMASK))
#define TMIMEFragment_Length(self) SLIM_UNPACKFLAG((self)->fFlag,SLIM_MIMEFRAGMENT_LENGTHMASK,SLIM_MIMEFRAGMENT_LENGTHSHIFT)
#define TMIMEFragment_SetLength(self,in_len) SLIM_PACKFLAG((self)->fFlag,(in_len),SLIM_MIMEFRAGMENT_LENGTHMASK,SLIM_MIMEFRAGMENT_LENGTHSHIFT)
/* ugh!: XXXXXXX if some error occured, it may be offence XXXXXXX */
#define TMIMEFragment_EnlargeLength(self,in_size) ((self)->fFlag+=(in_size))

#define TMIMEFragment_SetOffLen(self,off,len) {TMIMEFragment_SetOffset((self),(off)); TMIMEFragment_SetLength((self),(len));}

slim_bool TMIMEFragment_GetTime(TMIMEFragment *self, slim_time *out_time);


    /* setter */
void TMIMEFragment_ResetData(TMIMEFragment *self, slim_int in_type, slim_opaque in_data, slim_int in_len, slim_bool in_ref);
void TMIMEFragment_SetData(TMIMEFragment *self, slim_int in_type, slim_opaque in_data, slim_int in_len, slim_bool in_ref);
#define TMIMEFragment_SetID(self,in_id) TMIMEFragment_ResetData((self),SLIM_MIMEFRAGMENT_TYPE_ID,(slim_opaque)(in_id),sizeof(slim_int),slim_true)
#define TMIMEFragment_SetSpecID(self,in_reg,in_idx) { TMIMEFragment_Finalize((self)); \
    TMIMEFragmentData_SetSpecID(TMIMEFragment_Data((self)),(in_reg),(in_idx)); TMIMEFragment_SetType((self),SLIM_MIMEFRAGMENT_TYPE_SPECID,slim_true);}
#define TMIMEFragment_SetPtr(self,in_ptr,in_len) TMIMEFragment_ResetData((self),SLIM_MIMEFRAGMENT_TYPE_PTR,(slim_opaque)(in_ptr),(in_len),slim_true)
#define TMIMEFragment_DelegatePtr(self,in_ptr,in_len) TMIMEFragment_ResetData((self),SLIM_MIMEFRAGMENT_TYPE_PTR,(slim_opaque)(in_ptr),(in_len),slim_true)
#define TMIMEFragment_SetHandle(self,in_handle,in_len) TMIMEFragment_ResetData((self),SLIM_MIMEFRAGMENT_TYPE_HANDLE,(slim_opaque)(in_handle),(in_len),slim_false)
#define TMIMEFragment_DelegateHandle(self,in_handle,in_len) TMIMEFragment_ResetData((self),SLIM_MIMEFRAGMENT_TYPE_HANDLE,(slim_opaque)(in_handle),(in_len),slim_true)
#define TMIMEFragment_SetVHandle(self,in_vhandle,in_len) TMIMEFragment_ResetData((self),SLIM_MIMEFRAGMENT_TYPE_VHANDLE,(slim_opaque)(in_vhandle),(in_len),slim_false)
#define TMIMEFragment_DelegateVHandle(self,in_vhandle,in_len) TMIMEFragment_ResetData((self),SLIM_MIMEFRAGMENT_TYPE_VHANDLE,(slim_opaque)(in_vhandle),(in_len),slim_true)
#define TMIMEFragment_SetString(self,in_str,in_len) TMIMEFragment_ResetData((self),SLIM_MIMEFRAGMENT_TYPE_STRING,(slim_opaque)(in_str),(in_len),slim_false)
#define TMIMEFragment_DelegateString(self,in_str,in_len) TMIMEFragment_ResetData((self),SLIM_MIMEFRAGMENT_TYPE_STRING,(slim_opaque)(in_str),(in_len),slim_true)

#define TMIMEFragment_SetRefOffLen(self,obj,off,len) { TMIMEFragment_ResetData((self),SLIM_MIMEFRAGMENT_TYPE_REFERENCE,(slim_opaque)(obj),(len),slim_true); \
    TMIMEFragment_SetOffset((self),(off));}
#define TMIMEFragment_SetDigOffLen(self,obj,off,len) { TMIMEFragment_ResetData((self),SLIM_MIMEFRAGMENT_TYPE_DIGESTED,(slim_opaque)(obj),(len),slim_true); \
    TMIMEFragment_SetOffset((self),(off));}


    /* always Reset and Delegate */
slim_bool TMIMEFragment_SetSS(TMIMEFragment *self, slim_char *in_str, slim_int in_len); /* may make String */
slim_bool TMIMEFragment_SetStringSS(TMIMEFragment *self, slim_char *in_str, slim_int in_len); /* always make String */
slim_bool TMIMEFragment_SetTime(TMIMEFragment *self, slim_time *in_time); /* alloc sizeof(slim_time) bytes as handle */

slim_bool TMIMEFragment_Enlarge(TMIMEFragment *self, slim_int in_req_len); /* it may fails if the entity of fragment is except of vhandle */ 


#define SLIM_PACKFLAG(org,in_flag,mask,shift) ((org)=(((org)&~(mask))|(((in_flag)<<(shift))&(mask))))
#define SLIM_UNPACKFLAG(flags,mask,shift) (((flags)&(mask))>>(shift))

#define SLIM_MIMEFRAGMENT_LENGTHMASK   (0x0FFFFFFF)
#define SLIM_MIMEFRAGMENT_LENGTHSHIFT  (0)

#define SLIM_MIMEFRAGMENT_TYPE_NONE    (0x00000000) /* settled no data */

enum {
    SLIM_MIMEFRAGMENT_TYPE_PTR = 0x00000001,
    SLIM_MIMEFRAGMENT_TYPE_STREAM,
    SLIM_MIMEFRAGMENT_TYPE_REFERENCE,
    SLIM_MIMEFRAGMENT_TYPE_DIGESTED,
    SLIM_MIMEFRAGMENT_TYPE_VHANDLE,
    SLIM_MIMEFRAGMENT_TYPE_STRING,
    SLIM_MIMEFRAGMENT_TYPE_SPECID,

    SLIM_MIMEFRAGMENT_TYPES /* as sentinel */
};

#define SLIM_MIMEFRAGMENT_TYPEMASK     (0x70000000)
#define SLIM_MIMEFRAGMENT_TYPESHIFT    (28)

#define SLIM_MIMEFRAGMENT_REF_OFF      (0x00000000)
#define SLIM_MIMEFRAGMENT_REF_ON       (0x80000000)
#define SLIM_MIMEFRAGMENT_REFMASK      (0x80000000)
#define SLIM_MIMEFRAGMENT_REFSHIFT     (0)

/* MIME Digest : content string for MIME digested data */
typedef struct TMIMEDigest_ {
    slim_vhandle    fString;
    slim_int        fLength;
} TMIMEDigest;

#define TMIMEDigest_String(self) ((self)->fString)
#define TMIMEDigest_Length(self) ((self)->fLength)
#define TMIMEDigest_SetString(self, str) (((self)->fString)=(str))
#define TMIMEDigest_SetLength(self, len) (((self)->fLength)=(len))
#define TMIMEDigest_EnlargeLength(self, len) (((self)->fLength)+=(len))

slim_byte* TMIMEDigest_Ref(TMIMEDigest *self, slim_bool in_lock, slim_int *out_len);
void       TMIMEDigest_Unref(TMIMEDigest *self, slim_bool in_lock);
slim_byte* TMIMEDigest_EnlargeBuf(TMIMEDigest *self, slim_bool in_lock, slim_int in_len, slim_int *out_off);
slim_int   TMIMEDigest_Append(TMIMEDigest *self, slim_byte *in_str, slim_int in_len);


/* MIME Data */
struct iTMIMEData_ {
    TMIMEDataClass  *fClass;
    slim_pix        fData; /* refers the (dummy)root of this MIME */
    TMIMEDigest     fDigest;
    TMIMEFragment   fMIMESrc; /* refering content string (for any form) */
    slim_int        fFlag; /* contains content-data type, has fContent EOF */
};

#define TMIMEData_Locate(self) (iTMIMEData*)slim_handle_locate((slim_handle)(self))
#define TMIMEData_Unlocate(self) slim_handle_unlocate((slim_handle)(self))
#define TMIMEData_Lock(self) (iTMIMEData*)slim_handle_lock((slim_handle)(self))
#define TMIMEData_Unlock(self) slim_handle_unlock((slim_handle)(self))
void* TMIMEData_RefDigest(TMIMEData self, slim_bool in_lock, slim_int *out_len);
void TMIMEData_UnrefDigest(TMIMEData self, slim_bool in_lock);
slim_int TMIMEData_AppendDigest(TMIMEData self, slim_byte *in_src, slim_int in_len);
slim_byte* TMIMEData_EnlargeDigest(TMIMEData self, slim_bool in_lock, slim_int in_len, slim_int *out_off);
slim_byte* TMIMEData_InsertToDigest(TMIMEData self, slim_int in_off, slim_byte *in_src, slim_int in_len);
slim_byte* TMIMEData_DigestBase(TMIMEData self);

void TMIMEData_Expand(TMIMEData self, slim_byte *in_data, slim_int in_len, slim_bool in_eof);
#define TMIMEData_LocateDigest(self,out_len) TMIMEData_RefDigest((self),slim_false,(out_len))
#define TMIMEData_UnlocateDigest(self) TMIMEData_UnrefDigest((self),slim_false)
#define TMIMEData_LockDigest(self,out_len) TMIMEData_RefDigest((self),slim_true,(out_len))
#define TMIMEData_UnlockDigest(self) TMIMEData_UnrefDigest((self),slim_true)

#define iTMIMEData_Class(self) ((TMIMEDataClass*)((self)->fClass))
#define iTMIMEData_MIMETree(self) (MIMEData_MIMETree(iTMIMEData_Class((self))))
#define iTMIMEData_MIMESrc(self) (&((self)->fMIMESrc))
#define iTMIMEData_Type(self) SLIM_UNPACKFLAG((self)->fFlag,SLIM_MIMEDATA_TYPEMASK,SLIM_MIMEDATA_TYPESHIFT)
#define iTMIMEData_Flag(self) ((self)->fFlag)
#define iTMIMEData_Mode(self) (iTMIMEData_Flag((self))&SLIM_MIMEDATA_MODEMASK)
#define iTMIMEData_DigestSwitch(self) (iTMIMEData_Flag((self))&SLIM_MIMEDATA_DIGESTMASK)
#define iTMIMEData_HasEOF(self) (iTMIMEData_Flag((self))&SLIM_MIMEDATACONTENT_EOFMASK)
#define iTMIMEData_Data(self) (slim_pix)((self)->fData)

#define iTMIMEData_SetClass(self,in_classe) (((iTMIMEData*)(self))->fClass=(in_classe))
#define iTMIMEData_SetType(self, in_type) SLIM_PACKFLAG((self)->fFlag,(in_type),SLIM_MIMEDATA_TYPEMASK,SLIM_MIMEDATA_TYPESHIFT)
#define iTMIMEData_SetEOF(self,in_eof) {if ((in_eof)) ((self)->fFlag)|=SLIM_MIMEDATACONTENT_EOFMASK; else ((self)->fFlag)&=~SLIM_MIMEDATACONTENT_EOFMASK;}
#define iTMIMEData_SetData(self,data) (((iTMIMEData*)(self))->fData=(data))

#define iTMIMEData_Digest(self) (&(self)->fDigest)
#define iTMIMEData_DigestString(self) TMIMEDigest_String(iTMIMEData_Digest((self)))
#define iTMIMEData_SetDigest(self,dig,len) {TMIMEDigest_SetString(iTMIMEData_Digest((self)),(dig)); TMIMEDigest_SetLength(iTMIMEData_Digest((self)),(len));}

#define iTMIMEData_SetMIMESrcPtr(self,in_data,in_len) TMIMEFragment_SetPtr(iTMIMEData_MIMESrc((self)),(in_data),(in_len))

slim_pix    TMIMEData_Data(TMIMEData self);

#define iTMIMEData_RefMIMESrc(self,in_lock,out_len) TMIMEFragment_Ref(iTMIMEData_MIMESrc((self)),0,SLIM_INT_MAX,(in_lock),(out_len))
#define iTMIMEData_UnrefMIMESrc(self,in_lock) TMIMEFragment_Unref(iTMIMEData_MIMESrc((self)),(in_lock))
#define iTMIMEData_MIMESrcLength(self)      TMIMEFragment_Length(iTMIMEData_MIMESrc((self)))

#define iTMIMEData_LockMIMESrc(self,out_len) iTMIMEData_RefMIMESrc((self),slim_true,(out_len))
#define iTMIMEData_UnlockMIMESrc(self) iTMIMEData_UnrefMIMESrc((self),slim_true)
#define iTMIMEData_LocateMIMESrc(self,out_len) iTMIMEData_RefMIMESrc((self),slim_false,(out_len))
#define iTMIMEData_UnlocateMIMESrc(self) iTMIMEData_UnrefMIMESrc((self),slim_false)

void* TMIMEData_RefMIMESrc(TMIMEData self, slim_bool in_lock, slim_int *out_len, slim_bool *out_eof);
void  TMIMEData_UnrefMIMESrc(TMIMEData self, slim_bool in_lock);
void* TMIMEData_MIMESrcBase(TMIMEData self, slim_int *out_len);
slim_bool TMIMEData_HasEOF(TMIMEData self);

#define TMIMEData_LockMIMESrc(self,out_len,out_eof) TMIMEData_RefMIMESrc((self),slim_true,(out_len),(out_eof))
#define TMIMEData_UnlockMIMESrc(self) TMIMEData_UnrefMIMESrc((self),slim_true)

#define SLIM_MIMEDATA_MODE_DIGEST       (0x01000000)
#define SLIM_MIMEDATA_MODE_REFERENCE    (0x02000000)
#define SLIM_MIMEDATA_MODE_REF_DIGON    (0x03000000)
#define SLIM_MIMEDATA_MODE_REF_DIGOFF   (0x02000000)

#define SLIM_MIMEDATA_MODEMASK          (0x02000000)
#define SLIM_MIMEDATA_DIGESTMASK        (0x01000000)

#define SLIM_MIMEDATACONTENT_EOFMASK           (0x80000000)

/* MIME Visitor */
enum {
  SLIM_MIMEVISITOR_STATE_NONE = 0,
  SLIM_MIMEVISITOR_STATE_ROOT,

  SLIM_MIMEVISITOR_STATES
};

slim_int TMIMEIterator_GetSelfBoundary(TMIMEIterator *self, TString *out_bound);
slim_int TMIMEIterator_GetUpperBoundary(TMIMEIterator *self, TString *out_bound, slim_int in_count);
#define TMIMEIterator_GetParentsBoundary(self,out_bound) TMIMEIterator_GetUpperBoundary((self),(out_bound),1)
#define TMIMEIterator_GetGranmasBoundary(self,out_bound) TMIMEIterator_GetUpperBoundary((self),(out_bound),2)

/* MIME opaque */
#define TMIMEOpaque_MIMETree(self) (((TMIMEOpaque*)(self))->fMIMETree)
#define TMIMEOpaque_Root(self) (((TMIMEOpaque*)(self))->fRoot)
slim_int TMIMEOpaque_Length(TMIMEOpaque *self);

#define TMIMEOpaque_SetMIMETree(self,in_tree) (((TMIMEOpaque*)(self))->fMIMETree=(in_tree))
#define TMIMEOpaque_SetRoot(self,in_root) (((TMIMEOpaque*)(self))->fRoot=(in_root))

/* Alias for Parts */
#define TMIMEParts_Root(self) TMIMEOpaque_Root((self))
#define TMIMEParts_MIMETree(self) TMIMEOpaque_MIMETree((self))
#define TMIMEHeaders_Root(self) TMIMEOpaque_Root((self))
#define TMIMEHeaders_MIMETree(self) TMIMEOpaque_MIMETree((self))

/* MIME Part */
typedef struct TMIMEPart_ {
  slim_pix fHeader; /* indicates dummy root of MIME-header tree */
  slim_pix fBody;
} TMIMEPart;

void TMIMEPart_Tidy(TMIMEPart *self);
void TMIMEPart_Finalize(TMIMEPart *self);

#define TMIMEPart_Header(self) ((self)->fHeader)
#define TMIMEPart_Body(self) ((self)->fBody)
#define TMIMEPart_SetHeader(self,in_header) ((self)->fHeader=(in_header))
#define TMIMEPart_SetBody(self,in_body) ((self)->fBody=(in_body))


/* MIME Header : an element in MIMETree */
void TMIMEHeader_Tidy(TMIMEHeader *self);
void TMIMEHeader_Finalize(TMIMEHeader *self);
#define TMIMEHeader_Name(self) (&(self)->fName)
#define TMIMEHeader_Value(self) (&(self)->fValue)
#define TMIMEHeader_Charset(self) ((self)->fCharset)
#define TMIMEHeader_SetCharset(self,in_charset) ((self)->fCharset=(in_charset))
#define TMIMEHeader_EnlargeValue(self,in_len) TMIMEFragment_EnlargeLength(TMIMEHeader_Value((self)),(in_len))

#define TMIMEHeader_IsEmpty(self) (slim_bool)(TMIMEFragment_IsEmpty(TMIMEHeader_Name((self))) && TMIMEFragment_IsEmpty(TMIMEHeader_Name((self))))

/* getter */
void* TMIMEHeader_Ref(TMIMEHeader *self, slim_int in_src, slim_bool in_lock, slim_int *out_len, slim_int *out_charset);
void  TMIMEHeader_Unref(TMIMEHeader *self, slim_int in_src, slim_bool in_lock);

/* for Name */
#define TMIMEHeader_NameType(self) TMIMEFragment_Type(TMIMEHeader_Name((self)))
#define TMIMEHeader_NameSpecID(self,out_reg,out_idx) TMIMEFragment_SpecID(TMIMEHeader_Name(self),(out_reg),(out_idx))
#define TMIMEHeader_LocateName(self,out_len) TMIMEHeader_Ref((self),SLIM_MIMEHEADER_SRC_NAME,slim_false,(out_len),slim_nil)
#define TMIMEHeader_UnlocateName(self) TMIMEHeader_Unref((self),SLIM_MIMEHEADER_SRC_NAME,slim_false)
/* for Value */
#define TMIMEHeader_ValueType(self) TMIMEFragment_Type(TMIMEHeader_Value((self)))
#define TMIMEHeader_ValueDate(self) TMIMEFragment_Date(TMIMEHeader_Value((self)))
#define TMIMEHeader_ValueID(self) TMIMEFragment_ID(TMIMEHeader_Value((self)))
#define TMIMEHeader_ValueSpecID(self,out_reg,out_idx) TMIMEFragment_SpecID(TMIMEHeader_Value((self)),(out_reg),(out_idx))
#define TMIMEHeader_GetValueTime(self,out_time) TMIMEFragment_GetTime(TMIMEHeader_Value((self)),(out_time))
#define TMIMEHeader_LocateValue(self,out_len,out_charset) TMIMEHeader_Ref((self),SLIM_MIMEHEADER_SRC_VALUE,slim_false,(out_len),(out_charset))
#define TMIMEHeader_UnlocateValue(self) TMIMEHeader_Unref((self),SLIM_MIMEHEADER_SRC_VALUE,slim_false)
#define TMIMEHeader_LockValue(self,out_len,out_charset) TMIMEHeader_Ref((self),SLIM_MIMEHEADER_SRC_VALUE,slim_true,(out_len),(out_charset))
#define TMIMEHeader_UnlockValue(self) TMIMEHeader_Unref((self),SLIM_MIMEHEADER_SRC_VALUE,slim_true)

#define TMIMEHeader_ValueString(self) TMIMEFragment_String(TMIMEHeader_Value((self)))

/* setter */
/* for Name */
#define TMIMEHeader_SetNameSS(self,in_data,in_len) TMIMEFragment_SetSS(TMIMEHeader_Name((self)),(in_data),(in_len))
#define TMIMEHeader_SetNameSpecID(self,in_reg,in_idx) TMIMEFragment_SetSpecID(TMIMEHeader_Name((self)),(slim_short)(in_reg),(slim_short)(in_idx))

#define TMIMEHeader_SetNameRefOffLen(self,obj,off,len) TMIMEFragment_SetRefOffLen(TMIMEHeader_Name((self)),(obj),(off),(len))
#define TMIMEHeader_SetNameDigOffLen(self,obj,off,len) TMIMEFragment_SetDigOffLen(TMIMEHeader_Name((self)),(obj),(off),(len))

/* for Value */
#define TMIMEHeader_SetValueSS(self,in_data,in_len) TMIMEFragment_SetSS(TMIMEHeader_Value((self)),(in_data),(in_len))
#define TMIMEHeader_SetValueSpecID(self,in_reg,in_idx) TMIMEFragment_SetSpecID(TMIMEHeader_Value((self)),(in_reg),(in_idx))
#define TMIMEHeader_SetValueTime(self,in_time) TMIMEFragment_SetTime(TMIMEHeader_Value((self)),(in_time))

#define TMIMEHeader_SetValueRefOffLen(self,obj,off,len) TMIMEFragment_SetRefOffLen(TMIMEHeader_Value((self)),(obj),(off),(len))
#define TMIMEHeader_SetValueDigOffLen(self,obj,off,len) TMIMEFragment_SetDigOffLen(TMIMEHeader_Value((self)),(obj),(off),(len))


/* alias for Header Param */
#define TMIMEHeaderParam_Charset(self) TMIMEHeader_Charset((self))
/* for Name */
#define TMIMEHeaderParam_NameType(self) TMIMEFragment_Type(TMIMEHeader_Name((self)))
#define TMIMEHeaderParam_NameSpecID(self,out_reg,out_idx) TMIMEFragment_SpecID(TMIMEHeader_ID(self),(out_reg),(out_idx))
#define TMIMEHeaderParam_LocateName(self,out_len) TMIMEHeader_Ref((self),SLIM_MIMEHEADER_SRC_NAME,slim_false,(out_len),slim_nil)
#define TMIMEHeaderParam_UnlocateName(self) TMIMEHeader_Unref((self),SLIM_MIMEHEADER_SRC_NAME,slim_false)
/* for Value */
#define TMIMEHeaderParam_ValueType(self) TMIMEFragment_Type(TMIMEHeader_Value((self)))
#define TMIMEHeaderParam_ValueDate(self) TMIMEFragment_Date(TMIMEHeader_Value((self)))
#define TMIMEHeaderParam_ValueID(self) TMIMEFragment_ID(TMIMEHeader_Value((self)))
#define TMIMEHeaderParam_ValueSpecID(self,out_reg,out_idx) TMIMEFragment_SpecID(TMIMEHeader_Value((self)),(out_reg),(out_idx))
#define TMIMEHeaderParam_GetValueTime(self,out_time) TMIMEFragment_GetTime(TMIMEHeader_Value((self)),(out_time))
#define TMIMEHeaderParam_LocateValue(self,out_len,out_charset) TMIMEHeader_Ref((self),SLIM_MIMEHEADER_SRC_VALUE,slim_false,(out_len),(out_charset))
#define TMIMEHeaderParam_UnlocateValue(self) TMIMEHeader_Unref((self),SLIM_MIMEHEADER_SRC_VALUE,slim_false)
#define TMIMEHeaderParam_LockValue(self,out_len,out_charset) TMIMEHeader_Ref((self),SLIM_MIMEHEADER_SRC_VALUE,slim_true,(out_len),(out_charset))
#define TMIMEHeaderParam_UnlockValue(self) TMIMEHeader_Unref((self),SLIM_MIMEHEADER_SRC_VALUE,slim_true)
#define TMIMEHeaderParam_ValueString(self,out_charset) TMIMEFragment_String(TMIMEHeader_Value((self)))


/* MIME Body */

typedef struct TMIMEBody_ {
  slim_int      fFlag; /* SLIM_CHARSET_xxx */
  TMIMEFragment fFragment; /* in almost case, its entity will be vhandle. */ 
} TMIMEBody;

#define SLIM_MIMEBODY_CHARSETMASK   (0x000000ff)
#define SLIM_MIMEBODY_CHARSETSHIFT  (0)
#define SLIM_MIMEBODY_ENCODINGMASK  (0x0000ff00)
#define SLIM_MIMEBODY_ENCODINGSHIFT (8)
/* getter */
#define TMIMEBody_Fragment(self) (&(self)->fFragment)
#define TMIMEBody_Flag(self) ((self)->fFlag)
#define TMIMEBody_Charset(self) SLIM_UNPACKFLAG(TMIMEBody_Flag((self)),SLIM_MIMEBODY_CHARSETMASK,SLIM_MIMEBODY_CHARSETSHIFT)
#define TMIMEBody_EntityEncoding(self) SLIM_UNPACKFLAG(TMIMEBody_Flag((self)),SLIM_MIMEBODY_ENCODINGMASK,SLIM_MIMEBODY_ENCODINGSHIFT)
#define TMIMEBody_Encoding(self) ((self)->fEncoding)
#define TMIMEBody_OffLen(self,out_off,out_len) {SET_VAL((out_off),TMIMEFragment_Offset(TMIMEBody_Fragment((self)))); SET_VAL((out_len),TMIMEFragment_Length(TMIMEBody_Fragment((self))));}
#define TMIMEBody_Offset(self) TMIMEFragment_Offset(TMIMEBody_Fragment((self)))
#define TMIMEBody_Length(self) TMIMEFragment_Length(TMIMEBody_Fragment((self)))
/* setter */
#define TMIMEBody_SetCharset(self,in_charset) SLIM_PACKFLAG(TMIMEBody_Flag((self)),(in_charset),SLIM_MIMEBODY_CHARSETMASK,SLIM_MIMEBODY_CHARSETSHIFT)
#define TMIMEBody_SetEntityEncoding(self,in_codec) SLIM_PACKFLAG(TMIMEBody_Flag((self)),(in_codec),SLIM_MIMEBODY_ENCODINGMASK,SLIM_MIMEBODY_ENCODINGSHIFT)
#define TMIMEBody_SetOffLen(self,in_off,in_len) TMIMEFragment_SetOffLen(TMIMEBody_Fragment((self)),(in_off),(in_len))
#define TMIMEBody_SetOffset(self,in_off) TMIMEFragment_SetOffset(TMIMEBody_Fragment((self)),(in_off))
#define TMIMEBody_EnlargeLength(self,in_len) TMIMEFragment_EnlargeLength(TMIMEBody_Fragment((self)),(in_len))
#define TMIMEBody_SetLength(self,in_len) TMIMEFragment_SetLength(TMIMEBody_Fragment((self)),(in_len))

#define TMIMEBody_SetRefOffLen(self,obj,off,len) TMIMEFragment_SetRefOffLen(TMIMEBody_Fragment((self)),(obj),(off),(len))

void  TMIMEBody_Tidy(TMIMEBody *self);
void  TMIMEBody_Finalize(TMIMEBody *self);
void* TMIMEBody_Ref(TMIMEBody *self, slim_bool in_lock, slim_int *out_len, slim_int *out_charset, slim_int *out_codec);
void  TMIMEBody_Unref(TMIMEBody *self, slim_bool in_lock);

#define TMIMEBody_UnlockBuffer(self) TMIMEBody_Unref((self),slim_true)

slim_byte* TMIMEBody_EnlargeBuffer(TMIMEBody *self, slim_int in_req_len);

#define TMIMEBody_SetTypeAsDigest(self,in_obj) TMIMEFragment_SetData(TMIMEBody_Fragment((self)),SLIM_MIMEFRAGMENT_TYPE_DIGESTED,(slim_opaque)(in_obj),0,slim_true)
#define TMIMEBody_SetTypeAsReference(self,in_obj) TMIMEFragment_SetData(TMIMEBody_Fragment((self)),SLIM_MIMEFRAGMENT_TYPE_REFERENCE,(slim_opaque)(in_obj),0,slim_true)

#define TMIMEBody_SetData(self,in_type,in_data,in_len,in_ref) TMIMEFragment_SetData(TMIMEBody_Fragment((self)),(in_type),(in_data),(in_len),(in_ref))
#define TMIMEBody_ResetData(self,in_type,in_data,in_len,in_ref) TMIMEFragment_SetData(TMIMEBody_Fragment((self)),(in_type),(in_data),(in_len),(in_ref))

slim_char* SpecID_GetName(slim_short in_reg, slim_short in_idx, slim_int *out_len);


/* */
#ifndef SET_VAL
#define SET_VAL(dst,val) {if ((dst)) *(dst)=(val);}
#endif
#define INCREMENT(ptr,inc) {if ((ptr)) (ptr)+=(inc);}
#define INCREMENT_VAL(ptr,inc) {if ((ptr)) (*(ptr))+=(inc);}
#define DECREMENT_VAL(ptr,dec) {if ((ptr)) (*(ptr))-=(dec);}

#ifndef SLIM_MIME_CRLF
#define SLIM_MIME_CRLF		 SLIM_T("\015\012") 
#endif


SLIM_END_C_LINKAGE

#endif /* SLIM_MIME_MIMEDATA_H_PRIVATE */
