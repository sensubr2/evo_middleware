/*
	mimeasm.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_MIME_MIMEASM_H_PRIVATE
#define SLIM_MIME_MIMEASM_H_PRIVATE

SLIM_BEGIN_C_LINKAGE


  /* part */
slim_bool TMIMEParts_MovePart(TMIMEParts *self, slim_int in_from, slim_int in_to);

  /* body : */
    /* common */
slim_int TMIMEParts_GetBodyEncode(TMIMEParts *self, slim_int in_index);
void TMIMEParts_DeleteBody(TMIMEParts *self, slim_int in_index);
    /* getter : move to mime.h ? */
THStream TMIMEParts_GetBodyStream(TMIMEParts *self, slim_int in_index);
    /* setter */
slim_bool TMIMEParts_NewBodyStream(TMIMEParts *self, slim_int in_index, THStream in_stream, slim_int in_codec, slim_bool in_delegate);
slim_bool TMIMEParts_NewBodyPtr(TMIMEParts *self, slim_int in_index, slim_char *in_ptr, slim_int in_len, slim_int in_codec, slim_bool in_delegate);
slim_bool TMIMEParts_NewBodyVH(TMIMEParts *self, slim_int in_index, slim_vhandle in_v, slim_int in_len, slim_int in_codec, slim_bool in_delegate);
slim_bool TMIMEParts_NewBodyTS(TMIMEParts *self, slim_int in_index, TString in_str, slim_int in_codec, slim_bool in_delegate);
slim_bool TMIMEParts_NewBodyMIMEFrag(TMIMEParts *self, slim_int in_index, TMIMEFragment *in_frag, slim_bool in_delegate);

SLIM_END_C_LINKAGE

#endif /* SLIM_MIME_MIMEASM_H_PRIVATE */

