/*
	nmlmime.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_MIME_NMLMIME_H
#define SLIM_MIME_NMLMIME_H

SLIM_BEGIN_C_LINKAGE

typedef slim_bool (*NotMIMEDataCB)(slim_opaque receiver, slim_byte *in_data, slim_int in_len);

/* Parser API */
TMIMEParser     NormalMIMEParser_New(TMIMEDataClass *in_classe, slim_int in_mode);
void            TNormalMIMEParser_SetReceiver(TMIMEParser self, NotMIMEDataCB in_cb, slim_opaque in_receiver);

slim_bool       TNormalMIMEParser_PushData(TMIMEParser self, slim_byte *in_data, slim_int in_len, slim_bool in_eod); /* append src */
slim_bool       TNormalMIMEParser_Expand(TMIMEParser self, slim_byte *in_data, slim_int in_len, slim_bool in_eod); /* re-set src */
slim_int        TNormalMIMEParser_Progress(TMIMEParser self, slim_int *out_acceptable);

slim_int        TNormalMIMEParser_Deserialize(TMIMEParser self, slim_byte *in_data, slim_int in_len, slim_bool in_eod, slim_int *out_cons);

#define TNormalMIMEParser_Delete(self) TMIMEParser_Delete((self))
#define TNormalMIMEParser_GetResult(self) TMIMEParser_GetResult((self))
#define TNormalMIMEParser_Result(self) TMIMEParser_Result((self))

SLIM_END_C_LINKAGE

#endif /* SLIM_MIME_NMLMIME_H */
