/*
	mimegen.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef SLIM_MIME_MIMEGEN_H_PRIVATE
#define SLIM_MIME_MIMEGEN_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

typedef struct TMIMEScriptorClass_ TMIMEScriptorClass;
typedef struct iTMIMEScriptor_ iTMIMEScriptor, **TMIMEScriptor;
typedef struct TMIMEReciterClass_ TMIMEReciterClass;
typedef struct iTMIMEReciter_ iTMIMEReciter, **TMIMEReciter;
typedef struct TMIMEGeneratorClass_ TMIMEGeneratorClass;

/*
 * Scriptor : <-> tokenizer
 * script MIME-data according to listened MIME-info in his MIME-format rule. 
 */
struct TMIMEScriptorClass_ {
  slim_int fInstanceSize;
  slim_bool (*fInitialize)(iTMIMEScriptor *iself);
  void            (*fFinalize)(iTMIMEScriptor *self);
  /* callback */
  slim_int        (*fScriptVersion)(iTMIMEScriptor *self, slim_opaque in_opaque);
  slim_int        (*fScriptHeaderII)(iTMIMEScriptor *self, slim_int in_mode, slim_int in_name_id, slim_short in_val_reg, slim_short in_val_id);
  slim_int        (*fScriptHeaderIS)(iTMIMEScriptor *self, slim_int in_mode, slim_int in_name_id, slim_char *in_val, slim_int in_vallen, slim_int in_valchset);
  slim_int        (*fScriptHeaderSS)(iTMIMEScriptor *self, slim_int in_mode, slim_char *in_name, slim_int in_namelen, slim_char *in_val, slim_int in_vallen, slim_int in_valchset);
  slim_int        (*fEndHeader)(iTMIMEScriptor *self, slim_opaque inout_info);
  slim_int        (*fScriptBody)(iTMIMEScriptor *self, THStream in_stream, slim_int in_off, slim_int *out_cons);
  slim_int        (*fEndCurrentPart)(iTMIMEScriptor *self, slim_opaque inout_info);
};
#define TMIMEScriptorClass_InstanceSize(self) ((self)->fInstanceSize)



struct iTMIMEScriptor_ {
  TMIMEScriptorClass  *fClass;
  THStream             fStream; /* dst to script MIME-data */
  slim_bool           fTrailing; /* rest data there */
  slim_int            fTotal;	/* total size he scripted */
  slim_int fCurrentRest;
};
#define TMIMEScriptor_Locate(self) (iTMIMEScriptor*)slim_handle_locate((slim_handle)(self))
#define TMIMEScriptor_Lock(self) (iTMIMEScriptor*)slim_handle_lock((slim_handle)(self))
#define TMIMEScriptor_Unlocate(self) slim_handle_unlocate((slim_handle)(self))
#define TMIMEScriptor_Unlock(self) slim_handle_unlock((slim_handle)(self))

/* getter */
#define iTMIMEScriptor_Class(self) (((iTMIMEScriptor*)(self))->fClass)
#define iTMIMEScriptor_Stream(self) (((iTMIMEScriptor*)(self))->fStream)
#define iTMIMEScriptor_IsTrailing(self) (((iTMIMEScriptor*)(self))->fTrailing)
#define iTMIMEScriptor_Total(self) (((iTMIMEScriptor*)(self))->fTotal)
#define iTMIMEScriptor_CurrentRest(self) ((self)->fCurrentRest)

/* setter */
#define iTMIMEScriptor_SetClass(self,in_class) (((iTMIMEScriptor*)(self))->fClass=(in_class))
#define iTMIMEScriptor_SetStream(self,in_stream) (((iTMIMEScriptor*)(self))->fStream=(in_stream))
#define iTMIMEScriptor_SetTrailing(self,in_trail) (((iTMIMEScriptor*)(self))->fTrailing=(in_trail))
#define iTMIMEScriptor_SetTotal(self,in_total) (((iTMIMEScriptor*)(self))->fTotal=(in_total))
#define iTMIMEScriptor_IncTotal(self,in_step) (((iTMIMEScriptor*)(self))->fTotal+=(in_step))
#define iTMIMEScriptor_SetCurrentRest(self,in_rest) (((self)->fCurrentRest)=(in_rest))
#define iTMIMEScriptor_DecCurrentRest(self,in_step) (((self)->fCurrentRest)-=(in_step))

/* id */
enum {
  SLIM_MIMESCRIPTOR_ID_UNKNOWN = 0,
  SLIM_MIMESCRIPTOR_ID_HEADER,
  SLIM_MIMESCRIPTOR_ID_PARAMETER,
  SLIM_MIMESCRIPTOR_ID_TRAILING
};

/* API */
TMIMEScriptor MIMEScriptor_New(TMIMEScriptorClass *classe);
void TMIMEScriptor_Delete(TMIMEScriptor self);
slim_bool TMIMEScriptor_SetStream(TMIMEScriptor self, THStream in_stream);
slim_int TMIMEScriptor_Total(TMIMEScriptor self);

slim_int iTMIMEScriptor_ScriptVersion(iTMIMEScriptor *self, slim_opaque in_version);
slim_int iTMIMEScriptor_ScriptHeaderII(iTMIMEScriptor *self, slim_int in_mode, slim_int in_name_id, slim_short in_val_reg, slim_short in_val_id);
slim_int iTMIMEScriptor_ScriptHeaderIS(iTMIMEScriptor *self, slim_int in_mode, slim_int in_name_id, slim_char *in_val, slim_int in_vallen, slim_int in_valchset);
slim_int iTMIMEScriptor_ScriptHeaderSS(iTMIMEScriptor *self, slim_int in_mode, slim_char *in_name, slim_int in_namelen, slim_char *in_val, slim_int in_vallen, slim_int in_valchset);
slim_int iTMIMEScriptor_EndHeader(iTMIMEScriptor *self, slim_opaque inout_info);
slim_int iTMIMEScriptor_ScriptBody(iTMIMEScriptor *self, THStream in_stream, slim_int in_off, slim_int *out_cons);
slim_int iTMIMEScriptor_EndCurrentPart(iTMIMEScriptor *self, slim_opaque inout_info);

/*
 * Reciter : <-> maker
 * read aloud impartial(structed in TMIMEData) MIME-info
 */
struct TMIMEReciterClass_ {
  slim_int fInstanceSize;
  slim_bool (*fInitialize)(iTMIMEReciter *self);
  void      (*fFinalize)(iTMIMEReciter *self);
  /* */
  slim_int  (*fRecite)(iTMIMEReciter *self); /* returns SLIM_E_OK when recital of current part finished, */
};
#define TMIMEReciterClass_InstanceSize(self) ((self)->fInstanceSize)

struct iTMIMEReciter_ {
  TMIMEReciterClass *fClass;
  TMIMEGenerator    fGenerator; /* merely refer */
  iTMIMEGenerator   *fIGenerator;
  TMIMEData         fMIMEData;	/* */
  TMIMEIterator     fIterator;	/* recite about current part */
  slim_int          fDirection; /* iterator dir */
  slim_int			fMode;
  slim_int          fState;
  slim_int          fLocalState;
  slim_int          fPartsCount;
};
#define TMIMEReciter_Locate(self) (iTMIMEReciter*)slim_handle_locate((slim_handle)(self))
#define TMIMEReciter_Lock(self) (iTMIMEReciter*)slim_handle_lock((slim_handle)(self))
#define TMIMEReciter_Unlocate(self) slim_handle_unlocate((slim_handle)(self))
#define TMIMEReciter_Unlock(self) slim_handle_unlock((slim_handle)(self))

/* getter */
#define iTMIMEReciter_Class(self) (((iTMIMEReciter*)(self))->fClass)
#define iTMIMEReciter_Generator(self) (((iTMIMEReciter*)(self))->fGenerator)
#define iTMIMEReciter_IGenerator(self) (((iTMIMEReciter*)(self))->fIGenerator)
#define iTMIMEReciter_MIMEData(self) (((iTMIMEReciter*)(self))->fMIMEData)
#define iTMIMEReciter_Iterator(self) (&((iTMIMEReciter*)(self))->fIterator)
#define iTMIMEReciter_Direction(self) (((iTMIMEReciter*)(self))->fDirection)
#define iTMIMEReciter_Mode(self) (((iTMIMEReciter*)(self))->fMode)
#define iTMIMEReciter_State(self) ((self)->fState)
#define iTMIMEReciter_LocalState(self) ((self)->fLocalState)
/* setter */
#define iTMIMEReciter_SetClass(self,in_class) (((iTMIMEReciter*)(self))->fClass=(in_class))
#define iTMIMEReciter_SetGenerator(self,in_gen) (((iTMIMEReciter*)(self))->fGenerator=(in_gen))
#define iTMIMEReciter_SetIGenerator(self,in_igen) (((iTMIMEReciter*)(self))->fIGenerator=(in_igen))
#define iTMIMEReciter_SetMIMEData(self,in_mime) (((iTMIMEReciter*)(self))->fMIMEData=(in_mime))
#define iTMIMEReciter_SetIterator(self,in_iter) (*iTMIMEReciter_Iterator((iTMIMEReciter*)(self))=*(in_iter))
#define iTMIMEReciter_SetDirection(self,in_dir) (((iTMIMEReciter*)(self))->fDirection=(in_dir))
#define iTMIMEReciter_SetMode(self,in_mode) (((iTMIMEReciter*)(self))->fMode=(in_mode))
#define iTMIMEReciter_SetState(self,in_state) (((self)->fState)=(in_state))
#define iTMIMEReciter_SetLocalState(self,in_state) (((self)->fLocalState)=(in_state))

enum {
	SLIM_MIME_RECITER_MODE_ITERATE = 0,
	SLIM_MIME_RECITER_MODE_TOCHILDREN,
	SLIM_MIME_RECITER_MODE_TOBROTHER,
	SLIM_MIME_RECITER_MODE_TOPARENT,

	SLIM_MIME_RECITER_MODES
};

/* API */
TMIMEReciter MIMEReciter_New(TMIMEReciterClass *classe, TMIMEGenerator in_generator);
void TMIMEReciter_Delete(TMIMEReciter self);
slim_bool TMIMEReciter_SetGenerator(TMIMEReciter self, TMIMEGenerator in_gen);
slim_bool TMIMEReciter_SetMIMEData(TMIMEReciter self, TMIMEData in_data);
slim_int  iTMIMEReciter_Recite(iTMIMEReciter *iself);


/* Generator */
struct TMIMEGeneratorClass_ {
  slim_int fInstanceSize;
  slim_bool  (*fInitialize)(iTMIMEGenerator *self);
  void       (*fFinalize)(iTMIMEGenerator *self);
  slim_int   (*fProgress)(iTMIMEGenerator *self);
  /* callbacks from reciter. returns continue or stop */
  slim_int   (*fReciteVersion)(iTMIMEGenerator *self, slim_opaque in_version);

  slim_int   (*fReciteHeaderII)(iTMIMEGenerator *self, slim_int in_mode, slim_int in_name_id, slim_short in_val_reg, slim_short in_val_id);
  slim_int   (*fReciteHeaderIS)(iTMIMEGenerator *self, slim_int in_mode, slim_int in_name_id, slim_char *in_val, slim_int in_vallen, slim_int in_valchset);
  slim_int   (*fReciteHeaderSS)(iTMIMEGenerator *self, slim_int in_mode, slim_char *in_name, slim_int in_namelen, slim_char *in_val, slim_int in_vallen, slim_int in_valchset);

  slim_int   (*fEndHeader)(iTMIMEGenerator *self, slim_opaque inout_info);
  slim_int   (*fAppendBody)(iTMIMEGenerator *self, THStream in_stream, slim_int in_off, slim_int *out_cons);
  slim_int   (*fEndCurrentPart)(iTMIMEGenerator *self, slim_opaque inout_info);
};
#define TMIMEGeneratorClass_InstanceSize(self) ((self)->fInstanceSize)

struct iTMIMEGenerator_ {
  TMIMEGeneratorClass *fClass;
  TMIMEReciterClass   *fReciterClass;
  TMIMEScriptorClass  *fScriptorClass;
  TMIMEScriptor       fScriptor; /* THStream is preempted by it */
  iTMIMEScriptor      *fIScriptor;
  TMIMEReciter        fReciter; /* TMIMEData is preempted by it */
  iTMIMEReciter       *fIReciter;
};
#define TMIMEGenerator_Locate(self) ((iTMIMEGenerator*)slim_handle_locate((slim_handle)(self)))
#define TMIMEGenerator_Lock(self) ((iTMIMEGenerator*)slim_handle_lock((slim_handle)(self)))
#define TMIMEGenerator_Unlocate(self) slim_handle_unlocate((slim_handle)(self))
#define TMIMEGenerator_Unlock(self) slim_handle_unlock((slim_handle)(self))

/* getter */
#define iTMIMEGenerator_Class(self) (((iTMIMEGenerator*)(self))->fClass)
#define iTMIMEGenerator_ReciterClass(self) (((iTMIMEGenerator*)(self))->fReciterClass)
#define iTMIMEGenerator_ScriptorClass(self) (((iTMIMEGenerator*)(self))->fScriptorClass)
#define iTMIMEGenerator_Scriptor(self) (((iTMIMEGenerator*)(self))->fScriptor)
#define iTMIMEGenerator_Reciter(self) (((iTMIMEGenerator*)(self))->fReciter)
#define iTMIMEGenerator_IScriptor(self) (((iTMIMEGenerator*)(self))->fIScriptor)
#define iTMIMEGenerator_IReciter(self) (((iTMIMEGenerator*)(self))->fIReciter)
#define iTMIMEGenerator_MIMEData(self) iTMIMEReciter_MIMEData(iTMIMEGenerator_IReciter((iTMIMEGenerator*)(self)))
#define iTMIMEGenerator_Stream(self) iTMIMEScriptor_Stream(iTMIMEGenerator_IScriptor((iTMIMEGenerator*)(self)))
/* setter */
#define iTMIMEGenerator_SetClass(self,in_class) (((iTMIMEGenerator*)(self))->fClass=(in_class))
#define iTMIMEGenerator_SetReciterClass(self,in_class) (((iTMIMEGenerator*)(self))->fReciterClass=(in_class))
#define iTMIMEGenerator_SetScriptorClass(self,in_class) (((iTMIMEGenerator*)(self))->fScriptorClass=(in_class))
#define iTMIMEGenerator_SetScriptor(self,in_scriptor) (((iTMIMEGenerator*)(self))->fScriptor=(in_scriptor))
#define iTMIMEGenerator_SetIScriptor(self,in_iscr) (((iTMIMEGenerator*)(self))->fIScriptor=(in_iscr))
#define iTMIMEGenerator_SetReciter(self,in_reciter) (((iTMIMEGenerator*)(self))->fReciter=(in_reciter))
#define iTMIMEGenerator_SetIReciter(self,in_irec) (((iTMIMEGenerator*)(self))->fIReciter=(in_irec))
#define iTMIMEGenerator_SetMIMEData(self,in_mime) TMIMEReciter_SetMIMEData(iTMIMEGenerator_Reciter((self)),(in_mime))
#define iTMIMEGenerator_SetStream(self,in_stream) TMIMEScriptor_SetStream(iTMIMEGenerator_Scriptor((self)),(in_stream))

#define iTMIMEGenerator_LockScriptor(self) iTMIMEGenerator_SetIScriptor((self),TMIMEScriptor_Lock(iTMIMEGenerator_Scriptor((self))))
#define iTMIMEGenerator_LockReciter(self) {iTMIMEGenerator_SetIReciter((self),TMIMEReciter_Lock(iTMIMEGenerator_Reciter((self))));\
					     iTMIMEReciter_SetIGenerator(iTMIMEGenerator_IReciter((self)),(self));}
#define iTMIMEGenerator_UnlockScriptor(self) {iTMIMEGenerator_SetIScriptor((self),slim_nil);\
						TMIMEScriptor_Unlock(iTMIMEGenerator_Scriptor((self)));}
#define iTMIMEGenerator_UnlockReciter(self) {TMIMEReciter_Unlock(iTMIMEGenerator_Reciter((self)));\
					       iTMIMEReciter_SetIGenerator(iTMIMEGenerator_IReciter((self)),slim_nil); iTMIMEGenerator_SetIReciter((self),slim_nil);}

/* API */
TMIMEGenerator MIMEGenerator_New(TMIMEGeneratorClass *classe);
void TMIMEGenerator_Delete(TMIMEGenerator self) ;
slim_bool TMIMEGenerator_SetMIMEData(TMIMEGenerator self, TMIMEData in_data);
slim_bool TMIMEGenerator_SetStream(TMIMEGenerator self, THStream in_stream);
slim_int TMIMEGenerator_GetWrittenLength(TMIMEGenerator self);
slim_int TMIMEGenerator_Progress(TMIMEGenerator self);

/* enum */
enum {
  SLIM_MIMERECITER_STATE_UNREADY = 0,
  SLIM_MIMERECITER_STATE_START,
  SLIM_MIMERECITER_STATE_MIMEVERSION,
  SLIM_MIMERECITER_STATE_HEADER,
  SLIM_MIMERECITER_STATE_ENDHEADER,
  SLIM_MIMERECITER_STATE_BODY,
  SLIM_MIMERECITER_STATE_ENDBODY,
  SLIM_MIMERECITER_STATE_DONE,

  SLIM_MIMERECITER_STATES
};

SLIM_END_C_LINKAGE

#endif /* SLIM_MIME_MIMEGEN_H_PRIVATE */

