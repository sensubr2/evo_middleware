/*
	slim_decoder_bmp.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>

#ifdef SLIM_CONFIG_USE_BMP

/* configuration */

#ifndef SLIM_CONFIG_BMP_NOINLINING
#define SLIM_CONFIG_BMP_INLINING
#endif

/* macro */

enum {
	SLIM_BMP_STATE_Header,
	SLIM_BMP_STATE_ScreenSize,
	SLIM_BMP_STATE_BitCount,
	SLIM_BMP_STATE_CLUT,
	SLIM_BMP_STATE_PreImage,
	SLIM_BMP_STATE_Image1,
	SLIM_BMP_STATE_Image4,
	SLIM_BMP_STATE_Image8,
	SLIM_BMP_STATE_Image24,
	SLIM_BMP_STATE_FINISHED,
	SLIM_BMP_STATES
};


/* prototype */

#ifndef SLIM_CONFIG_BMP_INLINING

static slim_bool TBMPDecoder_DataAvail(TBMPDecoder *self, slim_int in_wanted);
static slim_int TBMPDecoder_ConsumeData(TBMPDecoder *self, slim_int in_len);

#endif

/* function(static) */

#ifdef SLIM_CONFIG_BMP_INLINING

#define TBMPDecoder_DataAvail(self, in_wanted)	\
	((in_wanted) <= (self)->fDataTail - (self)->fDataNext)

#else

static slim_bool
TBMPDecoder_DataAvail(TBMPDecoder *self, slim_int in_wanted)
{
	SLIM_ASSERT(in_wanted >= 0);
	return in_wanted <= self->fDataTail - self->fDataNext;
}

#endif

#ifdef SLIM_CONFIG_BMP_INLINING

#define TBMPDecoder_ConsumeData(self, in_len)	\
	((self)->fDataNext += (in_len), SLIM_POLL_CONTINUE)

#define TBMPDecoder_NextState(self, consume, state)	\
	((self)->fState = (state), TBMPDecoder_ConsumeData(self, (consume)))

#else

static slim_int
TBMPDecoder_ConsumeData(TBMPDecoder *self, slim_int in_len)
{
	SLIM_ASSERT(in_len >= 0);
	self->fDataNext += in_len;
	SLIM_ASSERT(self->fDataTail - self->fDataNext >= 0);
	return SLIM_POLL_CONTINUE;
 }

static slim_int
TBMPDecoder_NextState(TBMPDecoder *self, slim_int consume, slim_int state)
{
	SLIM_ASSERT(state >= 0);
	self->fState = state;
	return TBMPDecoder_ConsumeData(self, consume);
}
#endif

static slim_int
TBMPDecoder_GetByte(TBMPDecoder *self, slim_byte *out_char)
{
	SLIM_ASSERT(self);

	if (!TBMPDecoder_DataAvail(self, 1))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	*out_char = *(self->fDataNext);

	TBMPDecoder_ConsumeData(self, 1);
	return SLIM_POLL_CONTINUE;
}

static slim_int
TBMPDecoder_ScanHeaderBlock(TBMPDecoder *self)
{
	slim_byte *p;
	slim_int offset;
	p = self->fDataNext;	/* top of BITMAPFILEHEADER */

	if (!TBMPDecoder_DataAvail(self, 14))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	if(slim_memcmp(p, SLIM_T("BM"), 2) != 0) {
		return SLIM_POLL_ERROR;
	}


	offset = (((slim_int)p[13] << 24) | ((slim_int)p[12] << 16) | ((slim_int)p[11] << 8) | (slim_int)p[10]);
	if (offset < 0) {
		return SLIM_POLL_ERROR;
	}
	self->fOffBits = self->fDataStart + offset;

	return TBMPDecoder_NextState(self, 14, SLIM_BMP_STATE_ScreenSize);

}

static slim_int
TBMPDecoder_ScanScreenSize(TBMPDecoder *self)
{
	slim_byte *p;
	iTWWWImage *image;
	TWWWPixelMap *pixmap;
	slim_int pix_w, pix_h;

	p = self->fDataNext;	/* top of BITMAPINFOHEADER */

	if (!TBMPDecoder_DataAvail(self, 14))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	/**/
	pix_w = self->fWidth = ((slim_int)p[7] << 24) | ((slim_int)p[6] << 16) | ((slim_int)p[5] << 8) | (slim_int)p[4];
	pix_h = self->fHeight = ((slim_int)p[11] << 24) | ((slim_int)p[10] << 16) | ((slim_int)p[9] << 8) | (slim_int)p[8];

	slim_decoder_calc_scale(&pix_w, &pix_h, self->fOutputWidth, self->fOutputHeight);

	if (!TWWWImage_AppendFirstFrame(self->fImage, SLIM_WWWIMAGE_SRC_RGB32, pix_w, pix_h)) {
		return SLIM_POLL_ERROR;
	}

	/**/
	image = TWWWImage_Lock(self->fImage);
	image->fLoops = -2;
	pixmap = TWWWImage_LockPixelMap(self->fImage, 0);
	
	pixmap->fValidLines = 0;
	pixmap->fDirtyLineStart = 0;
	pixmap->fDirtyLines = 0;

	TWWWImage_UnlockPixelMap(self->fImage, 0);
	TWWWImage_Unlock(self->fImage);

	/**/
	return TBMPDecoder_NextState(self, 14, SLIM_BMP_STATE_BitCount);
}

static slim_int
TBMPDecoder_ScanBitCount(TBMPDecoder *self)
{
	slim_byte *p;
	slim_int nextstate;
	slim_int compress;
	slim_bool useCLUT;

	p = self->fDataNext;	/* at BITMAPINFOHEADER.biBitCount */

	if (!TBMPDecoder_DataAvail(self, 26))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	/* bits/pixel */
	self->fBitCount = ((slim_int)p[1] << 8) | (slim_int)p[0];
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

	/* compression - not supported yet.*/
	compress = ((slim_int)p[5] << 24) | ((slim_int)p[4] << 16) | ((slim_int)p[3] << 8) | (slim_int)p[2];
	if (compress != 0) {
		return SLIM_POLL_ERROR;
	}

	/* num of color */
	self->fClrUsed = ((slim_int)p[21] << 24) | ((slim_int)p[20] << 16) | ((slim_int)p[19] << 8) | (slim_int)p[18];

	if (useCLUT && self->fClrUsed == 0)
		self->fClrUsed = 1 << self->fBitCount;
	if (self->fClrUsed > 256 || self->fClrUsed < 0) {
		return SLIM_POLL_ERROR;
	}
	
	if (!useCLUT) {
		nextstate = SLIM_BMP_STATE_PreImage;
	} else {
		nextstate = SLIM_BMP_STATE_CLUT;
	}

	/**/
	return TBMPDecoder_NextState(self, 26, nextstate);
}

static slim_int
TBMPDecoder_ScanCLUT(TBMPDecoder *self)
{
	slim_byte *p;
	slim_int i;

	p = self->fDataNext;	/* at BITMAPINFOHEADER.bmiColors */

	if (!TBMPDecoder_DataAvail(self, 4 * self->fClrUsed))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	/**/
	for (i = 0; i < self->fClrUsed; i++) {
		self->fCLUT[i] = SLIM_COLOR_RGB(p[2]/*R*/, p[1]/*G*/, p[0]/*B*/);
		p += 4;
	}

	/**/
	return TBMPDecoder_NextState(self, 4 * self->fClrUsed, SLIM_BMP_STATE_PreImage);
}

static slim_int
TBMPDecoder_ScanPreImage(TBMPDecoder *self)
{
	slim_int nextstate;

	/**/
	switch (self->fBitCount) {
	case 1:
		nextstate = SLIM_BMP_STATE_Image1;
		break;
	case 4:
		nextstate = SLIM_BMP_STATE_Image4;
		break;
	case 8:
		nextstate = SLIM_BMP_STATE_Image8;
		break;
	case 24:
		nextstate = SLIM_BMP_STATE_Image24;
		break;
	default:
		return SLIM_POLL_ERROR;
	}

	/**/
	self->fDataNext = self->fOffBits;

	/**/
	return TBMPDecoder_NextState(self, 0, nextstate);
}

static slim_int
TBMPDecoder_ScanImage1(TBMPDecoder *self)
{
	/**/
	TColor color;
	slim_int x, y, ix, iy, tmp_ix, tmp_iy, ixlim, iylim, ixrem, sx;
	slim_int cur_x, cur_y, width, height, row_bytes;
	slim_int i, err;
	slim_byte val;
	TWWWPixelMap *pixmap;
	slim_byte *pixel, *pix, *pix0;

	/* init values */
	ix = 0;
	iy = 0;
	cur_x = x = self->fCurrentX;
	cur_y = y = self->fCurrentY;
	width = ixlim = self->fWidth;
	height = iylim = self->fHeight;
	ixrem = (SLIM_ROUNDUP(ixlim ,32) - ixlim) / 8;
	row_bytes = (width + 7) / 8;
	err = SLIM_POLL_CONTINUE;

	/* resize values */
	slim_decoder_calc_scale(&ixlim, &iylim, self->fOutputWidth, self->fOutputHeight);

	/* lock pixmap area */
	pixmap = TWWWImage_LockPixelMap(self->fImage, 0);
	pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);

	/* process pixel */
	if ((ixlim != width) || (iylim != height)) { /* reduction */
	    for (; y < height; y++) {
			tmp_iy = y * iylim / height;
			if (y != cur_y && iy == tmp_iy) {
				if (!TBMPDecoder_DataAvail(self, row_bytes)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage1_escape;
				}
				TBMPDecoder_ConsumeData(self, row_bytes);
				goto next1;
			}
			iy = tmp_iy;
			pix0 = pixel + (iylim - iy - 1) * ixlim * 4;
			for (; x < width; x += 8) {
				tmp_ix = x * ixlim / width;
				if (x != cur_x && ix == tmp_ix) {
					if (!TBMPDecoder_DataAvail(self, 1)) {
						err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
						goto scanimage1_escape;
					}
					TBMPDecoder_ConsumeData(self, 1);
					continue;
				}
				ix = tmp_ix;
				pix = pix0 + ix * 4;
				err = TBMPDecoder_GetByte(self, &val);
				if (err != SLIM_POLL_CONTINUE) {
					goto scanimage1_escape;
				}
				sx = ((ixlim - ix) < 8) ? (ixlim - ix) : 8;
				for (i = 0; i < sx; i++) {
					color = self->fCLUT[(val & (0x80 >> i)) ? 1 : 0];
					if (pix > pixel + iylim * ixlim * 4)
						break;
					SLIM_POKE_32_NE_AL(pix, color);
					pix += 4;
				}
			}
next1:
			if (ixrem != 0) {
				if (!TBMPDecoder_DataAvail(self, ixrem)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage1_escape;
				}
				TBMPDecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	} else { /* logical size */
	    for (; y < height; y++) {
			pix = pixel + (iylim - y - 1) * ixlim * 4 + x * 4;
			for (; x < width; x += 8) {
				err = TBMPDecoder_GetByte(self, &val);
				if (err != SLIM_POLL_CONTINUE) {
					ix = x; iy = y;
					goto scanimage1_escape;
				}
				sx = ((ixlim - x) < 8) ? (ixlim - x) : 8;
				for (i = 0; i < sx; i++) {
					color = self->fCLUT[(val & (0x80 >> i)) ? 1 : 0];
					SLIM_POKE_32_NE_AL(pix, color);
					pix += 4;
				}
			}
			if (ixrem != 0) {
				if (!TBMPDecoder_DataAvail(self, ixrem)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					ix = x; iy = y;
					goto scanimage1_escape;
				}
				TBMPDecoder_ConsumeData(self, ixrem);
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

static slim_int
TBMPDecoder_ScanImage4(TBMPDecoder *self)
{
	TColor color;
	slim_int x, y, ix, iy, tmp_ix, tmp_iy, ixlim, iylim, ixrem;
	slim_int cur_y, width, height, row_bytes;
	slim_int err;
	slim_byte val;
	TWWWPixelMap *pixmap;
	slim_byte *pixel, *pix, *pix0;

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

	if ((ixlim != width) || (iylim != height)) { /* reduction */
	    for (; y < height; y++) {
			tmp_iy = y * iylim / height;
			if (y != cur_y && iy == tmp_iy) {
				if (!TBMPDecoder_DataAvail(self, row_bytes)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage4_escape;
				}
				TBMPDecoder_ConsumeData(self, row_bytes);
				goto next4;
			}
			iy = tmp_iy;
			pix0 = pixel + (iylim - iy - 1) * ixlim * 4;
			for (; x < width; x += 2) {
				tmp_ix = x * ixlim / width;
				if (x != 0 && ix == tmp_ix) {
					if (!TBMPDecoder_DataAvail(self, 1)) {
						err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
						goto scanimage4_escape;
					}
					TBMPDecoder_ConsumeData(self, 1);
					continue;
				}
				ix = tmp_ix;
				pix = pix0 + ix * 4;
				err = TBMPDecoder_GetByte(self, &val);
				if (err != SLIM_POLL_CONTINUE) {
					goto scanimage4_escape;
				}
				color = self->fCLUT[(val >> 4) & 0x0f];
				SLIM_POKE_32_NE_AL(pix, color);
				pix += 4;
				if(ixlim - ix != 1) {
					color = self->fCLUT[val & 0x0f];
					SLIM_POKE_32_NE_AL(pix, color);
				}
			}
next4:
			if (ixrem != 0) {
				if (!TBMPDecoder_DataAvail(self, ixrem)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage4_escape;
				}
				TBMPDecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	} else { /* original size */
	    for (; y < height; y++) {
			pix = pixel + (iylim - y - 1) * ixlim * 4 + x * 4;
			for (; x < width; x += 2) {
				err = TBMPDecoder_GetByte(self, &val);
				if (err != SLIM_POLL_CONTINUE) {
					ix = x; iy = y;
					goto scanimage4_escape;
				}
				color = self->fCLUT[(val >> 4) & 0x0f];
				SLIM_POKE_32_NE_AL(pix, color);
				pix += 4;
				if(ixlim - x != 1) {
					color = self->fCLUT[val & 0x0f];
					SLIM_POKE_32_NE_AL(pix, color);
					pix += 4;
				}
			}
			if (ixrem != 0) {
				if (!TBMPDecoder_DataAvail(self, ixrem)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					ix = x; iy = y;
					goto scanimage4_escape;
				}
				TBMPDecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	}
	/* completed */
	ix = ixlim;
	iy = iylim;
	err = SLIM_POLL_DONE;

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
TBMPDecoder_ScanImage8(TBMPDecoder *self)
{
	TColor color;
	slim_int x, y, ix, iy, tmp_ix, tmp_iy, ixlim, iylim, ixrem;
	slim_int width, height;
	slim_int err;
	slim_byte val;
	TWWWPixelMap *pixmap;
	slim_byte *pixel, *pix, *pix0;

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

	if ((ixlim != width) || (iylim != height)) { /* reduction */
		for (; y < height; y++) {
 			tmp_iy = y * iylim / height;
			if (y != 0 && iy == tmp_iy) {
				if (!TBMPDecoder_DataAvail(self, width)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage8_escape;
				}
				TBMPDecoder_ConsumeData(self, width);
				goto next8;
			}
			iy = tmp_iy;
			pix0 = pixel + (iylim - iy - 1) * ixlim * 4;
			for (; x < width; x++) {
				tmp_ix = x * ixlim / width;
				if (x != 0 && ix == tmp_ix) {
					if (!TBMPDecoder_DataAvail(self, 1)) {
						err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
						goto scanimage8_escape;
					}
					TBMPDecoder_ConsumeData(self, 1);
					continue;
				}
				ix = tmp_ix;
				pix = pix0 + ix * 4;
				err = TBMPDecoder_GetByte(self, &val);
				if (err != SLIM_POLL_CONTINUE) {
					goto scanimage8_escape;
				}
				color = self->fCLUT[val];
				SLIM_POKE_32_NE_AL(pix, color);
				pix += 4;
			}
next8:
			if (ixrem != 0) {
				if (!TBMPDecoder_DataAvail(self, ixrem)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage8_escape;
				}
				TBMPDecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	} else { /* original size */
		for (; y < height; y++) {
			pix = pixel + (iylim - y - 1) * ixlim * 4 + x * 4;
			for (; x < width; x++) {
				err = TBMPDecoder_GetByte(self, &val);
				if (err != SLIM_POLL_CONTINUE) {
					ix = x; iy = y;
					goto scanimage8_escape;
				}
				color = self->fCLUT[val];
				SLIM_POKE_32_NE_AL(pix, color);
				pix += 4;
			}
			if (ixrem != 0) {
				if (!TBMPDecoder_DataAvail(self, ixrem)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					ix = x; iy = y;
					goto scanimage8_escape;
				}
				TBMPDecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	}
	/* completed */
	ix = ixlim;
	iy = iylim;
	err = SLIM_POLL_DONE;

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
TBMPDecoder_ScanImage24(TBMPDecoder *self)
{
	TColor color;
	slim_int x, y, ix, iy, tmp_ix, tmp_iy, ixlim, iylim, ixrem;
	slim_int width, height, row_bytes;
	slim_byte r, g, b;
	TWWWPixelMap *pixmap;
	slim_byte *pixel, *pix, *pix0;
	slim_int err;

	err = SLIM_E_OK;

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

	if ((ixlim != width) || (iylim != height)) {
	    for (; y < height; y++) {
			tmp_iy = y * iylim / height;
			if (y != 0 && iy == tmp_iy) {
				if (!TBMPDecoder_DataAvail(self, row_bytes)) {
					err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage24_escape;
				}
				TBMPDecoder_ConsumeData(self, row_bytes);
				goto next24;
			}
			iy = tmp_iy;
			pix0 = pixel + (iylim - iy - 1) * ixlim * 4;
			for (; x < width; x++) {
				tmp_ix = x * ixlim / width;
				if (x != 0 && ix == tmp_ix) {
					if (!TBMPDecoder_DataAvail(self, 3)) {
						err =  self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
						goto scanimage24_escape;
					}
					TBMPDecoder_ConsumeData(self, 3);
					continue;
				}
				ix = tmp_ix;
				pix = pix0 + ix * 4;
				if (!TBMPDecoder_DataAvail(self, 3)) {
					err = self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage24_escape;
				}

				TBMPDecoder_GetByte(self, &b);
				TBMPDecoder_GetByte(self, &g);
				TBMPDecoder_GetByte(self, &r);
				color = SLIM_COLOR_RGB(r, g, b);

				SLIM_POKE_32_NE_AL(pix, color);
				pix += 4;
				if (pix > pixel + ixlim * iylim * 4)
					break;
			}
next24:
			if (ixrem != 0) {
				if (!TBMPDecoder_DataAvail(self, ixrem)) {
					err = self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					goto scanimage24_escape;
				}
				TBMPDecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	} else {
	    for (; y < height; y++) {
			pix = pixel + (iylim - y - 1) * ixlim * 4 + x * 4;
			for (; x < width; x++) {
				if (!TBMPDecoder_DataAvail(self, 3)) {
					err = self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					ix = x; iy = y;
					goto scanimage24_escape;
				}

				TBMPDecoder_GetByte(self, &b);
				TBMPDecoder_GetByte(self, &g);
				TBMPDecoder_GetByte(self, &r);
				color = SLIM_COLOR_RGB(r, g, b);

				SLIM_POKE_32_NE_AL(pix, color);
				pix += 4;
			}
			if (ixrem != 0) {
				if (!TBMPDecoder_DataAvail(self, ixrem)) {
					err = self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
					ix = x; iy = y;
					goto scanimage24_escape;
				}
				TBMPDecoder_ConsumeData(self, ixrem);
			}
			x = 0;
		}
	}
	/* completed */
	ix = ixlim;
	iy = iylim;
	err = SLIM_POLL_DONE;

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

/* function(global) */

static slim_int
BMPDecoder_GetSize(void *in_buf, slim_int in_cur_len, slim_int in_whole_len,
				   slim_int in_output_width, slim_int in_output_height, slim_int *out_width, slim_int *out_height)
{
	slim_byte *p;
	slim_int w, h;

	w = h = 0;
	/* Is data enough  to read biWidth and biHeight ?*/
	if (in_cur_len < 26) {
		if (in_cur_len < in_whole_len) {
			/* not enough yet */
			return SLIM_POLL_CONTINUE;
		} else {
			/* data is invalid */
			return SLIM_POLL_ERROR;
		}
	}

	p = in_buf;

	if(slim_memcmp(p, SLIM_T("BM"), 2) != 0)
		return SLIM_POLL_ERROR;

	w = (((slim_int)p[21] << 24) | ((slim_int)p[20] << 16) | ((slim_int)p[19] << 8) | (slim_int)p[18]);
	h = (((slim_int)p[25] << 24) | ((slim_int)p[24] << 16) | ((slim_int)p[23] << 8) | (slim_int)p[22]);

	slim_decoder_calc_scale(&w, &h, in_output_width, in_output_height);

	*out_width = w;
	*out_height = h;

	return SLIM_POLL_DONE;
}

static TImageDecoder
BMPDecoder_New(void *in_class)
{
	slim_handle h;
	TBMPDecoder *self;

	SLIM_FROM_PUSH(SLIM_CODEC_FROM_BMP);
	h = slim_handle_alloc(sizeof(TBMPDecoder));
	SLIM_FROM_POP();
	if (h == slim_nil)
		return slim_nil;

	self = slim_handle_locate(h);

	self->fBase.fClass = in_class;

	self->fState = SLIM_BMP_STATE_Header;
	self->fDataStart = slim_nil;
	self->fDataNext = slim_nil;
	self->fDataTail = slim_nil;

	self->fCurrentX = 0;
	self->fCurrentY = 0;
	self->fWidth = -1;
	self->fHeight = -1;
	self->fOutputWidth = -2;
	self->fOutputHeight = -2;
	self->fOffBits = 0;
	self->fBitCount = 8;
	self->fClrUsed = 256;
	slim_memset(self->fCLUT, 0, sizeof(TColor) * 256);

	slim_handle_unlocate(h);

	return (TImageDecoder)h;
}

static void
BMPDecoder_Delete(TImageDecoder in_decoder)
{
	slim_handle_free((slim_handle)in_decoder);
}

static slim_int
BMPDecoder_Progress(TImageDecoder in_decoder, TWWWImage in_image,
					slim_byte *in_buf, slim_int in_cur_len, slim_int in_whole_len,
					slim_int in_output_width, slim_int in_output_height)
{
	TBMPDecoder *self;
	slim_int poll;

	self = slim_handle_lock((slim_handle)in_decoder);
	if (self->fState == SLIM_BMP_STATE_FINISHED){
		slim_handle_unlock((slim_handle)in_decoder);
		return SLIM_POLL_DONE;
	}
	self->fImage = in_image;
	/* adjust pointers; in_buf may be different whenever called */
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
		case SLIM_BMP_STATE_Header:
			poll = TBMPDecoder_ScanHeaderBlock(self);
			break;
		case SLIM_BMP_STATE_ScreenSize:
			poll = TBMPDecoder_ScanScreenSize(self);
			break;
		case SLIM_BMP_STATE_BitCount:
			poll = TBMPDecoder_ScanBitCount(self);
			break;
		case SLIM_BMP_STATE_CLUT:
			poll = TBMPDecoder_ScanCLUT(self);
			break;
		case SLIM_BMP_STATE_PreImage:
			poll = TBMPDecoder_ScanPreImage(self);
			break;
		case SLIM_BMP_STATE_Image1:
			poll = TBMPDecoder_ScanImage1(self);
			break;
		case SLIM_BMP_STATE_Image4:
			poll = TBMPDecoder_ScanImage4(self);
			break;
		case SLIM_BMP_STATE_Image8:
			poll = TBMPDecoder_ScanImage8(self);
			break;
		case SLIM_BMP_STATE_Image24:
			poll = TBMPDecoder_ScanImage24(self);
			break;
		default:
			SLIM_ASSERT(slim_false);
			poll = SLIM_POLL_ERROR;
			break;
		}
		if (poll == SLIM_POLL_CONTINUE)
			continue;
		if (poll & SLIM_POLL_DONEBIT) {
			self->fState = SLIM_BMP_STATE_FINISHED;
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
BMPDecoder_SetClipRect(TImageDecoder in_decoder, TRect *in_clip_rect)
{
	return SLIM_E_GENERIC;
}

static void
BMPDecoder_TidyFrame(TImageDecoder in_decoder, TWWWImage in_image, slim_int in_frame)
{
	TWWWImage_TidyFrame(in_image, in_frame);
}

/* API */

SLIM_API void
BMPDecoder_Initialize(TBMPDecoderClass *in_class)
{
	in_class->fBase.fGetSizeProc = BMPDecoder_GetSize;
	in_class->fBase.fNewProc = BMPDecoder_New;
	in_class->fBase.fDeleteProc = BMPDecoder_Delete;
	in_class->fBase.fProgressProc = BMPDecoder_Progress;
	in_class->fBase.fSetClipRectProc = BMPDecoder_SetClipRect;
	in_class->fBase.fTidyFrameProc = BMPDecoder_TidyFrame;
}

SLIM_API void
BMPDecoder_Finalize(TBMPDecoderClass *in_class)
{
	in_class->fBase.fGetSizeProc = slim_nil;
	in_class->fBase.fNewProc = slim_nil;
	in_class->fBase.fDeleteProc = slim_nil;
	in_class->fBase.fProgressProc = slim_nil;
	in_class->fBase.fSetClipRectProc = slim_nil;
}

#endif /* SLIM_CONFIG_USE_BMP */
