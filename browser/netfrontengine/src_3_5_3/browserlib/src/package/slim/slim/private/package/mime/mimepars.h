/*
	mimepars.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_MIME_MIMEPARS_H_PRIVATE
#define SLIM_MIME_MIMEPARS_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

typedef struct TMIMEMakerClass_ TMIMEMakerClass;
typedef struct iTMIMEMaker_ iTMIMEMaker, **TMIMEMaker;
typedef struct TMIMETokenizerClass_ TMIMETokenizerClass;
typedef struct iTMIMETokenizer_ iTMIMETokenizer, **TMIMETokenizer;

/* Maker */
struct TMIMEMakerClass_ {
    /* instance constructor and finalizer called in instance destructor */
#if 1
	slim_int fInstanceSize;
	slim_bool (*fInitialize)(iTMIMEMaker *self, TMIMETree *in_tree);
#else
    TMIMEMaker (*fNew)(TMIMEMakerClass *classe, TMIMETree *in_tree, TMIMEParser in_director);
#endif
    void         (*fFinalize)(iTMIMEMaker *self);
	/* */
    slim_pix  (*fNewChildPart)(iTMIMEMaker *self, slim_pix in_parent);
    slim_pix  (*fNewHeader)(iTMIMEMaker *self, slim_pix in_part);
    slim_pix  (*fNewParam)(iTMIMEMaker *self, slim_pix in_header);
    slim_pix  (*fNewBody)(iTMIMEMaker *self, slim_pix in_part, slim_int in_charset, slim_int in_codec);
    slim_bool (*fSetHeaderSrcSS)(iTMIMEMaker *self, slim_pix in_header, slim_int in_src, slim_char *in_data, slim_int in_len);
    slim_bool (*fSetHeaderSrcSpecID)(iTMIMEMaker *self, slim_pix in_header, slim_int in_src, slim_short in_reg, slim_short in_idx);
    slim_bool (*fAppendHeaderValue)(iTMIMEMaker *self, slim_pix in_target, slim_char *in_val, slim_int in_len);
    slim_int  (*fAppendContent)(iTMIMEMaker *self, slim_pix in_body, slim_byte *in_data, slim_int in_len, slim_int in_codec);
};
#define TMIMEMakerClass_InstanceSize(self) ((self)->fInstanceSize)

struct iTMIMEMaker_ {
    TMIMEMakerClass   *fClass;
    TMIMETree           *fMIMETree;
    TMIMEParser       fDirector;
    iTMIMEParser      *fIDirector;
};

#define TMIMEMaker_Lock(self) (iTMIMEMaker*)slim_handle_lock((slim_handle)(self))
#define TMIMEMaker_Unlock(self) slim_handle_unlock((slim_handle)(self))

/* API */
TMIMEMaker MIMEMaker_New(TMIMEMakerClass *classe, TMIMETree *in_tree); /*, TMIMEParser in_director);*/
void TMIMEMaker_Delete(TMIMEMaker self);

void TMIMEMaker_SetParser(TMIMEMaker self, TMIMEParser in_parser);

/* construct */
slim_pix iTMIMEMaker_NewChildPart(iTMIMEMaker *self, slim_pix in_parent); /* chain child last */
slim_pix iTMIMEMaker_NewHeader(iTMIMEMaker *self, slim_pix in_part); /* chain child last */
slim_pix iTMIMEMaker_NewParam(iTMIMEMaker *self, slim_pix in_header); /* chain child last */
slim_pix iTMIMEMaker_NewBody(iTMIMEMaker *self, slim_pix in_part, slim_int in_charset, slim_int in_codec); /* chain child last */
/* setter/append */
slim_bool iTMIMEMaker_SetHeaderSrcSS(iTMIMEMaker *self, slim_pix in_header, slim_int in_src, slim_char *in_name, slim_int in_len);
slim_bool iTMIMEMaker_SetHeaderSrcSpecID(iTMIMEMaker *self, slim_pix in_header, slim_int in_src, slim_short in_reg, slim_short in_idx);
slim_bool iTMIMEMaker_AppendHeaderValue(iTMIMEMaker *self, slim_pix in_target, slim_char *in_val, slim_int in_len);
slim_int  iTMIMEMaker_AppendContent(iTMIMEMaker *self, slim_pix in_body, slim_byte *in_data, slim_int in_len, slim_int in_codec);

/* accessor */
#define iTMIMEMaker_Class(self) (((iTMIMEMaker*)(self))->fClass)
#define iTMIMEMaker_MIMETree(self) (((iTMIMEMaker*)(self))->fMIMETree)

#define iTMIMEMaker_Director(self) (((iTMIMEMaker*)(self))->fDirector)
#define iTMIMEMaker_IDirector(self) (((iTMIMEMaker*)(self))->fIDirector)


#define iTMIMEMaker_SetClass(self,in_class) (((iTMIMEMaker*)(self))->fClass=(in_class))
#define iTMIMEMaker_SetMIMETree(self,in_tree) (((iTMIMEMaker*)(self))->fMIMETree=(in_tree))

#define iTMIMEMaker_SetDirector(self,director) (((iTMIMEMaker*)(self))->fDirector=(director))
#define iTMIMEMaker_LockX(self) {((iTMIMEMaker*)(self))->fIDirector=slim_handle_lock((slim_handle)iTMIMEMaker_Director((self)));}
#define iTMIMEMaker_UnlockX(self) {slim_handle_unlock((slim_handle)iTMIMEMaker_Director((self))); ((iTMIMEMaker*)(self))->fIDirector=slim_nil;}

#define iTMIMEMaker_Parent(self,in_pix) (TMIMETree_Parent(iTMIMEMaker_MIMETree((iTMIMEMaker*)(self)),(in_pix)))

/* Reader */
struct TMIMETokenizerClass_ {
#if 1
	slim_int fInstanceSize;
	slim_bool (*fInitialize)(iTMIMETokenizer *self);
#else
    /* instance constructor and finalizer called in destructor */
    TMIMETokenizer (*fNew)(TMIMETokenizerClass *classe, TMIMEParser in_director);
#endif
    void        (*fFinalize)(iTMIMETokenizer *self);
    /* read */
    slim_int (*fRead)(iTMIMETokenizer *self, slim_int in_state, slim_byte *in_data, slim_int in_len, slim_bool in_eod);
};
#define TMIMETokenizerClass_InstanceSize(self) ((self)->fInstanceSize)

struct iTMIMETokenizer_ {
    TMIMETokenizerClass *fClass;
    TMIMEParser    fDirector;
    iTMIMEParser   *fIDirector;
};

#define TMIMETokenizer_Lock(self) (iTMIMETokenizer*)slim_handle_lock((slim_handle)(self))
#define TMIMETokenizer_Unlock(self) slim_handle_unlock((slim_handle)(self))
#define TMIMETokenizer_Locate(self) (iTMIMETokenizer*)slim_handle_locate((slim_handle)(self))
#define TMIMETokenizer_Unlocate(self) slim_handle_unlocate((slim_handle)(self))

TMIMETokenizer MIMETokenizer_New(TMIMETokenizerClass *classe); /*, TMIMEParser in_director);*/
void        TMIMETokenizer_Delete(TMIMETokenizer self);
void TMIMETokenizer_SetParser(TMIMETokenizer self, TMIMEParser in_parser);

slim_int iTMIMETokenizer_Read(iTMIMETokenizer *self, slim_int in_state, slim_byte *in_data, slim_int in_len, slim_bool in_eod); /* returns the length of consumed data */ 

#define iTMIMETokenizer_Class(self) (((iTMIMETokenizer*)(self))->fClass)
#define iTMIMETokenizer_Director(self) (((iTMIMETokenizer*)(self))->fDirector)
#define iTMIMETokenizer_IDirector(self) (((iTMIMETokenizer*)(self))->fIDirector)
#define iTMIMETokenizer_SetClass(self,in_class) (((iTMIMETokenizer*)(self))->fClass=(in_class))
#define iTMIMETokenizer_SetDirector(self,in_dir) (((iTMIMETokenizer*)(self))->fDirector=(in_dir))
#define iTMIMETokenizer_LockX(self) {((iTMIMETokenizer*)(self))->fIDirector=slim_handle_lock((slim_handle)iTMIMETokenizer_Director((self)));}
#define iTMIMETokenizer_UnlockX(self) {slim_handle_unlock((slim_handle)iTMIMETokenizer_Director((self))); ((iTMIMETokenizer*)(self))->fIDirector=slim_nil;}


/* Director */
#define TMIMEParserClass_InstanceSize(self) ((self)->fInstanceSize)

#define SLIM_MIME_PACKED (0)

struct iTMIMEParser_ {
    TMIMEParserClass  *fClass;
    TMIMEDataClass      *fMIMEClass;
    TMIMEData           fResult; /* preserve the object to return as result */
    TMIMEMaker        fFactory;
    TMIMETokenizer         fReader;
    iTMIMEMaker       *fIFactory;
    iTMIMETokenizer        *fIReader;
    slim_pix            fCurrentPart;
    slim_pix            fCurrentTarget; /* Header or Body */
#if SLIM_MIME_PACKED
    slim_int            fFlags;
#else
    slim_int            fState;
    slim_int            fMode;
    slim_int            fCurrentPosition; /* for SRC-Reffering mode */
    slim_short          fDepth; /* current depth of multipart */
    slim_short          fContentType;
    slim_short          fEncoding; /* find TransferEncoding from the header of current part */
    slim_short          fCharset; /* find from the header of current part */
    slim_bool           fSkip; /* whether the body of current part is not required or not */
#endif
    slim_int            fError; /* when any error occured in its CallBack, store the error-code */
};

#define TMIMEParser_Locate(self) (iTMIMEParser*)slim_handle_locate((slim_handle)(self))
#define TMIMEParser_Unlocate(self) slim_handle_unlocate((slim_handle)(self))
#define TMIMEParser_Lock(self) (iTMIMEParser*)slim_handle_lock((slim_handle)(self))
#define TMIMEParser_Unlock(self) slim_handle_unlock((slim_handle)(self))


#define SLIM_MIMEParser_STATE_UNREADY         (0x00000000)
#define SLIM_MIMEParser_STATE_READY           (0x00000001)
#define SLIM_MIMEParser_STATE_FINDVERSION     (0x00000002)
#define SLIM_MIMEParser_STATE_FINDHEADER      (0x00000003)
#define SLIM_MIMEParser_STATE_HEADER          (0x00000004)
#define SLIM_MIMEParser_STATE_HEADER_SUB      (0x00000005)
#define SLIM_MIMEParser_STATE_BODY            (0x00000006)
#define SLIM_MIMEParser_STATE_FINISHED        (0x00000007)
#define SLIM_MIMEParser_STATE_ERROR           (0x00000008)
#define SLIM_MIMEParser_STATEMASK             (0x0000000F)
#define SLIM_MIMEParser_STATESHIFT            (0)

/*
* Notice :
*   the entity type of Opaque info should be consulted between Director and Reader.
*/
#if 1 /* Reader should know these. */
slim_bool iTMIMEParser_NotMIMEData(iTMIMEParser *self, slim_char *in_str, slim_int in_len);
slim_bool iTMIMEParser_NotifyVersion(iTMIMEParser *self, slim_char *in_str, slim_int in_len);
slim_bool iTMIMEParser_FoundHeader(iTMIMEParser *self);
slim_bool iTMIMEParser_NewHeaderSS(iTMIMEParser *self, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len);
slim_bool iTMIMEParser_NewHeaderIS(iTMIMEParser *self, slim_short in_name_reg, slim_short in_name_idx, slim_char *in_val, slim_int in_val_len);
slim_bool iTMIMEParser_NewHeaderII(iTMIMEParser *self, slim_short in_name_reg, slim_short in_name_idx, slim_short in_val_reg, slim_short in_val_idx);
slim_bool iTMIMEParser_AppendHeaderValue(iTMIMEParser *self, slim_char *in_val, slim_int in_len);
slim_bool iTMIMEParser_EndCurrentHeader(iTMIMEParser *self);
slim_bool iTMIMEParser_EndHeader(iTMIMEParser *self, slim_opaque out_info);
slim_int  iTMIMEParser_AppendBody(iTMIMEParser *self, slim_byte *in_data, slim_int in_len);
slim_bool iTMIMEParser_EndCurrentPart(iTMIMEParser *self, slim_opaque inout_info);
#endif


/* getter */
#define iTMIMEParser_Class(self) (((iTMIMEParser*)(self))->fClass)
#define iTMIMEParser_Judge(self) (((iTMIMEParser*)(self))->fJudge)
#define iTMIMEParser_MIMEClass(self) (((iTMIMEParser*)(self))->fMIMEClass)
#define iTMIMEParser_ReaderClass(self) (((iTMIMEParser*)(self)->fReaderClass)
#define iTMIMEParser_Factory(self) (((iTMIMEParser*)(self))->fFactory)
#define iTMIMEParser_Reader(self) (((iTMIMEParser*)(self))->fReader)
#define iTMIMEParser_IFactory(self) (((iTMIMEParser*)(self))->fIFactory)
#define iTMIMEParser_IReader(self) (((iTMIMEParser*)(self))->fIReader)
#define iTMIMEParser_CurrentPart(self) (((iTMIMEParser*)(self))->fCurrentPart)
#define iTMIMEParser_CurrentHeader(self) (((iTMIMEParser*)(self))->fCurrentTarget)
#define iTMIMEParser_CurrentBody(self) (((iTMIMEParser*)(self))->fCurrentTarget)
#define iTMIMEParser_Error(self) (((iTMIMEParser*)(self))->fError)
#define iTMIMEParser_Result(self) (((iTMIMEParser*)(self))->fResult)
#define iTMIMEParser_CurrentPosition(self) (((iTMIMEParser*)(self))->fCurrentPosition)

#if SLIM_MIME_PACKED
#define iTMIMEParser_State(self) (((iTMIMEParser*)(self))->fFlags & SLIM_MIMEParser_STATEMASK)
#define iTMIMEParser_RefSrc(self) (((iTMIMEParser*)(self))->fState & SLIM_MIMEParser_MODE_REFSRC)
#define iTMIMEParser_DigestBody(self) (((iTMIMEDirecot*)(self))->fState & SLIM_MIMEParser_MODE_DIGESTBODY)
#define iTMIMEParser_Encoding(self) (((iTMIMEParser*)(self))->fFlags & SLIM_MIMEParser_ENCODINGMASK)
#define iTMIMEParser_Charset(self) SLIM_MIMEParser_UNPACKCHARSET(((iTMIMEParser*)(self))->fFlags)
#define iTMIMEParser_Skip(self) (slim_bool)(((iTMIMEParser*)(self))->fFlags & SLIM_MIMEParser_SKIPFLAG)
#else
#define iTMIMEParser_State(self) (((iTMIMEParser*)(self))->fState)
#define iTMIMEParser_Mode(self) (((iTMIMEParser*)(self))->fMode)
#define iTMIMEParser_RefSrc(self) (iTMIMEParser_Mode((self)) & SLIM_MIMEParser_MODE_REFSRC)
#define iTMIMEParser_DigestBody(self) (iTMIMEParser_Mode((self)) & SLIM_MIMEParser_MODE_DIGESTBODY)
#define iTMIMEParser_Depth(self) (((iTMIMEParser*)(self))->fDepth)
#define iTMIMEParser_Encoding(self) (((iTMIMEParser*)(self))->fEncoding)
#define iTMIMEParser_Charset(self) (((iTMIMEParser*)(self))->fCharset)
#define iTMIMEParser_ContentType(self) (((iTMIMEParser*)(self))->fContentType)
#define iTMIMEParser_Skip(self) (((iTMIMEParser*)(self))->fSkip)
#endif /* end SLIM_MIME_PACKED */
slim_bool iTMIMEParser_IsMultipart(iTMIMEParser *self);

/* setter */
#define iTMIMEParser_SetClass(self,in_class) (((iTMIMEParser*)(self))->fClass=(in_class))
#define iTMIMEParser_SetJudge(self,in_judge) (((iTMIMEParser*)(self))->fJudge=(in_judge))
#define iTMIMEParser_SetMIMEClass(self,in_mclass) (((iTMIMEParser*)(self))->fMIMEClass=(in_mclass))
#define iTMIMEParser_SetFactory(self,in_factory) (((iTMIMEParser*)(self))->fFactory=(in_factory))
#define iTMIMEParser_SetReader(self,in_reader) (((iTMIMEParser*)(self))->fReader=(in_reader))
#define iTMIMEParser_SetCurrentPart(self,in_part) (((iTMIMEParser*)(self))->fCurrentPart=(in_part))
#define iTMIMEParser_SetCurrentHeader(self,in_header) (((iTMIMEParser*)(self))->fCurrentTarget=(in_header))
#define iTMIMEParser_SetCurrentBody(self,in_body) (((iTMIMEParser*)(self))->fCurrentTarget=(in_body))
#define iTMIMEParser_SetError(self,in_err) {if (iTMIMEParser_State((self))!=SLIM_MIMEParser_STATE_ERROR) {iTMIMEParser_SetState((self),SLIM_MIMEParser_STATE_ERROR); ((iTMIMEParser*)(self))->fError=(in_err);}}
#define iTMIMEParser_SetResult(self,in_res) (((iTMIMEParser*)(self))->fResult=(in_res))
#define iTMIMEParser_SetCurrentPosition(self,in_pos) ((((iTMIMEParser*)(self))->fCurrentPosition)=(in_pos))
#define iTMIMEParser_ForwardPosition(self,in_step) {SLIM_ASSERT(iTMIMEParser_RefSrc((self))); ((((iTMIMEParser*)(self))->fCurrentPosition)+=(in_step));}

#define iTMIMEParser_LockX(self,hn,pn) {((iTMIMEParser*)(self))->pn=slim_handle_lock((slim_handle)((iTMIMEParser*)(self))->hn);}
#define iTMIMEParser_UnlockX(self,hn,pn) {((iTMIMEParser*)(self))->pn=slim_nil; slim_handle_unlock((slim_handle)((iTMIMEParser*)(self))->hn);}

#define iTMIMEParser_LockFactory(self) {iTMIMEParser_LockX((self),fFactory,fIFactory); \
iTMIMEMaker_LockX(iTMIMEParser_IFactory((self)));}
#define iTMIMEParser_UnlockFactory(self) {iTMIMEMaker_UnlockX(iTMIMEParser_IFactory((self))); \
iTMIMEParser_UnlockX((self),fFactory,fIFactory);}

#define iTMIMEParser_LockReader(self) {iTMIMEParser_LockX((self),fReader,fIReader); \
iTMIMETokenizer_LockX(iTMIMEParser_IReader((self)));}
#define iTMIMEParser_UnlockReader(self) {iTMIMETokenizer_UnlockX(iTMIMEParser_IReader((self))); \
iTMIMEParser_UnlockX((self),fReader,fIReader);}


#define iTMIMEParser_WithDrawResult(self,out_res) {SET_VAL(out_res,((iTMIMEParser*)(self))->fResult);\
iTMIMEParser_SetResult((self),slim_nil);}

#define iTMIMEParser_SkipON(self) iTMIMEParser_SetSkip((self),slim_true)
#define iTMIMEParser_SkipOFF(self) iTMIMEParser_SetSkip((self),slim_false)

#if SLIM_MIME_PACKED
#define iTMIMEParser_SetState(self,in_state) (((iTMIMEParser*)(self))->fFlags=(((iTMIMEParser*)(self))->fFlags&~SLIM_MIMEParser_STATEMASK)|(in_state))
#define iTMIMEParser_SetEncoding(self,in_codec) (((iTMIMEParser*)(self))->fFlags=(((iTMIMEParser*)(self))->fFlags&~SLIM_MIMEParser_ENCODINGMASK)|(in_codec))
#define iTMIMEParser_SetCharset(self,in_charset) (((iTMIMEParser*)(self))->fFlags=(((iTMIMEParser*)(self))->fFlags&~SLIM_MIMEParser_CHARSETMASK)|SLIM_MIMEParser_PACKCHARSET((in_charset)))
#define iTMIMEParser_SetSkip(self,in_skip) (((iTMIMEParser*)(self))->fFlags=(((iTMIMEParser*)(self))->fFlags&~SLIM_MIMEParser_SKIPMASK)|((in_skip)?SLIM_MIMEParser_SKIPFLAG:0))

#define SLIM_MIMEParser_ENCODINGMASK        (0x000000FF)
#define SLIM_MIMEParser_CHARSETMASK         (0x0000FF00)
#define SLIM_MIMEParser_UNPACKCHARSET(x)    (((x)>>8) & 0x000000FF)
#define SLIM_MIMEParser_PACKCHARSET(x)      (((x)&0x000000FF)<<8)
#define SLIM_MIMEParser_STATEMASK           (0x00FF0000)
#define SLIM_MIMEParser_SKIPFLAG            (0x01000000)
#else
#define iTMIMEParser_SetState(self,in_state) (((iTMIMEParser*)(self))->fState=(in_state))
#define iTMIMEParser_SetMode(self,in_mode) (((iTMIMEParser*)(self))->fMode=(in_mode))
#define iTMIMEParser_SetDepth(self, in_depth) (((iTMIMEParser*)(self))->fDepth=(in_depth))
#define iTMIMEParser_IncDepth(self) (((iTMIMEParser*)(self))->fDepth+=1)
#define iTMIMEParser_DecDepth(self) (((iTMIMEParser*)(self))->fDepth-=1)
#define iTMIMEParser_SetEncoding(self,in_codec) (((iTMIMEParser*)(self))->fEncoding=(in_codec))
#define iTMIMEParser_SetCharset(self,in_charset) (((iTMIMEParser*)(self))->fCharset=(in_charset))
#define iTMIMEParser_SetContentType(self,in_type) (((iTMIMEParser*)(self))->fContentType=(in_type))
#define iTMIMEParser_SetSkip(self,in_skip) (((iTMIMEParser*)(self))->fSkip=(in_skip))
#endif /* end SLIM_MIME_PACKED */


/* used as the second argument of TMIMEParser_EndHeader() */
typedef struct TMIMEEHInfo_ {
    TString     *fBoundary; /* Director gives the boundary to Reader */
} TMIMEEHInfo;

#define TMIMEEHInfo_Tidy(self) slim_memset((self),0,sizeof(TMIMEEHInfo))
#define TMIMEEHInfo_Boundary(self) (*(self)->fBoundary)
#define TMIMEEHInfo_SetpBoundary(self,in_pbound) ((self)->fBoundary=(in_pbound))
#define TMIMEEHInfo_SetBoundary(self,in_bound) {if (*(self)->fBoundary) TString_Delete(*(self)->fBoundary); \
(*(self)->fBoundary)=(in_bound);}


/* used as the second argument of TMIMEParser_EndCurrentPart() */
enum {
    SLIM_MIMEEPINFO_TYPE_UNKNOWN = 0,
	SLIM_MIMEEPINFO_TYPE_ENDSINGLEPART,
	SLIM_MIMEEPINFO_TYPE_ENDMULTIPART,
	SLIM_MIMEEPINFO_TYPE_MULTIPARTUPSTAIRS,

	SLIM_MIMEEPINFO_TYPE_OPENBOUNDARY,
	SLIM_MIMEEPINFO_TYPE_OPENBOUNDARY_EMPTY,
	SLIM_MIMEEPINFO_TYPE_CLOSEBOUNDARY,
	SLIM_MIMEEPINFO_TYPE_CLOSEBOUNDARY_NEXT,
	SLIM_MIMEEPINFO_TYPE_CLOSEBOUNDARY_EMPTY,
	SLIM_MIMEEPINFO_TYPES
};
typedef struct TMIMEEPInfo_ {
    slim_int    fType; /* Reader notifies the type of how finished current part */
	slim_bool	fHasBody;
    TString     *fBoundary; /* Director re-sets the next boundary for Reader if need */
} TMIMEEPInfo;

#define TMIMEEPInfo_Tidy(self) slim_memset((self),0,sizeof(TMIMEEPInfo))
#define TMIMEEPInfo_Type(self) ((self)->fType)
#define TMIMEEPInfo_pBoundary(self) ((self)->fBoundary)
#define TMIMEEPInfo_Boundary(self) (*(self)->fBoundary)
#define TMIMEEPInfo_HasBody(self) ((self)->fHasBody)
#define TMIMEEPInfo_SetType(self,in_type) ((self)->fType=(in_type))
#define TMIMEEPInfo_SetBoundary(self,in_bound) {if ((self)->fBoundary && (*(self)->fBoundary)) {TString_Delete(*(self)->fBoundary); (*(self)->fBoundary)=(in_bound);}}
#define TMIMEEPInfo_SetpBoundary(self, in_pbound) ((self)->fBoundary=(in_pbound))
#define TMIMEEPInfo_SetHasBody(self,in_bool) ((self)->fHasBody=(in_bool))


/* utils : they should be removed to proper pos */
slim_int slim_QP_decode(slim_byte *in_src, slim_int in_src_len, slim_byte *out_dst, slim_int in_dst_len);

SLIM_END_C_LINKAGE

#endif /* SLIM_MIME_MIMEPARS_H_PRIVATE */
