/*
	mimeasm.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_MIME_MIMEASM_H
#define SLIM_MIME_MIMEASM_H

SLIM_BEGIN_C_LINKAGE

  /* root */
SLIM_API slim_bool TMIMEData_AddRoot(TMIMEData self);
void TMIMEData_DeleteRoot(TMIMEData self);

  /* part */
SLIM_API slim_int TMIMEParts_AddPart(TMIMEParts *self);
void TMIMEParts_DeletePart(TMIMEParts *self, slim_int in_index);

  /* header */
SLIM_API slim_int TMIMEHeaders_AddHeaderSS(TMIMEHeaders *self, slim_char *in_name, slim_int in_namelen, slim_char *in_val, slim_int in_vallen, slim_int in_chset);
SLIM_API slim_int TMIMEHeaders_AddHeaderIS(TMIMEHeaders *self, slim_int in_name_reg, slim_int in_name_id, slim_char *in_val, slim_int in_vallen, slim_int in_chset);
SLIM_API slim_int TMIMEHeaders_AddHeaderII(TMIMEHeaders *self, slim_int in_name_reg, slim_int in_name_id, slim_int in_val_reg, slim_int in_val_id);
slim_bool TMIMEHeaders_SetHeaderValueSS(TMIMEHeaders *self, slim_int in_index, slim_char *in_val, slim_int in_vallen, slim_int in_chset);
slim_bool TMIMEHeaders_SetHeaderValueSpecID(TMIMEHeaders *self, slim_int in_index, slim_int in_reg, slim_int in_id);

void TMIMEHeaders_DeleteHeader(TMIMEHeaders *self, slim_int in_index);
#define TMIMEHeaders_MoveHeader(self,in_from,in_to) TMIMEParts_MovePart((self),(in_from),(in_to))

  /* parameter */
#define TMIMEParams_AddParamSS(self,in_name,in_namelen,in_val,in_vallen,in_charset) TMIMEHeaders_AddHeaderSS((self),(in_name),(in_namelen),(in_val),(in_vallen),(in_charset))
#define TMIMEParams_AddParamIS(self,in_name_reg,in_name_id,in_val,in_vallen,in_charset) TMIMEHeaders_AddHeaderIS((self),(in_name_reg),(in_name_id),(in_val),(in_vallen),(in_charset))
#define TMIMEParams_AddParamII(self,in_name_reg,in_name_id,in_val_reg,in_val_id) TMIMEHeaders_AddHeaderII((self),(in_name_reg),(in_name_id),(in_val_reg),(in_val_id))
#define TMIMEParams_SetParamValueSS(self,in_index,in_val,in_vallen,in_charset) TMIMEHeaders_SetHeaderValueSS((self),(in_index),(in_val),(in_vallen),(in_charset))
#define TMIMEParams_SetParamValueSpecID(self,in_index,in_val_reg,in_val_id) TMIMEHeaders_SetHeaderValueSpecID((self),(in_index),(in_val_reg),(in_val_id))
void TMIMEParams_DeleteParam(TMIMEParams *self, slim_int in_index);
#define TMIMEParams_MoveParam(self,in_from,in_to) TMIMEHeaders_MovePart((self),(in_from),(in_to))

  /* body */
SLIM_API slim_bool TMIMEParts_NewBodySS(TMIMEParts *self, slim_int in_index, slim_char *in_data, slim_int in_len, slim_int in_codec, slim_bool in_dup);

SLIM_END_C_LINKAGE

#endif /* SLIM_MIME_MIMEASM_H */

