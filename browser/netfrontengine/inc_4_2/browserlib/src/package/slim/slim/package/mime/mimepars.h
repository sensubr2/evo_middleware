/*
	mimepars.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_MIME_MIMEPARS_H
#define SLIM_MIME_MIMEPARS_H

SLIM_BEGIN_C_LINKAGE

typedef struct iTMIMEParser_ iTMIMEParser, **TMIMEParser;
typedef struct TMIMEParserClass_ TMIMEParserClass;

/* Director */
struct TMIMEParserClass_ {
	slim_int fInstanceSize;
	slim_bool (*fInitialize)(iTMIMEParser *self, TMIMEDataClass *in_mimeclass);
    void            (*fFinalize)(iTMIMEParser *self);
    /* callbacks from reader */
    slim_bool       (*fNotMIMEData)(iTMIMEParser *self, slim_char *in_str, slim_int in_len);
    slim_bool       (*fNotifyVersion)(iTMIMEParser *self, slim_char *in_str, slim_int in_len);
    slim_bool       (*fFoundHeader)(iTMIMEParser *self);
    slim_bool       (*fNewHeaderSS)(iTMIMEParser *self, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len);
    slim_bool       (*fNewHeaderIS)(iTMIMEParser *self, slim_short in_name_reg, slim_short in_name_idx, slim_char *in_val, slim_int in_val_len);
    slim_bool       (*fNewHeaderII)(iTMIMEParser *self, slim_short in_name_reg, slim_short in_name_idx, slim_short in_val_reg, slim_short in_val_idx);
    slim_bool       (*fAppendHeaderValue)(iTMIMEParser *self, slim_char *in_val, slim_int in_len);
    slim_bool       (*fEndCurrentHeader)(iTMIMEParser *self);
    slim_bool       (*fEndHeader)(iTMIMEParser *self, slim_opaque inout_info);
    slim_int        (*fAppendBody)(iTMIMEParser *self, slim_byte *in_data, slim_int in_len);
    slim_bool       (*fEndCurrentPart)(iTMIMEParser *self, slim_opaque inout_info);
    /* judge */
    slim_bool       (*fJudgeSkipON)(iTMIMEParser *self); /* call in EndHeader */ 
    slim_bool       (*fJudgeSkipOFF)(iTMIMEParser *self); /* call in EndCurrentPart */
    /* progress */
    slim_int        (*fProgress)(iTMIMEParser *self);
};

#define SLIM_MIMEParser_MODE_DIGESTBODY       (0x00000100)
#define SLIM_MIMEParser_MODE_NOSRC            (0x00000200)
#define SLIM_MIMEParser_MODE_REFSRC           (0x00000400)
#define SLIM_MIMEParser_MODE_DIGESTALL        (SLIM_MIMEParser_MODE_DIGESTBODY | SLIM_MIMEParser_MODE_NOSRC)
#define SLIM_MIMEParser_MODEMASK              (0x00000F00)
#define SLIM_MIMEParser_MODESHIFT             (0)


/* API */
TMIMEParser   MIMEParser_New(TMIMEParserClass *classe, TMIMEDataClass *in_mimeclass, slim_int in_mode);
void            TMIMEParser_Delete(TMIMEParser self);
slim_int        TMIMEParser_State(TMIMEParser self);
slim_int  TMIMEParser_Progress(TMIMEParser self);
TMIMEData TMIMEParser_GetResult(TMIMEParser self); /* preempt it */
TMIMEData TMIMEParser_Result(TMIMEParser self); /* just introduce. NEVER take it off */
slim_bool TMIMEParser_GetMIMEParts(TMIMEParser self, TMIMEParts *out_parts); /* provides MIMEParts of current-result */

SLIM_END_C_LINKAGE

#endif /* SLIM_MIME_MIMEPARS_H */
