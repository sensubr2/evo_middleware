/*
	slim_decoder_ico.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>

#ifdef SLIM_CONFIG_USE_ICO

/* configuration */

#ifndef SLIM_CONFIG_ICO_NOINLINING
#define SLIM_CONFIG_ICO_INLINING
#endif

/* macro */

enum {
	SLIM_ICO_STATE_Header,
	SLIM_ICO_STATE_Entries,
	SLIM_ICO_STATE_InfoHeader,
	SLIM_ICO_STATE_CLUT,
	SLIM_ICO_STATE_PreImage,
	SLIM_ICO_STATE_XORImage1,
	SLIM_ICO_STATE_XORImage4,
	SLIM_ICO_STATE_XORImage8,
	SLIM_ICO_STATE_XORImage24,
	SLIM_ICO_STATE_XORImage32,
	SLIM_ICO_STATE_ANDImage,
	SLIM_ICO_STATE_FINISHED,
	SLIM_ICO_STATES
};

#define SLIM_ICO_SIZE_HEADER  6
#define SLIM_ICO_SIZE_ENTRY  16
#define SLIM_ICO_SIZE_INFOHEADER  40

/* prototype */

#ifndef SLIM_CONFIG_ICO_INLINING

static slim_bool TICODecoder_DataAvail(TICODecoder *self, slim_int in_wanted);
static slim_int TICODecoder_ConsumeData(TICODecoder *self, slim_int in_len);

#endif

/* function(static) */

#ifdef SLIM_CONFIG_ICO_INLINING

#define TICODecoder_DataAvail(self, in_wanted)	\
	((in_wanted) <= (self)->fDataTail - (self)->fDataNext)

#else

static slim_bool
TICODecoder_DataAvail(TICODecoder *self, slim_int in_wanted)
{
	SLIM_ASSERT(in_wanted >= 0);
	return in_wanted <= self->fDataTail - self->fDataNext;
}

#endif

#ifdef SLIM_CONFIG_ICO_INLINING

#define TICODecoder_ConsumeData(self, in_len)	\
	((self)->fDataNext += (in_len), SLIM_POLL_CONTINUE)

#define TICODecoder_NextState(self, consume, state)	\
	((self)->fState = (state), TICODecoder_ConsumeData(self, (consume)))

#else

static slim_int
TICODecoder_ConsumeData(TICODecoder *self, slim_int in_len)
{
	SLIM_ASSERT(in_len >= 0);
	self->fDataNext += in_len;
	SLIM_ASSERT(self->fDataTail - self->fDataNext >= 0);
	return SLIM_POLL_CONTINUE;
 }

static slim_int
TICODecoder_NextState(TICODecoder *self, slim_int consume, slim_int state)
{
	SLIM_ASSERT(state >= 0);
	self->fState = state;
	return TICODecoder_ConsumeData(self, consume);
}
#endif

static slim_int
TICODecoder_GetByte(TICODecoder *self, slim_byte *out_char)
{
	SLIM_ASSERT(self);

	if (!TICODecoder_DataAvail(self, 1))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	*out_char = *(self->fDataNext);

	TICODecoder_ConsumeData(self, 1);
	return SLIM_POLL_CONTINUE;
}

static slim_int
TICODecoder_ScanHeaderBlock(TICODecoder *self)
{
	slim_byte *p;

	p = self->fDataNext;	/* top of ICOFILEHEADER */

	if (!TICODecoder_DataAvail(self, SLIM_ICO_SIZE_HEADER))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	if (slim_memcmp(p, SLIM_T("\000\000\001\000"), 4) != 0)
		return SLIM_POLL_ERROR;

	/* number of Icons in this file */
	self->fCount = SLIM_PEEK_16_LE_UA(&p[4]);
	if (self->fCount < 1)
		return SLIM_POLL_ERROR;

	return TICODecoder_NextState(self, SLIM_ICO_SIZE_HEADER, SLIM_ICO_STATE_Entries);
}

static slim_int
TICODecoder_ScanEntries(TICODecoder *self)
{
	slim_byte *p;
	slim_int width, height;
	slim_int i, count = self->fCount, offset, entries_size;

	SLIM_ASSERT(count >= 1);

	SLIM_INT_UNINITIALIZE(width);
	SLIM_INT_UNINITIALIZE(height);
	p = self->fDataNext;	/* top of Entries */

	entries_size = count * SLIM_ICO_SIZE_ENTRY;
	if (!TICODecoder_DataAvail(self, entries_size))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	/* Note: Should we use size in InfoHeader, not Entries? */
	for (i = 0; i < count; i++) {
		/* width, height */
		width = (slim_int)p[0];
		height = (slim_int)p[1];
		/* search for a 16x16 icon */
		if ((width == 16) && (height == 16))
			break;
		p += SLIM_ICO_SIZE_ENTRY;
	}
	if (i == count) {
		/* use the first icon if no 16x16 icon was found */
		p = self->fDataNext;
		width = (slim_int)p[0];
		height = (slim_int)p[1];
	}
	self->fWidth = width;
	self->fHeight = height;

	/* file offset, where the first InfoHeader starts */
	offset = SLIM_PEEK_32_LE_UA(&p[12]);
	if (offset < (SLIM_ICO_SIZE_HEADER + entries_size))
		return SLIM_POLL_ERROR;
	self->fOffBits = self->fDataStart + offset;

	return TICODecoder_NextState(self, entries_size, SLIM_ICO_STATE_InfoHeader);
}

static slim_int
TICODecoder_ScanInfoHeader(TICODecoder *self)
{
	slim_byte *p;
	slim_int nextstate;
	slim_int compress;
	slim_bool useCLUT;

	p = self->fDataNext = self->fOffBits;	/* top of InfoHeader */

	if (!TICODecoder_DataAvail(self, SLIM_ICO_SIZE_INFOHEADER))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	/* bits/pixel */
	self->fBitCount = SLIM_PEEK_16_LE_UA(&p[14]);
	switch (self->fBitCount) {
	case 1:
	case 2:
	case 4:
	case 8:
		useCLUT = slim_true;
		break;
	case 16:
	case 24:
	case 32:
		useCLUT = slim_false;
		break;
	default:
		return SLIM_POLL_ERROR;
	}

	/* compression - must be 0 */
	compress = SLIM_PEEK_32_LE_UA(&p[16]);
	if (compress != 0) {
		return SLIM_POLL_ERROR;
	}

	/* num of color */
	if (useCLUT)
		self->fClrUsed = 1 << self->fBitCount;
	if (self->fClrUsed > 256)
		return SLIM_POLL_ERROR;

	if (!useCLUT) {
		nextstate = SLIM_ICO_STATE_PreImage;
	} else {
		nextstate = SLIM_ICO_STATE_CLUT;
	}

	return TICODecoder_NextState(self, SLIM_ICO_SIZE_INFOHEADER, nextstate);
}

static slim_int
TICODecoder_ScanCLUT(TICODecoder *self)
{
	slim_byte *p;
	slim_int i;

	p = self->fDataNext;	/* top of Colors */

	if (!TICODecoder_DataAvail(self, 4 * self->fClrUsed))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	/* color map for XOR-Bitmap */
	for (i = 0; i < self->fClrUsed; i++) {
		self->fCLUT[i] = SLIM_COLOR_RGB(p[2]/*R*/, p[1]/*G*/, p[0]/*B*/);
		p += 4;
	}

	return TICODecoder_NextState(self, 4 * self->fClrUsed, SLIM_ICO_STATE_PreImage);
}

static slim_int
TICODecoder_ScanPreImage(TICODecoder *self)
{
	slim_int nextstate;
	slim_int width, height;
	iTWWWImage *image;
	TWWWPixelMap *pixmap;

	switch (self->fBitCount) {
	case 1:
		nextstate = SLIM_ICO_STATE_XORImage1;
		break;
	case 4:
		nextstate = SLIM_ICO_STATE_XORImage4;
		break;
	case 8:
		nextstate = SLIM_ICO_STATE_XORImage8;
		break;
	case 24:
		nextstate = SLIM_ICO_STATE_XORImage24;
		break;
	case 32:
		nextstate = SLIM_ICO_STATE_XORImage32;
		break;
	default:
		return SLIM_POLL_ERROR;
	}

	/* TWWWImage */
	width = self->fWidth;
	height = self->fHeight;
	slim_decoder_calc_scale(&width, &height, self->fOutputWidth, self->fOutputHeight);
	if (!TWWWImage_AppendFirstFrame(self->fImage, SLIM_WWWIMAGE_SRC_ARGB32, width, height)) {
		return SLIM_POLL_ERROR;
	}

	image = TWWWImage_Lock(self->fImage);
	image->fLoops = -2;
	pixmap = TWWWImage_LockPixelMap(self->fImage, 0);

	pixmap->fValidLines = 0;
	pixmap->fDirtyLineStart = 0;
	pixmap->fDirtyLines = 0;

	TWWWImage_UnlockPixelMap(self->fImage, 0);
	TWWWImage_Unlock(self->fImage);

	return TICODecoder_NextState(self, 0, nextstate);
}

static slim_int
TICODecoder_ScanImage1(TICODecoder *self)
{
	TColor color;
	slim_int x, y, ix, iy, tmp_ix, tmp_iy, ixlim, iylim, ixrem, sx;
	slim_int cur_x, cur_y, width, height, row_bytes;
	slim_int i, err;
	slim_byte val;
	TWWWPixelMap *pixmap;
	slim_byte *pixel, *p, *p0;

	/* init values */
	ix = 0;
	iy = 0;
	cur_x = x = self->fCurrentX;
	cur_y = y = self->fCurrentY;
	width = ixlim = self->fWidth;
	height = iylim = self->fHeight;
	ixrem = (SLIM_ROUNDUP(ixlim, 32) - ixlim) / 8;
	row_bytes = (width + 7) / 8;
	err = SLIM_POLL_CONTINUE;

	/* resize values */
	slim_decoder_calc_scale(&ixlim, &iylim, self->fOutputWidth, self->fOutputHeight);

	/* lock pixmap area */
	pixmap = TWWWImage_LockPixelMap(self->fImage, 0);
	pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);

	/* process pixel */
	if (ixlim != width) { /* reduction */
	    for (; y < height; y++) {
			tmp_iy = y * iylim / height;
			if (y != cur_y && iy == tmp_iy) {
				if (!TICODecoder_DataAvail(self, row_bytes)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage1_escape;
				}
				TICODecoder_ConsumeData(self, row_bytes);
				goto next1;
			}
			iy = tmp_iy;
			p0 = pixel + (iylim - iy - 1) * ixlim * 4;
			for (; x < width; x += 8) {
				tmp_ix = x * ixlim / width;
				if (x != cur_x && ix == tmp_ix) {
					if (!TICODecoder_DataAvail(self, 1)) {
						err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
						goto scanimage1_escape;
					}
					TICODecoder_ConsumeData(self, 1);
					continue;
				}
				ix = tmp_ix;
				p = p0 + ix * 4;
				err = TICODecoder_GetByte(self, &val);
				if (err != SLIM_POLL_CONTINUE) {
					goto scanimage1_escape;
				}
				sx = ((ixlim - ix) < 8) ? (ixlim - ix) : 8;
				for (i = 0; i < sx; i++) {
					color = self->fCLUT[(val & (0x80 >> i)) ? 1 : 0];
					if (p > pixel + iylim * ixlim * 4)
						break;
					SLIM_POKE_32_NE_AL(p, color);
					p += 4;
				}
			}
next1:
			if (ixrem != 0) {
				if (!TICODecoder_DataAvail(self, ixrem)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage1_escape;
				}
				TICODecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	} else { /* logical size */
	    for (; y < height; y++) {
			p = pixel + (iylim - y - 1) * ixlim * 4 + x * 4;
			for (; x < width; x += 8) {
				err = TICODecoder_GetByte(self, &val);
				if (err != SLIM_POLL_CONTINUE) {
					ix = x; iy = y;
					goto scanimage1_escape;
				}
				sx = ((ixlim - x) < 8) ? (ixlim - x) : 8;
				for (i = 0; i < sx; i++) {
					color = self->fCLUT[(val & (0x80 >> i)) ? 1 : 0];
					SLIM_POKE_32_NE_AL(p, color);
					p += 4;
				}
			}
			if (ixrem != 0) {
				if (!TICODecoder_DataAvail(self, ixrem)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					ix = x; iy = y;
					goto scanimage1_escape;
				}
				TICODecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	}
	/* completed */
	ix = ixlim;
	iy = iylim;
	x = y = 0; /* initialize for ANDImage */
	err = TICODecoder_NextState(self, 0, SLIM_ICO_STATE_ANDImage);

	/* finishing */
scanimage1_escape:
	/**/
	pixmap->fDirtyLineStart = iylim - iy;
	pixmap->fDirtyLines = iy;
	if (iy == iylim)
		pixmap->fValidLines = iy;
	if (err != SLIM_POLL_SLEEP)
		pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	
	/* unlock pixmap area */
	TWWWPixelMap_UnlockPixel(pixmap);
	TWWWImage_UnlockPixelMap(self->fImage, 0);

	/* save values */
	self->fCurrentX = x;
	self->fCurrentY = y;

	/**/
	return err;
}

static slim_int
TICODecoder_ScanImage4(TICODecoder *self)
{
	TColor color;
	slim_int x, y, ix, iy, tmp_ix, tmp_iy, ixlim, iylim, ixrem;
	slim_int cur_y, width, height, row_bytes;
	slim_int err;
	slim_byte val;
	TWWWPixelMap *pixmap;
	slim_byte *pixel, *p, *p0;

	ix = 0;
	iy = 0;
	x = self->fCurrentX;
	cur_y = y = self->fCurrentY;
	width = ixlim = self->fWidth;
	height = iylim = self->fHeight;
	ixrem = (SLIM_ROUNDUP(ixlim, 8) - ixlim) / 2;
	row_bytes = (width + 1) / 2;
	err = SLIM_POLL_CONTINUE;

	slim_decoder_calc_scale(&ixlim, &iylim, self->fOutputWidth, self->fOutputHeight);

	pixmap = TWWWImage_LockPixelMap(self->fImage, 0);
	pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);

	if (ixlim != width) { /* reduction */
	    for (; y < height; y++) {
			tmp_iy = y * iylim / height;
			if (y != cur_y && iy == tmp_iy) {
				if (!TICODecoder_DataAvail(self, row_bytes)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage4_escape;
				}
				TICODecoder_ConsumeData(self, row_bytes);
				goto next4;
			}
			iy = tmp_iy;
			p0 = pixel + (iylim - iy - 1) * ixlim * 4;
			for (; x < width; x += 2) {
				tmp_ix = x * ixlim / width;
				if (x != 0 && ix == tmp_ix) {
					if (!TICODecoder_DataAvail(self, 1)) {
						err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
						goto scanimage4_escape;
					}
					TICODecoder_ConsumeData(self, 1);
					continue;
				}
				ix = tmp_ix;
				p = p0 + ix * 4;
				err = TICODecoder_GetByte(self, &val);
				if (err != SLIM_POLL_CONTINUE) {
					goto scanimage4_escape;
				}
				color = self->fCLUT[(val >> 4) & 0x0f];
				SLIM_POKE_32_NE_AL(p, color);
				p += 4;
				if(ixlim - ix != 1) {
					color = self->fCLUT[val & 0x0f];
					SLIM_POKE_32_NE_AL(p, color);
				}
			}
next4:
			if (ixrem != 0) {
				if (!TICODecoder_DataAvail(self, ixrem)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage4_escape;
				}
				TICODecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	} else { /* original size */
	    for (; y < height; y++) {
			p = pixel + (iylim - y - 1) * ixlim * 4 + x * 4;
			for (; x < width; x += 2) {
				err = TICODecoder_GetByte(self, &val);
				if (err != SLIM_POLL_CONTINUE) {
					ix = x; iy = y;
					goto scanimage4_escape;
				}
				color = self->fCLUT[(val >> 4) & 0x0f];
				SLIM_POKE_32_NE_AL(p, color);
				p += 4;
				if(ixlim - x != 1) {
					color = self->fCLUT[val & 0x0f];
					SLIM_POKE_32_NE_AL(p, color);
					p += 4;
				}
			}
			if (ixrem != 0) {
				if (!TICODecoder_DataAvail(self, ixrem)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					ix = x; iy = y;
					goto scanimage4_escape;
				}
				TICODecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	}
	/* completed */
	ix = ixlim;
	iy = iylim;
	x = y = 0; /* initialize for ANDImage */
	err = TICODecoder_NextState(self, 0, SLIM_ICO_STATE_ANDImage);

	/**/
scanimage4_escape:

	pixmap->fDirtyLineStart = iylim - iy;
	pixmap->fDirtyLines = iy;
	if (iy == iylim)
		pixmap->fValidLines = iy;
	if (err != SLIM_POLL_SLEEP)
		pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	
	TWWWPixelMap_UnlockPixel(pixmap);
	TWWWImage_UnlockPixelMap(self->fImage, 0);

	self->fCurrentX = x;
	self->fCurrentY = y;

	/**/
	return err;
}

static slim_int
TICODecoder_ScanImage8(TICODecoder *self)
{
	TColor color;
	slim_int x, y, ix, iy, tmp_ix, tmp_iy, ixlim, iylim, ixrem;
	slim_int width, height;
	slim_int err;
	slim_byte val;
	TWWWPixelMap *pixmap;
	slim_byte *pixel, *p, *p0;

	ix = 0;
	iy = 0;
	x = self->fCurrentX;
	y = self->fCurrentY;
	width = ixlim = self->fWidth;
	height = iylim = self->fHeight;
	ixrem = SLIM_ROUNDUP(ixlim, 4) - ixlim;
	err = SLIM_POLL_CONTINUE;

	slim_decoder_calc_scale(&ixlim, &iylim, self->fOutputWidth, self->fOutputHeight);

	pixmap = TWWWImage_LockPixelMap(self->fImage, 0);
	pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);

	if (ixlim != width) { /* reduction */
		for (; y < height; y++) {
 			tmp_iy = y * iylim / height;
			if (y != 0 && iy == tmp_iy) {
				if (!TICODecoder_DataAvail(self, width)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage8_escape;
				}
				TICODecoder_ConsumeData(self, width);
				goto next8;
			}
			iy = tmp_iy;
			p0 = pixel + (iylim - iy - 1) * ixlim * 4;
			for (; x < width; x++) {
				tmp_ix = x * ixlim / width;
				if (x != 0 && ix == tmp_ix) {
					if (!TICODecoder_DataAvail(self, 1)) {
						err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
						goto scanimage8_escape;
					}
					TICODecoder_ConsumeData(self, 1);
					continue;
				}
				ix = tmp_ix;
				p = p0 + ix * 4;
				err = TICODecoder_GetByte(self, &val);
				if (err != SLIM_POLL_CONTINUE) {
					goto scanimage8_escape;
				}
				color = self->fCLUT[val];
				SLIM_POKE_32_NE_AL(p, color);
				p += 4;
			}
next8:
			if (ixrem != 0) {
				if (!TICODecoder_DataAvail(self, ixrem)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage8_escape;
				}
				TICODecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	} else { /* original size */
		for (; y < height; y++) {
			p = pixel + (iylim - y - 1) * ixlim * 4 + x * 4;
			for (; x < width; x++) {
				err = TICODecoder_GetByte(self, &val);
				if (err != SLIM_POLL_CONTINUE) {
					ix = x; iy = y;
					goto scanimage8_escape;
				}
				color = self->fCLUT[val];
				SLIM_POKE_32_NE_AL(p, color);
				p += 4;
			}
			if (ixrem != 0) {
				if (!TICODecoder_DataAvail(self, ixrem)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					ix = x; iy = y;
					goto scanimage8_escape;
				}
				TICODecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	}
	/* completed */
	ix = ixlim;
	iy = iylim;
	x = y = 0; /* initialize for ANDImage */
	err = TICODecoder_NextState(self, 0, SLIM_ICO_STATE_ANDImage);

	/**/
scanimage8_escape:
	pixmap->fDirtyLineStart = iylim - iy;
	pixmap->fDirtyLines = iy;
	if (iy == iylim)
		pixmap->fValidLines = iy;
	if (err != SLIM_POLL_SLEEP)
		pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	
	TWWWPixelMap_UnlockPixel(pixmap);
	TWWWImage_UnlockPixelMap(self->fImage, 0);

	self->fCurrentX = x;
	self->fCurrentY = y;
	/**/
	return err;
}

static slim_int
TICODecoder_ScanImage24(TICODecoder *self)
{
	TColor color;
	slim_int x, y, ix, iy, tmp_ix, tmp_iy, ixlim, iylim, ixrem;
	slim_int width, height, row_bytes;
	slim_byte r, g, b;
	TWWWPixelMap *pixmap;
	slim_byte *pixel, *p, *p0;
	slim_int err;

	ix = 0;
	iy = 0;
	x = self->fCurrentX;
	y = self->fCurrentY;
	width = ixlim = self->fWidth;
	height = iylim = self->fHeight;
	ixrem = SLIM_ROUNDUP(ixlim * 3, 4) - ixlim * 3;
	row_bytes = width * 3;
	err = SLIM_POLL_CONTINUE;
	slim_decoder_calc_scale(&ixlim, &iylim, self->fOutputWidth, self->fOutputHeight);

	pixmap = TWWWImage_LockPixelMap(self->fImage, 0);
	pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);

	if (ixlim != width) {
	    for (; y < height; y++) {
			tmp_iy = y * iylim / height;
			if (y != 0 && iy == tmp_iy) {
				if (!TICODecoder_DataAvail(self, row_bytes)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage24_escape;
				}
				TICODecoder_ConsumeData(self, row_bytes);
				goto next24;
			}
			iy = tmp_iy;
			p0 = pixel + (iylim - iy - 1) * ixlim * 4;
			for (; x < width; x++) {
				tmp_ix = x * ixlim / width;
				if (x != 0 && ix == tmp_ix) {
					if (!TICODecoder_DataAvail(self, 3)) {
						err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
						goto scanimage24_escape;
					}
					TICODecoder_ConsumeData(self, 3);
					continue;
				}
				ix = tmp_ix;
				p = p0 + ix * 4;
				if (!TICODecoder_DataAvail(self, 3)) {
					err = self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage24_escape;
				}

				TICODecoder_GetByte(self, &b);
				TICODecoder_GetByte(self, &g);
				TICODecoder_GetByte(self, &r);
				color = SLIM_COLOR_RGB(r, g, b);

				SLIM_POKE_32_NE_AL(p, color);
				p += 4;
				if (p > pixel + ixlim * iylim * 4)
					break;
			}
next24:
			if (ixrem != 0) {
				if (!TICODecoder_DataAvail(self, ixrem)) {
					err = self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage24_escape;
				}
				TICODecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	} else {
	    for (; y < height; y++) {
			p = pixel + (iylim - y - 1) * ixlim * 4 + x * 4;
			for (; x < width; x++) {
				if (!TICODecoder_DataAvail(self, 3)) {
					err = self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					ix = x; iy = y;
					goto scanimage24_escape;
				}

				TICODecoder_GetByte(self, &b);
				TICODecoder_GetByte(self, &g);
				TICODecoder_GetByte(self, &r);
				color = SLIM_COLOR_RGB(r, g, b);

				SLIM_POKE_32_NE_AL(p, color);
				p += 4;
			}
			if (ixrem != 0) {
				if (!TICODecoder_DataAvail(self, ixrem)) {
					err = self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					ix = x; iy = y;
					goto scanimage24_escape;
				}
				TICODecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	}
	/* completed */
	ix = ixlim;
	iy = iylim;
	x = y = 0; /* initialize for ANDImage */
	err = TICODecoder_NextState(self, 0, SLIM_ICO_STATE_ANDImage);

	/**/
scanimage24_escape:
	pixmap->fDirtyLineStart = iylim - iy;
	pixmap->fDirtyLines = iy;
	if (iy == iylim)
		pixmap->fValidLines = iy;
	if (err != SLIM_POLL_SLEEP)
		pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	
	TWWWPixelMap_UnlockPixel(pixmap);
	TWWWImage_UnlockPixelMap(self->fImage, 0);

	self->fCurrentX = x;
	self->fCurrentY = y;
	/**/
	return err;
}

static slim_int
TICODecoder_ScanImage32(TICODecoder *self)
{
	TColor color;
	slim_int x, y, ix, iy, tmp_ix, tmp_iy, ixlim, iylim, ixrem;
	slim_int width, height, row_bytes;
	slim_byte a, r, g, b;
	TWWWPixelMap *pixmap;
	slim_byte *pixel, *p, *p0;
	slim_int err;

	ix = 0;
	iy = 0;
	x = self->fCurrentX;
	y = self->fCurrentY;
	width = ixlim = self->fWidth;
	height = iylim = self->fHeight;
	ixrem = SLIM_ROUNDUP(ixlim * 4, 4) - ixlim * 4;
	row_bytes = width * 4;
	err = SLIM_POLL_CONTINUE;
	slim_decoder_calc_scale(&ixlim, &iylim, self->fOutputWidth, self->fOutputHeight);

	pixmap = TWWWImage_LockPixelMap(self->fImage, 0);
	pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);

	if (ixlim != width) {
	    for (; y < height; y++) {
			tmp_iy = y * iylim / height;
			if (y != 0 && iy == tmp_iy) {
				if (!TICODecoder_DataAvail(self, row_bytes)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage32_escape;
				}
				TICODecoder_ConsumeData(self, row_bytes);
				goto next32;
			}
			iy = tmp_iy;
			p0 = pixel + (iylim - iy - 1) * ixlim * 4;
			for (; x < width; x++) {
				tmp_ix = x * ixlim / width;
				if (x != 0 && ix == tmp_ix) {
					if (!TICODecoder_DataAvail(self, 4)) {
						err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
						goto scanimage32_escape;
					}
					TICODecoder_ConsumeData(self, 4);
					continue;
				}
				ix = tmp_ix;
				p = p0 + ix * 4;
				if (!TICODecoder_DataAvail(self, 4)) {
					err = self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage32_escape;
				}

				TICODecoder_GetByte(self, &b);
				TICODecoder_GetByte(self, &g);
				TICODecoder_GetByte(self, &r);
				TICODecoder_GetByte(self, &a); /* opaque alpha */
				color = SLIM_COLOR_ARGB(SLIM_COLOR_OPAQUE_TO_ALPHA(a), r, g, b);

				SLIM_POKE_32_NE_AL(p, color);
				p += 4;
				if (p > pixel + ixlim * iylim * 4)
					break;
			}
next32:
			if (ixrem != 0) {
				if (!TICODecoder_DataAvail(self, ixrem)) {
					err = self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage32_escape;
				}
				TICODecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	} else {
	    for (; y < height; y++) {
			p = pixel + (iylim - y - 1) * ixlim * 4 + x * 4;
			for (; x < width; x++) {
				if (!TICODecoder_DataAvail(self, 4)) {
					err = self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					ix = x; iy = y;
					goto scanimage32_escape;
				}

				TICODecoder_GetByte(self, &b);
				TICODecoder_GetByte(self, &g);
				TICODecoder_GetByte(self, &r);
				TICODecoder_GetByte(self, &a); /* opaque alpha */
				color = SLIM_COLOR_ARGB(SLIM_COLOR_OPAQUE_TO_ALPHA(a), r, g, b);

				SLIM_POKE_32_NE_AL(p, color);
				p += 4;
			}
			if (ixrem != 0) {
				if (!TICODecoder_DataAvail(self, ixrem)) {
					err = self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					ix = x; iy = y;
					goto scanimage32_escape;
				}
				TICODecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	}
	/* completed */
	ix = ixlim;
	iy = iylim;
	x = y = 0; /* initialize for ANDImage */
	err = TICODecoder_NextState(self, 0, SLIM_ICO_STATE_ANDImage);

	/**/
scanimage32_escape:
	pixmap->fDirtyLineStart = iylim - iy;
	pixmap->fDirtyLines = iy;
	if (iy == iylim)
		pixmap->fValidLines = iy;
	if (err != SLIM_POLL_SLEEP)
		pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	
	TWWWPixelMap_UnlockPixel(pixmap);
	TWWWImage_UnlockPixelMap(self->fImage, 0);

	self->fCurrentX = x;
	self->fCurrentY = y;
	/**/
	return err;
}

static slim_int
TICODecoder_ScanANDImage(TICODecoder *self)
{
	/**/
	slim_int x, y, ix, iy, tmp_ix, tmp_iy, ixlim, iylim, ixrem, sx;
	slim_int cur_x, cur_y, width, height, row_bytes;
	slim_int i, err;
	slim_byte val;
	TWWWPixelMap *pixmap;
	slim_byte *pixel, *p, *p0;

	/* init values */
	ix = 0;
	iy = 0;
	cur_x = x = self->fCurrentX;
	cur_y = y = self->fCurrentY;
	width = ixlim = self->fWidth;
	height = iylim = self->fHeight;
	ixrem = (SLIM_ROUNDUP(ixlim, 32) - ixlim) / 8;
	row_bytes = (width + 7) / 8;
	err = SLIM_POLL_CONTINUE;

	/* resize values */
	slim_decoder_calc_scale(&ixlim, &iylim, self->fOutputWidth, self->fOutputHeight);

	/* lock pixmap area */
	pixmap = TWWWImage_LockPixelMap(self->fImage, 0);
	pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);

	/* process pixel */
	if (ixlim != width) { /* reduction */
	    for (; y < height; y++) {
			tmp_iy = y * iylim / height;
			if (y != cur_y && iy == tmp_iy) {
				if (!TICODecoder_DataAvail(self, row_bytes)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage1_escape;
				}
				TICODecoder_ConsumeData(self, row_bytes);
				goto next1;
			}
			iy = tmp_iy;
			p0 = pixel + (iylim - iy - 1) * ixlim * 4;
			for (; x < width; x += 8) {
				tmp_ix = x * ixlim / width;
				if (x != cur_x && ix == tmp_ix) {
					if (!TICODecoder_DataAvail(self, 1)) {
						err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
						goto scanimage1_escape;
					}
					TICODecoder_ConsumeData(self, 1);
					continue;
				}
				ix = tmp_ix;
				p = p0 + ix * 4;
				err = TICODecoder_GetByte(self, &val);
				if (err != SLIM_POLL_CONTINUE) {
					goto scanimage1_escape;
				}
				sx = ((ixlim - ix) < 8) ? (ixlim - ix) : 8;
				for (i = 0; i < sx; i++) {
					if (p > pixel + iylim * ixlim * 4)
						break;
					if (val & (0x80 >> i))
						SLIM_POKE_32_NE_AL(p, SLIM_COLOR_TRANSPARENT);
					p += 4;
				}
			}
next1:
			if (ixrem != 0) {
				if (!TICODecoder_DataAvail(self, ixrem)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage1_escape;
				}
				TICODecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	} else { /* logical size */
	    for (; y < height; y++) {
			p = pixel + (iylim - y - 1) * ixlim * 4 + x * 4;
			for (; x < width; x += 8) {
				err = TICODecoder_GetByte(self, &val);
				if (err != SLIM_POLL_CONTINUE) {
					ix = x; iy = y;
					goto scanimage1_escape;
				}
				sx = ((ixlim - x) < 8) ? (ixlim - x) : 8;
				for (i = 0; i < sx; i++) {
					if (val & (0x80 >> i))
						SLIM_POKE_32_NE_AL(p, SLIM_COLOR_TRANSPARENT);
					p += 4;
				}
			}
			if (ixrem != 0) {
				if (!TICODecoder_DataAvail(self, ixrem)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					ix = x; iy = y;
					goto scanimage1_escape;
				}
				TICODecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	}
	/* completed */
	ix = ixlim;
	iy = iylim;
	err = SLIM_POLL_DONE;

	/* finishing */
scanimage1_escape:
	/**/
	pixmap->fDirtyLineStart = iylim - iy;
	pixmap->fDirtyLines = iy;
	if (iy == iylim)
		pixmap->fValidLines = iy;
	if (err != SLIM_POLL_SLEEP)
		pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	
	/* unlock pixmap area */
	TWWWPixelMap_UnlockPixel(pixmap);
	TWWWImage_UnlockPixelMap(self->fImage, 0);

	/* save values */
	self->fCurrentX = x;
	self->fCurrentY = y;

	/**/
	return err;
}


/* function(global) */

static slim_int
ICODecoder_GetSize(void *in_buf, slim_int in_cur_len, slim_int in_whole_len,
				   slim_int in_output_width, slim_int in_output_height, slim_int *out_width, slim_int *out_height)
{
	slim_byte *p;
	slim_int w, h, i, count;

	w = h = 0;
	/* Is data enough to read Header? */
	if (in_cur_len < SLIM_ICO_SIZE_HEADER) {
		if (in_cur_len < in_whole_len) {
			return SLIM_POLL_CONTINUE; /* not enough yet */
		} else {
			return SLIM_POLL_ERROR; /* data is invalid */
		}
	}

	p = in_buf;

	if (slim_memcmp(p, SLIM_T("\000\000\001\000"), 4) != 0)
		return SLIM_POLL_ERROR;

	/* number of Icons in this file */
	count = SLIM_PEEK_16_LE_UA(&p[4]);

	/* Is data enough to read Entries? */
	if (in_cur_len < (SLIM_ICO_SIZE_HEADER + count * SLIM_ICO_SIZE_ENTRY)) {
		if (in_cur_len < in_whole_len) {
			return SLIM_POLL_CONTINUE; /* not enough yet */
		} else {
			return SLIM_POLL_ERROR; /* data is invalid */
		}
	}
	p += 6;

	/* Note: Should we use size in InfoHeader, not Entries? */
	for (i = 0; i < count; i++) {
		/* width, height */
		w = (slim_int)p[0];
		h = (slim_int)p[1];
		/* search for a 16x16 icon */
		if ((w == 16) && (h == 16))
			break;
		p += SLIM_ICO_SIZE_ENTRY;
	}
	if (i == count) {
		/* use the first icon if no 16x16 icon was found */
		p = (slim_byte *)in_buf + SLIM_ICO_SIZE_HEADER;
		w = (slim_int)p[0];
		h = (slim_int)p[1];
	}

	slim_decoder_calc_scale(&w, &h, in_output_width, in_output_height);

	*out_width = w;
	*out_height = h;

	return SLIM_POLL_DONE;
}

static TImageDecoder
ICODecoder_New(void *in_class)
{
	slim_handle h;
	TICODecoder *self;

	SLIM_FROM_PUSH(SLIM_CODEC_FROM_ICO);
	h = slim_handle_alloc(sizeof(TICODecoder));
	SLIM_FROM_POP();
	if (h == slim_nil)
		return slim_nil;

	self = slim_handle_locate(h);

	self->fBase.fClass = in_class;

	self->fState = SLIM_ICO_STATE_Header;
	self->fDataStart = slim_nil;
	self->fDataNext = slim_nil;
	self->fDataTail = slim_nil;

	self->fCount = 0;
	self->fWidth = -1;
	self->fHeight = -1;
	self->fOutputWidth = -2;
	self->fOutputHeight = -2;
	self->fOffBits = 0;
	self->fBitCount = 8;
	self->fClrUsed = 256;
	self->fCurrentX = 0;
	self->fCurrentY = 0;

	slim_handle_unlocate(h);

	return (TImageDecoder)h;
}

static void
ICODecoder_Delete(TImageDecoder in_decoder)
{
	slim_handle_free((slim_handle)in_decoder);
}

static slim_int
ICODecoder_Progress(TImageDecoder in_decoder, TWWWImage in_image,
					slim_byte *in_buf, slim_int in_cur_len, slim_int in_whole_len,
					slim_int in_output_width, slim_int in_output_height)
{
	TICODecoder *self;
	slim_int poll;

	self = slim_handle_lock((slim_handle)in_decoder);
	if (self->fState == SLIM_ICO_STATE_FINISHED) {
		slim_handle_unlock((slim_handle)in_decoder);
		return SLIM_POLL_DONE;
	}
	self->fImage = in_image;
	/* adjust pointers; in_buf may be different whenever called */
	self->fOffBits = in_buf + (self->fOffBits - self->fDataStart);
	self->fDataNext = in_buf + (self->fDataNext - self->fDataStart);
	self->fDataStart = in_buf;
	self->fDataTail = in_buf + in_cur_len;
	self->fEndOfData = (in_cur_len == in_whole_len);

	if (self->fOutputWidth == -2 && in_output_width >= -1)
		self->fOutputWidth = in_output_width;
	if (self->fOutputHeight == -2 && in_output_height >= -1)
		self->fOutputHeight = in_output_height;

	for (;;) {
		switch (self->fState) {
		case SLIM_ICO_STATE_Header:
			poll = TICODecoder_ScanHeaderBlock(self);
			break;
		case SLIM_ICO_STATE_Entries:
			poll = TICODecoder_ScanEntries(self);
			break;
		case SLIM_ICO_STATE_InfoHeader:
			poll = TICODecoder_ScanInfoHeader(self);
			break;
		case SLIM_ICO_STATE_CLUT:
			poll = TICODecoder_ScanCLUT(self);
			break;
		case SLIM_ICO_STATE_PreImage:
			poll = TICODecoder_ScanPreImage(self);
			break;
		case SLIM_ICO_STATE_XORImage1:
			poll = TICODecoder_ScanImage1(self);
			break;
		case SLIM_ICO_STATE_XORImage4:
			poll = TICODecoder_ScanImage4(self);
			break;
		case SLIM_ICO_STATE_XORImage8:
			poll = TICODecoder_ScanImage8(self);
			break;
		case SLIM_ICO_STATE_XORImage24:
			poll = TICODecoder_ScanImage24(self);
			break;
		case SLIM_ICO_STATE_XORImage32:
			poll = TICODecoder_ScanImage32(self);
			break;
		case SLIM_ICO_STATE_ANDImage:
			poll = TICODecoder_ScanANDImage(self);
			break;
		default:
			SLIM_ASSERT(slim_false);
			poll = SLIM_POLL_ERROR;
			break;
		}
		if (poll == SLIM_POLL_CONTINUE)
			continue;
		if (poll & SLIM_POLL_DONEBIT) {
			self->fState = SLIM_ICO_STATE_FINISHED;
			if (poll == SLIM_POLL_DONE) {
				poll |= SLIM_DECODER_SIGFRAMEBITS;
			}
		}
		break;
	}
	slim_handle_unlock((slim_handle)in_decoder);
	return poll;
}

static slim_int
ICODecoder_SetClipRect(TImageDecoder in_decoder, TRect *in_clip_rect)
{
	return SLIM_E_GENERIC;
}

static void
ICODecoder_TidyFrame(TImageDecoder in_decoder, TWWWImage in_image, slim_int in_frame)
{
	TWWWImage_TidyFrame(in_image, in_frame);
}

/* API */

SLIM_API void
ICODecoder_Initialize(TICODecoderClass *in_class)
{
	in_class->fBase.fGetSizeProc = ICODecoder_GetSize;
	in_class->fBase.fNewProc = ICODecoder_New;
	in_class->fBase.fDeleteProc = ICODecoder_Delete;
	in_class->fBase.fProgressProc = ICODecoder_Progress;
	in_class->fBase.fSetClipRectProc = ICODecoder_SetClipRect;
	in_class->fBase.fTidyFrameProc = ICODecoder_TidyFrame;
}

SLIM_API void
ICODecoder_Finalize(TICODecoderClass *in_class)
{
	in_class->fBase.fGetSizeProc = slim_nil;
	in_class->fBase.fNewProc = slim_nil;
	in_class->fBase.fDeleteProc = slim_nil;
	in_class->fBase.fProgressProc = slim_nil;
	in_class->fBase.fSetClipRectProc = slim_nil;
	in_class->fBase.fTidyFrameProc = slim_nil;
}

#endif /* SLIM_CONFIG_USE_ICO */
