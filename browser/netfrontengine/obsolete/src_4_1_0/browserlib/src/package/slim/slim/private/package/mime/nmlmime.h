/*
	nmlmime.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_MIME_NMLMIME_H_PRIVATE
#define SLIM_MIME_NMLMIME_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

typedef struct TNormalMIMEScriptorClass_ TNormalMIMEScriptorClass;
struct TNormalMIMEScriptorClass_ {
	TMIMEScriptorClass fBase;
	slim_char *fHeaderTrailer;
	slim_char *fHeaderSeparator;
	slim_char *fHeaderParamVal;
	slim_bool (*fCheckQuote)(slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len, slim_int in_valchset);
};

#define NormalMIMEScriptor_HeaderTrailer(self) ((self)->fHeaderTrailer)
#define NormalMIMEScriptor_HeaderSeparator(self) ((self)->fHeaderSeparator)
#define NormalMIMEScriptor_HeaderParamVal(self) ((self)->fHeaderParamVal)


/* Generator structs */
typedef struct iTNmlScriptor_ iTNmlScriptor, **TNmlScriptor;
typedef struct iTNmlReciter_ iTNmlReciter, **TNmlReciter;
typedef struct iTNmlGenerator_ iTNmlGenerator, **TNmlGenerator;

typedef struct TMIMEGenEHInfo_ {
	TString fBoundary;
	slim_int fTransferCodec;
	slim_int fEntityCodec;
	slim_int fTransferCharset;
	slim_int fEntityCharset;
} TMIMEGenEHInfo;
/* getter */
#define TMIMEGenEHInfo_Boundary(self) ((self)->fBoundary)
#define TMIMEGenEHInfo_TransferEncoding(self) ((self)->fTransferCodec)
#define TMIMEGenEHInfo_EntityEncoding(self) ((self)->fEntityCodec)
#define TMIMEGenEHInfo_TransferCharset(self) ((self)->fTransferCharset)
#define TMIMEGenEHInfo_EntityCharset(self) ((self)->fEntityCharset)
/* setter */
#define TMIMEGenEHInfo_SetBoundary(self,in_bound) (((self)->fBoundary)=(in_bound))
#define TMIMEGenEHInfo_SetTransferEncoding(self,in_codec) (((self)->fTransferCodec)=(in_codec))
#define TMIMEGenEHInfo_SetEntityEncoding(self,in_codec) (((self)->fEntityCodec)=(in_codec))
#define TMIMEGenEHInfo_SetTransferCharset(self,in_chset) (((self)->fTransferCharset)=(in_chset))
#define TMIMEGenEHInfo_SetEntityCharset(self,in_chset) (((self)->fEntityCharset)=(in_chset))


struct iTNmlScriptor_ {
	iTMIMEScriptor fBase;
	TMIMEGenEHInfo fEHInfo;
	slim_int fLineLength;	/* the limit of the length of one line(fixed as 76?) */
};
#define TNmlScriptor_Locate(self) (iTNmlScriptor*)slim_handle_locate((slim_handle)(self))
#define TNmlScriptor_Lock(self) (iTNmlScriptor*)slim_handle_lock((slim_handle)(self))
#define TNmlScriptor_Unlocate(self) slim_handle_unlocate((slim_handle)(self))
#define TNmlScriptor_Unlock(self) slim_handle_unlock((slim_handle)(self))

/* getter */
#define iTNmlScriptor_LineLength(self) ((self)->fLineLength)
#define iTNmlScriptor_EHInfo(self) (&((self)->fEHInfo))
#define iTNmlScriptor_TransferEncoding(self) TMIMEGenEHInfo_TransferEncoding(iTNmlScriptor_EHInfo((self)))
#define iTNmlScriptor_EntityEncoding(self) TMIMEGenEHInfo_EntityEncoding(iTNmlScriptor_EHInfo((self)))
#define iTNmlScriptor_Boundary(self) TMIMEGenEHInfo_Boundary(iTNmlScriptor_EHInfo((self)))
#define iTNmlScriptor_HasBody(self) TMIMEGenEHInfo_HasBody(iTNmlScriptor_EHInfo((self)))

/* setter */
#define iTNmlScriptor_SetLineLength(self,in_len) (((self)->fLineLength)=(in_len))
#define iTNmlScriptor_SetTransferEncoding(self,in_codec) TMIMEGenEHInfo_SetTransferEncoding(iTNmlScriptor_EHInfo((self)),(in_codec))
#define iTNmlScriptor_SetEntityEncoding(self,in_codec) TMIMEGenEHInfo_SetEntityEncoding(iTNmlScriptor_EHInfo((self)),(in_codec))
#define iTNmlScriptor_SetBoundary(self,in_bound) TMIMEGenEHInfo_SetBoundary(iTNmlScriptor_EHInfo((self)),(in_bound))
#define iTNmlScriptor_SetHasBody(self,in_bool) TMIMEGenEHInfo_SetHasBody(iTNmlScriptor_EHInfo((self)),(in_bool))


struct iTNmlReciter_ {
	iTMIMEReciter fBase;
	slim_int fCurrentPos; /* for any use */
	slim_int fMinorPos; /* for any use */
};
#define TNmlReciter_Locate(self) (iTNmlReciter*)slim_handle_locate((slim_handle)(self))
#define TNmlReciter_Lock(self) (iTNmlReciter*)slim_handle_lock((slim_handle)(self))
#define TNmlReciter_Unlocate(self) slim_handle_unlocate((slim_handle)(self))
#define TNmlReciter_Unlock(self) slim_handle_unlock((slim_handle)(self))
/* getter */
#define iTNmlReciter_CurrentPos(self) ((self)->fCurrentPos)
#define iTNmlReciter_MinorPos(self) ((self)->fMinorPos)
/* setter */
#define iTNmlReciter_SetCurrentPos(self,in_pos) (((self)->fCurrentPos)=(in_pos))
#define iTNmlReciter_IncCurrentPos(self,in_step) (((self)->fCurrentPos)+=(in_step))
#define iTNmlReciter_SetMinorPos(self,in_pos) (((self)->fMinorPos)=(in_pos))
#define iTNmlReciter_IncMinorPos(self,in_step) (((self)->fMinorPos)+=(in_step))


struct iTNmlGenerator_ {
	iTMIMEGenerator fBase;
};
#define TNmlGenerator_Locate(self) (iTNmlGenerator*)slim_handle_locate((slim_handle)(self))
#define TNmlGenerator_Lock(self) (iTNmlGenerator*)slim_handle_lock((slim_handle)(self))
#define TNmlGenerator_Unlocate(self) slim_handle_unlocate((slim_handle)(self))
#define TNmlGenerator_Unlock(self) slim_handle_unlock((slim_handle)(self))


/* Generator API */
TMIMEGenerator  NormalMIMEGenerator_New(void);
void            TNormalMIMEGenerator_Delete(TMIMEGenerator self);
slim_bool       TNormalMIMEGenerator_SetMIMEData(TMIMEGenerator self, TMIMEData in_data);
void            TNormalMIMEGenerator_SetStream(TMIMEGenerator self, THStream in_stream);
slim_int        TNormalMIMEGenerator_GetWrittenLength(TMIMEGenerator self);
slim_int        TNormalMIMEGenerator_Progress(TMIMEGenerator self);

SLIM_END_C_LINKAGE

#endif /* SLIM_MIME_NMLMIME_H_PRIVATE */
