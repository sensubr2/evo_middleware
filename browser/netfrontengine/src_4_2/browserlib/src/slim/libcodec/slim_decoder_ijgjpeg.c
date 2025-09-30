/*
	slim_decoder_ijgjpeg.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>

#ifdef SLIM_CONFIG_USE_JPEG

#include <setjmp.h>
#include <slim/private/ext/ijgjpeg/ijgjpeg.h>

/* macro */

#define SLIM_IJGJPEG_FLAG_NO_PROGRESSIVE	0x0001
#define SLIM_IJGJPEG_FLAG_DATA_EXHAUSTED	0x0002
#define SLIM_IJGJPEG_FLAG_SKIP_PROGRESSIVE	0x0004
#define SLIM_IJGJPEG_FLAG_PROGRESSIVE_DECODE	0x0008

#ifdef STB_PATCHES_229
#define MEMALIGN(x) memalign(16, (x))
#define MEMFREE(x) {if((x)){free((x));}}
#endif /*STB_PATCHES_229*/

/* type */

struct my_source_mgr_ {
	struct jpeg_source_mgr pub;
	void *fDecoder;
	JOCTET fBuf[SLIM_IJGJPEG_BUFSIZ];
};
typedef struct my_source_mgr_ my_source_mgr;

struct my_error_mgr_ {
	struct jpeg_error_mgr pub;
	jmp_buf fSetJmpBuf;
};
typedef struct my_error_mgr_ my_error_mgr;

struct TIJGJPEG {
	struct jpeg_decompress_struct fCInfo;
	my_error_mgr fJErr;
};

struct TIJGJPEGDecoder_ {
	iTImageDecoder fBase;
	TWWWImage fImage;
	slim_int fState;
	slim_int fFlag;
	slim_byte *fData;
	slim_int fWholeLen;
	slim_int fCurrentLen;
	slim_int fConsumedLen;
	slim_int fSkipLen;
	slim_int fPixmapType;
	struct TIJGJPEG *fIJG;
	JSAMPARRAY fOutBuf;
};
typedef struct TIJGJPEGDecoder_ TIJGJPEGDecoder;

/* function */

static void
slim_ijgjpeg_init_source(j_decompress_ptr cinfo)
{
}

static slim_int
slim_ijgjpeg_fill_input_buffer_x(j_decompress_ptr cinfo)
{
	my_source_mgr *src = (my_source_mgr *)cinfo->src;
	TIJGJPEGDecoder *self = src->fDecoder;
	slim_int bytes, this_len;
	JOCTET *buf;

	if (self->fFlag & SLIM_IJGJPEG_FLAG_DATA_EXHAUSTED)
		return SLIM_POLL_ERROR;
	if (self->fSkipLen > 0){
		if (self->fConsumedLen + self->fSkipLen >= self->fCurrentLen){
			if (self->fWholeLen >= 0 && self->fCurrentLen == self->fWholeLen)
				return SLIM_POLL_ERROR;
			return SLIM_POLL_SLEEP;
		}
		self->fConsumedLen += self->fSkipLen;
		self->fSkipLen = 0;
	}

	if (self->fCurrentLen <= self->fConsumedLen){
		if (self->fWholeLen >= 0 && self->fCurrentLen == self->fWholeLen){
			return SLIM_POLL_DONE;
		}else{
			return SLIM_POLL_SLEEP;
		}
	}

	buf = src->fBuf;
	bytes = SLIM_IJGJPEG_BUFSIZ;
	if (src->pub.bytes_in_buffer > 0){
		slim_memmove(buf, buf + (src->pub.next_input_byte - &src->fBuf[0]), src->pub.bytes_in_buffer);
		buf += src->pub.bytes_in_buffer; bytes -= src->pub.bytes_in_buffer;
		if (bytes <= 0)
			return SLIM_POLL_ERROR;
	}
	this_len = self->fCurrentLen - self->fConsumedLen;
	if (this_len > bytes)
		this_len = bytes;
	slim_memcpy(buf, self->fData + self->fConsumedLen, this_len);
	self->fConsumedLen += this_len;
	src->pub.next_input_byte = src->fBuf;
	src->pub.bytes_in_buffer = src->pub.bytes_in_buffer + this_len;
	return SLIM_POLL_DONE;
}

static boolean
slim_ijgjpeg_fill_input_buffer(j_decompress_ptr cinfo)
{
	my_source_mgr *src = (my_source_mgr *)cinfo->src;
	TIJGJPEGDecoder *self = src->fDecoder;

	if (self->fSkipLen == 0 && self->fCurrentLen <= self->fConsumedLen && self->fWholeLen >= 0
			&& self->fCurrentLen == self->fWholeLen){
		/* data exhausted */
		self->fFlag |= SLIM_IJGJPEG_FLAG_DATA_EXHAUSTED;
	}
	return FALSE;
}

static void
slim_ijgjpeg_skip_input_data(j_decompress_ptr cinfo, long num_bytes)
{
	my_source_mgr *src = (my_source_mgr *)cinfo->src;
	TIJGJPEGDecoder *self = src->fDecoder;

	if (num_bytes <= (long)src->pub.bytes_in_buffer){
		src->pub.next_input_byte += num_bytes;
		src->pub.bytes_in_buffer -= num_bytes;
	}else{
		num_bytes -= src->pub.bytes_in_buffer;
		if (self->fConsumedLen + num_bytes < self->fCurrentLen){
			self->fConsumedLen += num_bytes;
			src->pub.bytes_in_buffer = 0;
			slim_ijgjpeg_fill_input_buffer(cinfo);
		}else{
			self->fSkipLen = num_bytes - (self->fCurrentLen - self->fConsumedLen);
			self->fConsumedLen = self->fCurrentLen;
			src->pub.next_input_byte = src->fBuf;
			src->pub.bytes_in_buffer = 0;
		}
	}
}

static void
slim_ijgjpeg_term_source(j_decompress_ptr cinfo)
{
}

static void
slim_ijgjpeg_src(j_decompress_ptr cinfo, TIJGJPEGDecoder *in_decoder)
{
	my_source_mgr *src;

	if (cinfo->src == slim_nil){
		cinfo->src = (struct jpeg_source_mgr *)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_PERMANENT,
			sizeof(my_source_mgr));
	}
	src = (my_source_mgr *)cinfo->src;
	src->pub.init_source = slim_ijgjpeg_init_source;
	src->pub.fill_input_buffer = slim_ijgjpeg_fill_input_buffer;
	src->pub.skip_input_data = slim_ijgjpeg_skip_input_data;
	src->pub.resync_to_restart = jpeg_resync_to_restart;
	src->pub.term_source = slim_ijgjpeg_term_source;
	src->pub.bytes_in_buffer = 0;
	src->pub.next_input_byte = NULL;
	src->fDecoder = in_decoder;
}

static void
slim_ijgjpeg_error_exit(j_common_ptr cinfo)
{
	my_error_mgr *myerr = (my_error_mgr *)cinfo->err;
	longjmp(myerr->fSetJmpBuf, 1);
}

static slim_int
slim_ijgjpeg_get_screen_size(slim_byte *in_data, slim_int in_cur_len, slim_int *out_width, slim_int *out_height)
{
	slim_int skip_len, marker, pos = 0;

	*out_width = *out_height = 0;

	if (in_cur_len < 2)
		return SLIM_POLL_CONTINUE;
	if (in_data[0] != 0xFF || in_data[1] != 0xD8)
		return SLIM_POLL_ERROR;

	for (;;) {
		while (pos < in_cur_len && in_data[pos] != 0xFF)
			pos++;
		while (pos < in_cur_len && in_data[pos] == 0xFF)
			pos++;
		if (pos >= in_cur_len)
			return SLIM_POLL_CONTINUE;

		marker = in_data[pos++];
		if ((marker >= 0xD0 && marker <= 0xD9) || marker == 0x01) {
			/* parameterless marker */
			/*
				0x01: TEM (Temporary arithmetic coding)
				0xD0 - 0xD7: RST0 - RST8 (Restart interval termination)
				0xD8: SOI (Start of image)
				0xD9: EOI (End of image segment)
			*/
			if (marker == 0xD9) {
				/* no size information after EOI marker */
				break;
			}
		} else {
			if (marker == 0xDA) {
				/* 0xDA: SOS (Start of scan segment) */
				/* we assume there is no size information after SOS marker */
				break;
			}

			if (pos + 2 > in_cur_len)
				return SLIM_POLL_CONTINUE;
			skip_len = (in_data[pos] << 8) + in_data[pos+1];
			/* note: skip_len contain length itself (2bytes) */
			if (pos + skip_len > in_cur_len)
				return SLIM_POLL_CONTINUE;

			/* note: DNL marker may re-define width */
			/* note: SOF marker must precede DNL marker */
			switch (marker) {
			case 0xC0:	/* 0xC0: SOF0 (Start of frame type 0; Baseline, Huffman) */
			case 0xC1:	/* 0xC1: SOF1 (Start of frame type 1; Extended sequential, Huffman) */
			case 0xC2:	/* 0xC2: SOF2 (Start of frame type 2; Progressive, Huffman) */
			case 0xC9:	/* 0xC9: SOF9 (Start of frame type 9; Extended sequential, Arithmetic) */
			case 0xCA:	/* 0xCA: SOF10 (Start of frame type 10; Progressive, Arithmetic) */
				/*
					2 -- SOF parameter length (MSBF unsigned short)
					1 -- SOF data precision
					2 -- SOF number of lines (MSBF unsigned short)
					2 -- SOF line length (MSBF unsigned short)
					1 -- SOF number of components 
					...
				*/
				if (skip_len < 8)
					return SLIM_POLL_ERROR;	/* invalid SOF marker */
				*out_height = (in_data[pos+3] << 8) + in_data[pos+4];
				*out_width = (in_data[pos+5] << 8) + in_data[pos+6];	
				break;
			case 0xDC:	/* 0xDC: DNL (Define number of lines) */
				/*
					2 -- DNL parameter length (MSBF unsigned short)
					2 -- DNL line length (MSBF unsigned short)
				*/
				if (skip_len < 4)
					return SLIM_POLL_ERROR;	/* invalid DNL marker */
				*out_width = (in_data[pos+2] << 8) + in_data[pos+3];
				break;
			default:
				break;
			}
			pos += skip_len;
		}
	}

	if (*out_width <= 0 || *out_height <= 0)
		return SLIM_POLL_ERROR;	/* invalid data */
	return SLIM_POLL_DONE;
}

/* API */

static TImageDecoder
IJGJPEGDecoder_New(void *in_class)
{
	slim_handle h;
	TIJGJPEGDecoder *self;

	h = slim_handle_alloc(sizeof(TIJGJPEGDecoder));
	if (h == slim_nil)
		return slim_nil;
	self = slim_handle_lock(h);

	self->fBase.fClass = in_class;
	self->fState = 0;
	self->fFlag = 0;
	self->fConsumedLen = 0;
	self->fSkipLen = 0;
	self->fIJG = slim_nil;
	self->fPixmapType = SLIM_WWWPIXMAP_TYPE_UNKNOWN;

	slim_handle_unlock(h);
	return (TImageDecoder)h;
}

static void
slim_ijgjpeg_rewind_state(TIJGJPEGDecoder *self)
{
	self->fState = 0;
	self->fFlag = 0;
	self->fConsumedLen = 0;
	self->fSkipLen = 0;
	self->fIJG = slim_nil;
}

static void
IJGJPEGDecoder_Delete(TImageDecoder in_decoder)
{
	TIJGJPEGDecoder *self;
	struct jpeg_decompress_struct *cinfo;

	self = slim_handle_lock((slim_handle)in_decoder);
	if (self->fIJG){
		cinfo = &self->fIJG->fCInfo;
		((my_source_mgr *)cinfo->src)->fDecoder = self;
		jpeg_destroy_decompress(cinfo);
#ifdef STB_PATCHES_229
		MEMFREE(self->fIJG);
#else
		slim_memory_free(self->fIJG);
#endif
		self->fIJG = slim_nil;
	}
	slim_handle_unlock((slim_handle)in_decoder);
	slim_handle_free((slim_handle)in_decoder);
}

static slim_int
slim_ijgjpeg_calc_denom(slim_int in_output_width, slim_int in_output_height, slim_int in_org_width, slim_int in_org_height)
{
	if (in_output_width < 0 && in_output_height < 0)
		return 1;
	if (in_output_width * 8 <= in_org_width + 7 && in_output_height * 8 <= in_org_height + 7)
		return 8;
	if (in_output_width * 4 <= in_org_width + 3 && in_output_height * 4 <= in_org_height + 3)
		return 4;
	if (in_output_width * 2 <= in_org_width + 1 && in_output_height * 2 <= in_org_height + 1)
		return 2;
	return 1;
}

static slim_int
slim_ijgjpeg_decode(TIJGJPEGDecoder *self, slim_byte *in_data, slim_int in_cur_len, slim_int in_whole_len,
					slim_int in_output_width, slim_int in_output_height)
{
	struct jpeg_decompress_struct *cinfo;
	my_error_mgr *jerr;
	JSAMPARRAY buf;
	slim_int row_stride, err, lines, i, from;
	boolean ok;
	struct jpeg_decompress_struct *volatile v_cinfo;
	struct TIJGJPEG *volatile v_ijg;
	volatile struct TIJGJPEG **volatile v_ijg_p;
	slim_byte *p, *q, *pixel;
	TWWWPixelMap *pixmap;
	slim_bool corrupt_data;

	SLIM_PTR_UNINITIALIZE(cinfo);

	self->fData = in_data;
	self->fWholeLen = in_whole_len;
	self->fCurrentLen = in_cur_len;
	if (self->fIJG){
		cinfo = &self->fIJG->fCInfo;
		((my_source_mgr *)cinfo->src)->fDecoder = self;
	}

again:
	if (self->fState != 0){
		if (self->fIJG == slim_nil){
			if (self->fState == 5)
				return SLIM_POLL_DONE;
			return SLIM_POLL_ERROR;
		}
		cinfo = &self->fIJG->fCInfo;
		err = slim_ijgjpeg_fill_input_buffer_x(cinfo);
		if (err != SLIM_POLL_DONE){
			if (err == SLIM_POLL_ERROR){
				jpeg_destroy_decompress(cinfo);
#ifdef STB_PATCHES_229
				MEMFREE(self->fIJG);
#else
				slim_memory_free(self->fIJG);
#endif
				self->fIJG = slim_nil;
				if ((self->fFlag & (SLIM_IJGJPEG_FLAG_SKIP_PROGRESSIVE|SLIM_IJGJPEG_FLAG_PROGRESSIVE_DECODE)) ==
					SLIM_IJGJPEG_FLAG_SKIP_PROGRESSIVE) {
					slim_ijgjpeg_rewind_state(self);
					self->fFlag |= SLIM_IJGJPEG_FLAG_SKIP_PROGRESSIVE|SLIM_IJGJPEG_FLAG_PROGRESSIVE_DECODE;
					goto again;
				}
				return err;
			}
			return err;
		}
	}
	buf = self->fOutBuf;

	if (self->fState != 0){
		v_cinfo = &self->fIJG->fCInfo;
		v_ijg = self->fIJG;
		v_ijg_p = (volatile struct TIJGJPEG **volatile)&self->fIJG;
		if (setjmp(self->fIJG->fJErr.fSetJmpBuf)){
			corrupt_data = (v_cinfo->err->msg_code != JERR_OUT_OF_MEMORY);
			jpeg_destroy_decompress(v_cinfo);
#ifdef STB_PATCHES_229
			MEMFREE(v_ijg);
#else
			slim_memory_free(v_ijg); 
#endif
			*v_ijg_p = slim_nil;
			if (corrupt_data &&
				(self->fFlag & (SLIM_IJGJPEG_FLAG_SKIP_PROGRESSIVE|SLIM_IJGJPEG_FLAG_PROGRESSIVE_DECODE)) ==
				SLIM_IJGJPEG_FLAG_SKIP_PROGRESSIVE) {
				slim_ijgjpeg_rewind_state(self);
				self->fFlag |= SLIM_IJGJPEG_FLAG_SKIP_PROGRESSIVE|SLIM_IJGJPEG_FLAG_PROGRESSIVE_DECODE;
				goto again;
			}
			return SLIM_POLL_ERROR;
		}
	}

switch_again:
	switch (self->fState){
	case 0:
#ifdef STB_PATCHES_229
		self->fIJG =  MEMALIGN(sizeof(struct TIJGJPEG));
#else
		self->fIJG = slim_memory_alloc(sizeof(struct TIJGJPEG));
#endif
		if (self->fIJG == slim_nil)
			return SLIM_POLL_ERROR;
		cinfo = &self->fIJG->fCInfo;
		jerr = &self->fIJG->fJErr;
		cinfo->err = jpeg_std_error(&jerr->pub);
		jerr->pub.error_exit = slim_ijgjpeg_error_exit;
		v_cinfo = cinfo;
		v_ijg = self->fIJG;
		v_ijg_p = (volatile struct TIJGJPEG **volatile)&self->fIJG;
		if (setjmp(jerr->fSetJmpBuf)){
			jpeg_destroy_decompress(v_cinfo);
#ifdef STB_PATCHES_229
			MEMFREE(v_ijg);
#else
			slim_memory_free(v_ijg);
#endif			
			*v_ijg_p = slim_nil;
			return SLIM_POLL_ERROR;
		}
		jpeg_create_decompress(cinfo);
		slim_ijgjpeg_src(cinfo, self);
		self->fPixmapType = ((TIJGJPEGDecoderClass *)self->fBase.fClass)->fDecodePixmapType;
		self->fState = 1;
		goto again;
	case 1:
		err = jpeg_read_header(cinfo, TRUE);
		switch (err){
		case JPEG_HEADER_OK:
			break;
		case JPEG_SUSPENDED:
			return SLIM_POLL_CONTINUE;
		default:
			slim_ijgjpeg_error_exit((j_common_ptr)cinfo);
		}
		cinfo->out_color_space = JCS_RGB;
		cinfo->out_color_components = 3;
		cinfo->output_components = 3;

		if (((TIJGJPEGDecoderClass *)self->fBase.fClass)->fDctMethod == SLIM_IJGJPEG_DCTMETHOD_IFAST) {
			cinfo->dct_method = JDCT_IFAST;
		} else {
			cinfo->dct_method = JDCT_ISLOW;
		}

		if (((TIJGJPEGDecoderClass *)self->fBase.fClass)->fDoFancyUpsampling) {
			cinfo->do_fancy_upsampling = TRUE;
		} else {
			cinfo->do_fancy_upsampling = FALSE;
		}

		if (jpeg_has_multiple_scans(cinfo)) {
			if ((self->fFlag & (SLIM_IJGJPEG_FLAG_SKIP_PROGRESSIVE|SLIM_IJGJPEG_FLAG_PROGRESSIVE_DECODE)) ||
				(!(self->fFlag & SLIM_IJGJPEG_FLAG_NO_PROGRESSIVE) && (in_whole_len < 0 || in_cur_len != in_whole_len))) {
				cinfo->buffered_image = TRUE;
				self->fFlag |= SLIM_IJGJPEG_FLAG_PROGRESSIVE_DECODE;
			} else {
				self->fFlag |= SLIM_IJGJPEG_FLAG_SKIP_PROGRESSIVE;
			}
		}
		self->fState = 2;
		/* through */
	case 2:
		cinfo->scale_num = 1;
		cinfo->scale_denom = slim_ijgjpeg_calc_denom(
			in_output_width, in_output_height, cinfo->image_width, cinfo->image_height);
		ok = jpeg_start_decompress(cinfo);
		if (!ok)
			return SLIM_POLL_CONTINUE;
		if (!TWWWImage_AppendFirstFrame2(self->fImage, self->fPixmapType,
				cinfo->output_width, cinfo->output_height))
			return SLIM_POLL_ERROR;
		TWWWImage_Locate(self->fImage)->fLoops = -2;	/* no animation */
		TWWWImage_Unlocate(self->fImage);
		row_stride = cinfo->output_width * 4;
		buf = (*cinfo->mem->alloc_sarray)((j_common_ptr)cinfo, JPOOL_IMAGE, row_stride, 1);
		self->fOutBuf = buf;
		if (cinfo->buffered_image){
			self->fState = 6;
			/* through */
		}else{
			self->fState = 3;
			goto switch_again;
		}
	case 6:
		ok = jpeg_start_output(cinfo, cinfo->input_scan_number);
		if (!ok)
			return SLIM_POLL_CONTINUE;
		self->fState = 7;
		/* through */
	case 3:
	case 7:
		pixmap = TWWWImage_LockPixelMap(self->fImage, 0);
		pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);
		from = cinfo->output_scanline;
		if (pixmap->fDirtyLines == 0)
			pixmap->fDirtyLineStart = from;
		switch (self->fPixmapType) {
		case SLIM_WWWPIXMAP_RGB32:
			pixel += cinfo->output_scanline * SLIM_ROUNDUP_P2(cinfo->output_width * 4, SLIM_WWWPIXMAP_SCANLINEALIGN);
			break;
#ifdef ASE_SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS
		case SLIM_WWWPIXMAP_RGB16:
		case SLIM_WWWPIXMAP_ARGB16:
			pixel += cinfo->output_scanline * SLIM_ROUNDUP_P2(cinfo->output_width * 2, SLIM_WWWPIXMAP_SCANLINEALIGN);
			break;
#endif
		default:
			/* Not supported */
			SLIM_ASSERT(slim_false);
			break;
		}
		while (cinfo->output_scanline < cinfo->output_height){
			lines = jpeg_read_scanlines(cinfo, buf, 1);
			if (lines == 0){
				lines = cinfo->output_scanline - from;
				pixmap->fDirtyLines += lines;
				if (pixmap->fValidLines < cinfo->output_scanline)
					pixmap->fValidLines = cinfo->output_scanline;
				TWWWPixelMap_UnlockPixel(pixmap);
				TWWWImage_UnlockPixelMap(self->fImage, 0);
				return SLIM_POLL_CONTINUE;
			}
			p = buf[0];
			q = pixel;
			switch (self->fPixmapType) {
			case SLIM_WWWPIXMAP_RGB32:
				for (i = 0; i < cinfo->output_width; i++){
					SLIM_POKE_32_NE_AL(q, SLIM_COLOR_RGB(p[0], p[1], p[2]));
					p += 3; q += 4;
				}
				pixel += SLIM_ROUNDUP_P2(cinfo->output_width * 4, SLIM_WWWPIXMAP_SCANLINEALIGN);
				break;
#ifdef ASE_SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS
			case SLIM_WWWPIXMAP_RGB16:
				for (i = 0; i < cinfo->output_width; i++){
					slim_int c = (p[0] << 8) & 0xf800 | (p[1] << 3) & 0x07e0 | (p[2] >> 3) & 0x1f;
					SLIM_POKE_16_NE_AL(q, c);
					p += 3; q += 2;
				}
				pixel += SLIM_ROUNDUP_P2(cinfo->output_width * 2, SLIM_WWWPIXMAP_SCANLINEALIGN);
				break;
			case SLIM_WWWPIXMAP_ARGB16:
				for (i = 0; i < cinfo->output_width; i++){
					slim_int c = (p[0] << 7) & 0x7c00 | (p[1] << 2) & 0x03e0 | (p[2] >> 3) & 0x1f;
					SLIM_POKE_16_NE_AL(q, c);
					p += 3; q += 2;
				}
				pixel += SLIM_ROUNDUP_P2(cinfo->output_width * 2, SLIM_WWWPIXMAP_SCANLINEALIGN);
				break;
#endif
			default:
				/* Not supported */
				SLIM_ASSERT(slim_false);
				break;
			}
		}
		pixmap->fDirtyLines += cinfo->output_scanline - from;
		if (pixmap->fValidLines < cinfo->output_scanline)
			pixmap->fValidLines = cinfo->output_scanline;
		TWWWPixelMap_UnlockPixel(pixmap);
		TWWWImage_UnlockPixelMap(self->fImage, 0);
		if (self->fState == 3){
			self->fState = 4;
			goto switch_again;
		}else{
			SLIM_ASSERT(self->fState == 7);
			self->fState = 8;
			/* through */
		}
	case 8:
		ok = jpeg_finish_output(cinfo);
		if (!ok)
			return SLIM_POLL_CONTINUE;
		if (jpeg_input_complete(cinfo)){
			self->fState = 4;
			/* through */
		}else{
			self->fState = 6;
			goto switch_again;
		}
	case 4:
		ok = jpeg_finish_decompress(cinfo);
		if (!ok)
			return SLIM_POLL_CONTINUE;
		self->fState = 5;
		/* through */
	case 5:
		jpeg_destroy_decompress(cinfo);
#ifdef STB_PATCHES_229
		MEMFREE(self->fIJG);
#else
		slim_memory_free(self->fIJG); 
#endif
		self->fIJG = slim_nil;
		return SLIM_POLL_DONE | SLIM_DECODER_SIGFRAMEBITS;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_POLL_ERROR;
	}
}

static slim_int
IJGJPEGDecoder_Progress(TImageDecoder in_decoder, TWWWImage in_image,
	slim_byte *in_buf, slim_int in_cur_len, slim_int in_whole_len,
	slim_int in_output_width, slim_int in_output_height)
{
	TIJGJPEGDecoder *self;
	slim_int poll;
	iTWWWImage *image;
	TWWWPixelMap *pixmap;

	self = slim_handle_lock((slim_handle)in_decoder);
	self->fImage = in_image;
	poll = slim_ijgjpeg_decode(self, in_buf, in_cur_len, in_whole_len, in_output_width, in_output_height);
	if (poll & SLIM_POLL_DONEBIT){
		image = TWWWImage_Locate(in_image);
		SLIM_ASSERT(image->fFrames == 0 || image->fFrames == 1);
		if (image->fFrames == 1){
			pixmap = TWWWImage_LockPixelMap(in_image, 0);
			pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
			TWWWImage_UnlockPixelMap(in_image, 0);
		}
		TWWWImage_Unlocate(in_image);
	}
	slim_handle_unlock((slim_handle)in_decoder);
	if (poll == SLIM_POLL_CONTINUE &&
		self->fCurrentLen <= self->fConsumedLen &&
		self->fCurrentLen < self->fWholeLen)
		return SLIM_POLL_SLEEP;
	return poll;
}

static slim_int
IJGJPEGDecoder_GetSize(void *in_buf, slim_int in_cur_len, slim_int in_whole_len,
	slim_int in_output_width, slim_int in_output_height, slim_int *out_width, slim_int *out_height)
{
	slim_int poll, denom;

	poll = slim_ijgjpeg_get_screen_size((slim_byte*)in_buf, in_cur_len, out_width, out_height);
	if (poll == SLIM_POLL_CONTINUE && in_whole_len >= 0 && in_cur_len == in_whole_len)
		poll = SLIM_POLL_ERROR;
	if (poll != SLIM_POLL_DONE)
		return poll;

	denom = slim_ijgjpeg_calc_denom(in_output_width, in_output_height, *out_width, *out_height);
	if (denom != 1) {
		*out_width = (*out_width + denom - 1) / denom;
		*out_height = (*out_height + denom - 1) / denom;
	}
	return SLIM_POLL_DONE;
}

static slim_int
IJGJPEGDecoder_SetClipRect(TImageDecoder in_decoder, TRect *in_clip_rect)
{
	return SLIM_E_GENERIC;
}

static void
IJGJPEGDecoder_TidyFrame(TImageDecoder in_decoder, TWWWImage in_image, slim_int in_frame)
{
	TWWWImage_TidyFrame(in_image, in_frame);
}

/* API */

SLIM_API void
IJGJPEGDecoder_Initialize(TIJGJPEGDecoderClass *in_class)
{
	in_class->fBase.fGetSizeProc = IJGJPEGDecoder_GetSize;
	in_class->fBase.fNewProc = IJGJPEGDecoder_New;
	in_class->fBase.fDeleteProc = IJGJPEGDecoder_Delete;
	in_class->fBase.fProgressProc = IJGJPEGDecoder_Progress;
	in_class->fBase.fSetClipRectProc = IJGJPEGDecoder_SetClipRect;
	in_class->fBase.fTidyFrameProc = IJGJPEGDecoder_TidyFrame;
	in_class->fDecodePixmapType = SLIM_WWWPIXMAP_RGB32;
	in_class->fDctMethod = SLIM_IJGJPEG_DCTMETHOD_IFAST;
	in_class->fDoFancyUpsampling = slim_false;
}

SLIM_API void
IJGJPEGDecoder_Finalize(TIJGJPEGDecoderClass *in_class)
{
}

SLIM_API void
IJGJPEGDecoder_SetDctMethod(TIJGJPEGDecoderClass *in_class, slim_int in_dct_method)
{
	in_class->fDctMethod = in_dct_method;
}

SLIM_API void
IJGJPEGDecoder_DoFancyUpsampling(TIJGJPEGDecoderClass *in_class, slim_bool in_do_fancy_upsampling)
{
	in_class->fDoFancyUpsampling = in_do_fancy_upsampling;
}

#endif /* SLIM_CONFIG_USE_JPEG */
