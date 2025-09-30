/*
	stream.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_NF_STREAM_H
#define SLIM_NF_STREAM_H

SLIM_BEGIN_C_LINKAGE

typedef struct TStream_ TStream;

typedef struct TStreamClass_ TStreamClass;
struct TStreamClass_ {
	slim_int (*fRead)(TStream *self, slim_byte *out_buf, slim_int in_buflen, slim_int *out_read_len);
	slim_int (*fWrite)(TStream *self, slim_byte *in_buf, slim_int in_buflen, slim_bool in_eof, slim_int *out_written_len);
	slim_int (*fSetWindowSize)(TStream *self, slim_int in_size, slim_bool in_read);
	/* NOTE: if the stream was on memory, changes are immedietely applied */
	slim_int (*fLockWindow)(TStream *self, slim_byte **out_ptr, slim_int *out_len, slim_bool *out_eof, slim_bool in_read);
	slim_int (*fUnlockWindow)(TStream *self, slim_bool in_sync, slim_int in_sync_off, slim_int in_sync_len, slim_bool in_read); /* in_sync* is ignored if in_read was true */
	slim_int (*fSeek)(TStream *self, slim_int in_off, slim_int in_type, slim_int *out_result_off, slim_bool in_read);
	slim_int (*fLength)(TStream *self);
	void (*fTidy)(TStream *self);
};	

struct TStream_ {
	TStreamClass *fClass;
	slim_int fFeatureFlag;
	slim_int fReadOff;
	slim_int fWriteOff;
	slim_bool fHasEOF;
};

SLIM_END_C_LINKAGE

#endif
