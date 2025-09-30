/*
	slim_decoder_wbmp.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>

#ifdef SLIM_CONFIG_USE_WBMP

#define SLIM_WBMP_MAX_WH 1024

/* helper functions */

#define contentSize(self) ((self)->fBytesPerLine * (self)->fHeight)
#define wholeSize(self) ((self)->fHeaderSize + contentSize(self))
#define getPixmap(self,buf) (((slim_byte *)(buf)) + (self)->fHeaderSize)
#define getPixel(self, buf, x, y) ( *(slim_byte *)(getPixmap((self),(buf))+(self)->fBytesPerLine*(y)+((x)/8)) & (0x80>>((x)%8)) )
#define calcBpl(width) ((width)/8 + ((width)%8 ? 1:0))

/* decoder class */


static slim_int
TWBMPDecoder_ReadHeader(TWBMPDecoder *self, slim_byte *buf, slim_int cur_len, slim_int whole_len )
{
	slim_int bytecount, remain;

	if (cur_len < 4){
		goto too_short;
	}

	if( buf[0] != 0 ){
		/* support only type 0 */
		return SLIM_POLL_ERROR;
	}

	if( buf[1] != 0 ){
		/* fixed header must be 0 */
		return SLIM_POLL_ERROR;
	}

	buf += 2;
	remain = cur_len - 2;
	self->fHeaderSize = 2;

	bytecount = slim_read_multibyteinteger(buf, remain, &self->fWidth);
	if(bytecount < 0){
		self->fWidth = 0;
		goto too_short;
	}

	buf += bytecount;
	remain -= bytecount;
	self->fHeaderSize += bytecount;

	bytecount = slim_read_multibyteinteger(buf, remain, &self->fHeight);
	if( bytecount < 0 ){
		self->fHeight = 0;
		goto too_short;
	}

	self->fHeaderSize += bytecount;

	if (self->fWidth == 0 || self->fHeight == 0)
		return SLIM_POLL_ERROR;
#if 0
	if(self->fWidth > SLIM_WBMP_MAX_WH || self->fHeight > SLIM_WBMP_MAX_WH )
		return SLIM_POLL_ERROR;
#endif
	self->fBytesPerLine = calcBpl(self->fWidth);

	return SLIM_POLL_DONE;

too_short:
	if(cur_len == whole_len)
		return SLIM_POLL_ERROR;
	return SLIM_POLL_SLEEP;
}

static void
TWBMPDecoder_WritePixmap(TWBMPDecoder *self, slim_byte *in_buf, slim_int in_buf_len, TWWWPixelMap *inout_pixmap)
{
	TColor *pixel;
	slim_int x, y, ix, iy, height, width;
	slim_int write_height, cur_height, i_cur_height, out_height, out_width;

	SLIM_INT_UNINITIALIZE(x);

	write_height = ((in_buf_len - self->fHeaderSize)/self->fBytesPerLine);
	if(write_height > self->fHeight)
		write_height = self->fHeight; /* buf size error */
	if(write_height == self->fCurHeight)
		return;

	height = self->fHeight;
	width = self->fWidth;
	out_height = self->fOutputHeight;
	out_width = self->fOutputWidth;
	iy = cur_height = self->fCurHeight;
	i_cur_height = cur_height * out_height / height;
	pixel = TWWWPixelMap_LockPixel(inout_pixmap, slim_nil, slim_nil);
	if ((out_width != width) || (out_height != height)) {
		for(y = iy * height / out_height ; y < write_height; y = ++iy * height / out_height){
			for(x = ix = 0; x < width; x = ++ix * width / out_width){
				pixel[iy * out_width + ix] =
					getPixel(self, in_buf, x, y) ?
					SLIM_COLOR_RGB(0xff, 0xff, 0xff):
					SLIM_COLOR_RGB(0,0,0);
			}
		}
	} else {
		SLIM_ASSERT(write_height > cur_height);
		for(y = cur_height; y < write_height; y++){
			for(x = 0; x < width; x++){
				pixel[y * out_width + x] =
					getPixel(self, in_buf, x, y) ?
						SLIM_COLOR_RGB(0xff, 0xff, 0xff):
						SLIM_COLOR_RGB(0,0,0);
			}
		}
		iy = y;
	}
	TWWWPixelMap_UnlockPixel(inout_pixmap);
	inout_pixmap->fValidLines = iy;
	if(inout_pixmap->fDirtyLines == 0){
		inout_pixmap->fDirtyLineStart = i_cur_height;
		inout_pixmap->fDirtyLines = iy - i_cur_height;
	}else{
		inout_pixmap->fDirtyLines += iy - i_cur_height;
	}
	self->fCurHeight = iy;
}

/* ImageDecoder member */

static slim_int
WBMPDecoder_GetSize(void *in_buf, slim_int in_cur_len, slim_int in_whole_len,
	slim_int in_output_width, slim_int in_output_height, slim_int *out_width, slim_int *out_height)
{
	TWBMPDecoder dummy;
	slim_int poll;

	poll = TWBMPDecoder_ReadHeader(&dummy, in_buf, in_cur_len, in_whole_len);
	if( poll != SLIM_POLL_DONE){
		if (poll == SLIM_POLL_ERROR)
			return SLIM_POLL_ERROR;
		else
			return SLIM_POLL_CONTINUE;
	}

	slim_decoder_calc_scale(&dummy.fWidth, &dummy.fHeight, in_output_width, in_output_height);

	*out_width = dummy.fWidth;
	*out_height = dummy.fHeight;

	return SLIM_POLL_DONE;
}

static TImageDecoder
WBMPDecoder_New(void *in_class)
{
	slim_handle h;
	TWBMPDecoder *self;

	h = slim_handle_alloc(sizeof(TWBMPDecoder));

	if (h == slim_nil)
		return slim_nil;

	self = slim_handle_lock(h);
	self->fBase.fClass = in_class;
	self->fWidth = 0;
	self->fHeight = 0;
	self->fOutputWidth = -2;
	self->fOutputHeight = -2;
	self->fBytesPerLine = 0;
	self->fHeaderSize = 0;
	self->fCurHeight = 0;

	slim_handle_unlock(h);
	return (TImageDecoder)h;
}

static void
TWBMPDecoder_Delete(TImageDecoder in_decoder)
{
	slim_handle_free((slim_handle)in_decoder);
}

static slim_int
TWBMPDecoder_Progress(TImageDecoder in_decoder, TWWWImage in_image,
	slim_byte *in_buf, slim_int in_cur_len, slim_int in_whole_len,
	slim_int in_output_width, slim_int in_output_height)
{
	TWBMPDecoder *self;
	slim_int poll;
	iTWWWImage *image;
	TWWWPixelMap *pixmap;

	self = slim_handle_lock((slim_handle)in_decoder);

	if(self->fHeight == self->fCurHeight && self->fHeight != 0){/* done */
		poll = SLIM_POLL_DONE | SLIM_DECODER_SIGFRAMEBITS;
		goto exit;
	}

	if( !self->fWidth || !self->fHeight ){
		slim_int ret, w, h;
		ret = TWBMPDecoder_ReadHeader(self, in_buf, in_cur_len, in_whole_len );

		if( ret != SLIM_POLL_DONE ){
			poll = ret;
			goto exit;
		}
		
		if( self->fOutputWidth == -2 && in_output_width >= -1 )
			self->fOutputWidth = in_output_width;
		if( self->fOutputHeight == -2 && in_output_height >= -1 )
			self->fOutputHeight = in_output_height;

		w = self->fWidth; h = self->fHeight;
		slim_decoder_calc_scale(&w, &h, self->fOutputWidth, self->fOutputHeight);
		self->fOutputHeight = h; self->fOutputWidth = w;

		if( !TWWWImage_AppendFirstFrame(in_image, SLIM_WWWIMAGE_SRC_RGB32, self->fOutputWidth, self->fOutputHeight) ){
			poll = SLIM_POLL_ERROR;
			goto exit;
		}
		image = TWWWImage_Locate(in_image);
		pixmap = TWWWImage_LockPixelMap(in_image, 0);
		image->fLoops = -2;
		pixmap->fDirtyLineStart = 0;
		TWWWImage_UnlockPixelMap(in_image, 0);
		TWWWImage_Unlocate(in_image);
	}

	image = TWWWImage_Lock(in_image);
	pixmap = TWWWImage_LockPixelMap(in_image, 0);
	TWBMPDecoder_WritePixmap(self, in_buf, in_cur_len, pixmap);
	if(self->fHeight == self->fCurHeight){/* done */
		poll = SLIM_POLL_DONE | SLIM_DECODER_SIGFRAMEBITS;
	}else if(in_cur_len == in_whole_len){/* abort */
		poll = SLIM_POLL_ERROR;
	}else{/* sleep */
		poll = SLIM_POLL_SLEEP;
	}
	if(poll & SLIM_POLL_DONEBIT){
		pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	}
	TWWWImage_UnlockPixelMap(in_image, 0);
	TWWWImage_Unlock(in_image);

exit:
	if(in_cur_len == in_whole_len && poll == SLIM_POLL_SLEEP)
		poll = SLIM_POLL_ERROR;
	slim_handle_unlock((slim_handle)in_decoder);
	return poll;
}

static slim_int
TWBMPDecoder_SetClipRect(TImageDecoder in_decoder, TRect *in_clip_rect)
{
	return SLIM_E_GENERIC;
}

static void
TWBMPDecoder_TidyFrame(TImageDecoder in_decoder, TWWWImage in_image, slim_int in_frame)
{
	TWWWImage_TidyFrame(in_image, in_frame);
}

/* Initialize/Finalize */

SLIM_API void
WBMPDecoder_Initialize(TWBMPDecoderClass *in_class)
{
	in_class->fBase.fGetSizeProc = WBMPDecoder_GetSize;
	in_class->fBase.fNewProc = WBMPDecoder_New;
	in_class->fBase.fDeleteProc = TWBMPDecoder_Delete;
	in_class->fBase.fProgressProc = TWBMPDecoder_Progress;
	in_class->fBase.fSetClipRectProc = TWBMPDecoder_SetClipRect;
	in_class->fBase.fTidyFrameProc = TWBMPDecoder_TidyFrame;
}

SLIM_API void
WBMPDecoder_Finalize(TWBMPDecoderClass *in_class)
{
}

#endif /* SLIM_CONFIG_USE_WBMP */
