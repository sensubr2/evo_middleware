/*
	push.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PUSH_H_PRIVATE
#define SLIM_PUSH_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#define iTWAPReader_LockContent(iself) ((slim_char*)slim_vhandle_lock(iself->fContent))
#define iTWAPReader_UnlockContent(iself) (slim_vhandle_unlock(iself->fContent))
#define TWAPReader_LockContent(self) ((slim_char*)slim_vhandle_lock(slim_handle_peek_vhandle((self), SLIM_OFFSETOF(iTWAPReader, fContent))))
#define TWAPReader_UnlockContent(self) (slim_vhandle_unlock(slim_handle_peek_vhandle((self), SLIM_OFFSETOF(iTWAPReader, fContent))))
#define TWAPReader_ContentLen(self) (slim_handle_peek_int((self),SLIM_OFFSETOF(iTWAPReader, fLen)))
#define TWAPReader_HandlerID(self) (slim_handle_peek_int((self), SLIM_OFFSETOF(iTWAPReader, fHandlerID)))
#define TWAPReader_ContentCharset(self) (slim_handle_peek_int((self), SLIM_OFFSETOF(iTWAPReader, fCharset)))
#define TWAPReader_ContentParam(self) ((TFixedString)slim_handle_peek_handle((self), SLIM_OFFSETOF(iTWAPReader, fParam)))




SLIM_END_C_LINKAGE


#endif
