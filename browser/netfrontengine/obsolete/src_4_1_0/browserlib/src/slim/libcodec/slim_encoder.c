/*
	slim_encoder.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/libcodec.h>

#ifdef SLIM_CONFIG_USE_IMAGE_ENCODER

#define TImageEncoder_Lock(self)		((iTImageEncoder *)slim_handle_lock((slim_handle)(self)))
#define TImageEncoder_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TImageEncoder_Locate(self)		((iTImageEncoder *)slim_handle_locate((slim_handle)(self)))
#define TImageEncoder_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

/* TImageEncoder API */

SLIM_API TImageEncoder
ImageEncoder_New(void *in_class)
{
	TImageEncoderClass *classe;

	classe = (TImageEncoderClass *)in_class;

	SLIM_ASSERT(classe != slim_nil);
	SLIM_ASSERT(classe->fNewProc != slim_nil);

	return (*classe->fNewProc)(in_class);
}

SLIM_API slim_int
TImageEncoder_Progress(TImageEncoder self, TWWWImage in_image, 
				slim_byte *out_buf, slim_int in_max_len, slim_int *out_written_len, slim_int in_max_stay)
{
	TImageEncoderClass *classe;
	iTImageEncoder *iself;

	iself = TImageEncoder_Locate(self);
	classe = iself->fClass;
	TImageEncoder_Unlocate(self);

	SLIM_ASSERT(classe != slim_nil);
	SLIM_ASSERT(classe->fProgressProc != slim_nil);

	return (*classe->fProgressProc)(self, in_image, out_buf, in_max_len, out_written_len, in_max_stay);

}

SLIM_API void
TImageEncoder_Delete(TImageEncoder self)
{
	TImageEncoderClass *classe;
	iTImageEncoder *iself;

	iself = TImageEncoder_Locate(self);
	classe = iself->fClass;
	TImageEncoder_Unlocate(self);

	SLIM_ASSERT(classe != slim_nil);
	SLIM_ASSERT(classe->fDeleteProc != slim_nil);

	(*classe->fDeleteProc)(self);
}
#endif /* SLIM_CONFIG_USE_IMAGE_ENCODER */
