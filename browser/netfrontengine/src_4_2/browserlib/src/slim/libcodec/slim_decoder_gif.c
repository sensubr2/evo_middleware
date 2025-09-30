/*
	slim_decoder_gif.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>

#ifdef SLIM_CONFIG_USE_GIF

/* configuration */

#ifndef SLIM_CONFIG_GIF_NOINLINING
#define SLIM_CONFIG_GIF_INLINING
#endif

/* macro */

enum {
	SLIM_GIF_WANT_SIGNATURE,
	SLIM_GIF_WANT_LOGICAL_SCREEN,
	SLIM_GIF_WANT_GLOBAL_CLUT,
	SLIM_GIF_WANT_BLOCK_ID,
	SLIM_GIF_WANT_EXTENSION_ID,
	SLIM_GIF_WANT_IMAGE_DESCRIPTOR,
	SLIM_GIF_WANT_GRAPHIC_CONTROL_EXTENSION,
	SLIM_GIF_WANT_APPLICATION_EXTENSION,
	SLIM_GIF_WANT_LOCAL_CLUT,
	SLIM_GIF_WANT_MINIMUM_CODE_SIZE,
	SLIM_GIF_WANT_IMAGE_BLOCKS,
	SLIM_GIF_WANT_UNKNOWN_BLOCKS,
	SLIM_GIF_TRAILER,
	SLIM_GIF_FINISHED,
	SLIM_GIF_STATES
};

#define SLIM_GIF_E_EOI	1

/* prototype */

#ifndef SLIM_CONFIG_GIF_INLINING

static slim_bool TGIFDecoder_DataAvail(TGIFDecoder *self, slim_int in_wanted);
static slim_int TGIFDecoder_ConsumeData(TGIFDecoder *self, slim_int in_len);
static slim_int TGIFDecoder_NextState(TGIFDecoder *self, slim_int consume, slim_int state);

#endif

/* variable */

SLIM_PRIVATE SLIM_ROM slim_int cSlim_GIFDecoder_InterlaceStart[4] = { 0, 4, 2, 1 };
SLIM_PRIVATE SLIM_ROM slim_int cSlim_GIFDecoder_InterlaceRate[4] = { 8, 8, 4, 2 };
SLIM_PRIVATE SLIM_ROM slim_int cSlim_GIFDecoder_InterlaceExtent[4] = { 8, 4, 2, 1 };

/* funtion */

#ifdef SLIM_CONFIG_GIF_INLINING

#define TGIFDecoder_DataAvail(self, in_wanted)	\
	((in_wanted) <= (self)->fDataTail - (self)->fDataNext)

#else

static slim_bool
TGIFDecoder_DataAvail(TGIFDecoder *self, slim_int in_wanted)
{
	SLIM_ASSERT(in_wanted >= 0);
	return in_wanted <= self->fDataTail - self->fDataNext;
}

#endif

#ifdef SLIM_CONFIG_GIF_INLINING

#define TGIFDecoder_ConsumeData(self, in_len)	\
	((self)->fDataNext += (in_len), SLIM_POLL_CONTINUE)
#define TGIFDecoder_NextState(self, consume, state)	\
	((self)->fState = (state), TGIFDecoder_ConsumeData((self), (consume)))

#else

static slim_int
TGIFDecoder_ConsumeData(TGIFDecoder *self, slim_int in_len)
{
	SLIM_ASSERT(in_len >= 0);
	self->fDataNext += in_len;
	SLIM_ASSERT(self->fDataTail - self->fDataNext >= 0);
	return SLIM_POLL_CONTINUE;
 }

static slim_int
TGIFDecoder_NextState(TGIFDecoder *self, slim_int consume, slim_int state)
{
	SLIM_ASSERT(state >= 0);
	self->fState = state;
	return TGIFDecoder_ConsumeData(self, consume);
}

#endif

static slim_int
TGIFDecoder_ScanSignature(TGIFDecoder *self)
{
	slim_byte *p;

	p = self->fDataNext;
	if (!TGIFDecoder_DataAvail(self, 6))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

    if (slim_ss_streq_ss(p, 6, SLIM_SS("GIF87a")) || slim_ss_streq_ss(p, 6, SLIM_SS("GIF89a")))
		return TGIFDecoder_NextState(self, 6, SLIM_GIF_WANT_LOGICAL_SCREEN);
    else
		return SLIM_POLL_ERROR;
}

static slim_int
TGIFDecoder_ScanLogicalScreen(TGIFDecoder *self)
{
	slim_byte *p;
	TGIFLogicalScreen *screen;
	slim_int nextstate;

	p = self->fDataNext;
	if (!TGIFDecoder_DataAvail(self, 7))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	screen = &self->fImageInfo.fLogicalScreen;
	screen->fWidth = SLIM_PEEK_16_LE_UA(&p[0]);
	screen->fHeight = SLIM_PEEK_16_LE_UA(&p[2]);
	screen->fGlobalCLUTFlag = ((p[4] & 0x80) != 0);
	screen->fGlobalCLUTSize = 1 << ((p[4] & 0x07) + 1);

	nextstate = screen->fGlobalCLUTFlag ? SLIM_GIF_WANT_GLOBAL_CLUT : SLIM_GIF_WANT_BLOCK_ID;
	TGIFDecoder_NextState(self, 7, nextstate);

	return SLIM_POLL_CONTINUE;
}

static slim_int
TGIFDecoder_ScanGlobalCLUT(TGIFDecoder *self)
{
	slim_byte *p;
	slim_int clutsize, i;
	TColor *clut;

	p = self->fDataNext;
	clutsize = self->fImageInfo.fLogicalScreen.fGlobalCLUTSize;
	if (!TGIFDecoder_DataAvail(self, clutsize * 3))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	clut = &self->fImageInfo.fGlobalCLUT[0];
	for (i = 0; i < clutsize; i++){
		*clut++ = SLIM_COLOR_RGB(p[0], p[1], p[2]);
		p += 3;
	}

	return TGIFDecoder_NextState(self, clutsize * 3, SLIM_GIF_WANT_BLOCK_ID);
}

static slim_int
TGIFDecoder_ScanBlockID(TGIFDecoder *self)
{
	slim_byte *p;
	slim_int nextstate;

	p = self->fDataNext;
	if (!TGIFDecoder_DataAvail(self, 1))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	switch (p[0]) {
	case 0x21: nextstate = SLIM_GIF_WANT_EXTENSION_ID; break;
	case 0x2C: nextstate = SLIM_GIF_WANT_IMAGE_DESCRIPTOR; break;
	case 0x3B: nextstate = SLIM_GIF_TRAILER; break;
	default:
		return SLIM_POLL_ERROR;
	}
	return TGIFDecoder_NextState(self, 1, nextstate);
}

static slim_int
TGIFDecoder_ScanExtensionID(TGIFDecoder *self)
{
	slim_byte *p;
	slim_int nextstate;

	p = self->fDataNext;
	if (!TGIFDecoder_DataAvail(self, 1))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	switch (p[0]){
	case 0xF9:	nextstate = SLIM_GIF_WANT_GRAPHIC_CONTROL_EXTENSION;	break;
	case 0xFF:	nextstate = SLIM_GIF_WANT_APPLICATION_EXTENSION;		break;
	default:	nextstate = SLIM_GIF_WANT_UNKNOWN_BLOCKS;				break;
	}
	return TGIFDecoder_NextState(self, 1, nextstate);
}

static slim_int
TGIFDecoder_ScanApplicationExtension(TGIFDecoder *self)
{
	slim_byte *p;
	slim_int blocksize;
	TGIFNetscapeExtension *nse;

	p = self->fDataNext;
	if (!TGIFDecoder_DataAvail(self, 1) || !TGIFDecoder_DataAvail(self, 1 + p[0]))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	blocksize = 1 + p[0];
	if (blocksize >= 12 && slim_ss_streq_ss(&p[1], 11, SLIM_SS("NETSCAPE2.0"))){
		p += blocksize;
		if (!TGIFDecoder_DataAvail(self, blocksize + 1) || !TGIFDecoder_DataAvail(self, blocksize + 1 + p[0]))
			return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
		blocksize += 1 + p[0];
		if (p[0] >= 3){
			nse = &self->fImageInfo.fNetscapeExtension;
			if (nse->fLoopCount == -1){
				nse->fLoopCount = SLIM_PEEK_16_LE_UA(&p[2]);
				if (nse->fLoopCount > 0){
					/* no NS ext .. only once, 0 .. infinite, n > 0 .. n + 1 loops --- strange (sigh) */
					nse->fLoopCount++;
				}
			}
		}
	}
	return TGIFDecoder_NextState(self, blocksize, SLIM_GIF_WANT_UNKNOWN_BLOCKS);
}

static slim_int
TGIFDecoder_ScanGraphicControlExtension(TGIFDecoder *self)
{
	slim_byte *p;
	TGIFGraphicControlExtension *gce;

	p = self->fDataNext;
	if (!TGIFDecoder_DataAvail(self, 6))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	gce = &self->fImageInfo.fGraphicControlExtension;
	gce->fDisposalMethod = (slim_byte)((p[1] & 0x1C) >> 2);
	gce->fUserInputFlag = (slim_byte)((p[1] & 0x02) != 0);
	gce->fTransparentColorFlag = (slim_byte)((p[1] & 0x01) != 0);
	gce->fDelayTime = SLIM_PEEK_16_LE_UA(&p[2]);
	gce->fTransparentColorIndex = p[4];

	return TGIFDecoder_NextState(self, 6, SLIM_GIF_WANT_BLOCK_ID);
}

static slim_int
TGIFDecoder_ScanImageDescriptor(TGIFDecoder *self)
{
	slim_byte *p;
	TGIFImageDescriptor *idesc;
	slim_int nextstate;

	p = self->fDataNext;
	if (!TGIFDecoder_DataAvail(self, 9))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	idesc = &self->fImageInfo.fImageDescriptor;
	idesc->fLeft = SLIM_PEEK_16_LE_UA(&p[0]);
	idesc->fTop = SLIM_PEEK_16_LE_UA(&p[2]);
	idesc->fWidth = SLIM_PEEK_16_LE_UA(&p[4]);
	idesc->fHeight = SLIM_PEEK_16_LE_UA(&p[6]);
	idesc->fLocalCLUTFlag = (slim_byte)((p[8] & 0x80) != 0);
	idesc->fInterlaceFlag = (slim_byte)((p[8] & 0x40) != 0);
	idesc->fLocalCLUTSize = (slim_short)(1 << ((p[8] & 0x07) + 1));

	if (idesc->fLocalCLUTFlag){
		self->fImageInfo.fCLUT = self->fImageInfo.fLocalCLUT;
		nextstate = SLIM_GIF_WANT_LOCAL_CLUT;
	}else{
		self->fImageInfo.fCLUT = self->fImageInfo.fGlobalCLUT;
		nextstate = SLIM_GIF_WANT_MINIMUM_CODE_SIZE;
	}

	return TGIFDecoder_NextState(self, 9, nextstate);
}

static slim_int
TGIFDecoder_ScanLocalCLUT(TGIFDecoder *self)
{
	slim_byte *p;
	slim_int clutsize, i;
	TColor *clut;

	p = self->fDataNext;
	clutsize = self->fImageInfo.fImageDescriptor.fLocalCLUTSize;
	if (!TGIFDecoder_DataAvail(self, clutsize * 3))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;

	clut = &self->fImageInfo.fLocalCLUT[0];
	for (i = 0; i < clutsize; i++){
		*clut++ = SLIM_COLOR_RGB(p[0], p[1], p[2]);
		p += 3;
	}

	return TGIFDecoder_NextState(self, clutsize * 3, SLIM_GIF_WANT_MINIMUM_CODE_SIZE);
}

static slim_int
TGIFDecoder_ScanUnknownBlocks(TGIFDecoder *self)
{
	slim_byte *p;
	slim_int blocksize;

	p = self->fDataNext;

	for (;;){
		if (!TGIFDecoder_DataAvail(self, 1) || !TGIFDecoder_DataAvail(self, 1 + p[0]))
			return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
		blocksize = p[0] + 1;
		if (blocksize == 1)
			break;
		p += blocksize;
		TGIFDecoder_ConsumeData(self, blocksize);
	}

	return TGIFDecoder_NextState(self, blocksize, SLIM_GIF_WANT_BLOCK_ID);
}

static slim_bool
GIFDecoder_ResizeRect(TRect *self, slim_int in_width, slim_int in_height, slim_int in_twidth, slim_int in_theight)
{
	slim_int x1, y1, x2, y2;

	SLIM_ENTER(GIFDecoder_ResizeRect);

	x1 = self->fX, x2 = x1 + self->fWidth;
	y1 = self->fY, y2 = y1 + self->fHeight;
	if (in_width != in_twidth) {
		x1 = x1 * in_twidth / in_width;
		x2 = (x2 - 1) * in_twidth / in_width + 1;
	}
	if (in_height != in_theight) {
		y1 = y1 * in_theight / in_height;
		y2 = (y2 - 1) * in_theight / in_height + 1;
	}
	return TRect_SetXYXY(self, x1, y1, x2, y2);
}

static slim_int
TGIFDecoder_ScanMinimumCodeSize(TGIFDecoder *self)
{
	slim_byte *p;
	slim_int pixmap_type, w, h, pix_w, pix_h;
	TGIFImageDescriptor *idesc;
	TGIFGraphicControlExtension *gce;
	TWWWPixelMap *pixmap;
	TRect r, rr;
	iTWWWImage *i_image;
	void *idec;
	slim_bool res;

	p = self->fDataNext;
	if (!TGIFDecoder_DataAvail(self, 1))
		return self->fEndOfData ? SLIM_POLL_ERROR : SLIM_POLL_SLEEP;
	idec = &self->fLZWDecompressor;
	res = LZWDecompressor_Initialize(idec, p[0]);
	if (!res) {
	  return SLIM_POLL_ERROR;
	}
	TGIFDecoder_ConsumeData(self, 1);
	idesc = &self->fImageInfo.fImageDescriptor;
	gce = &self->fImageInfo.fGraphicControlExtension;

	w = self->fImageInfo.fLogicalScreen.fWidth; h = self->fImageInfo.fLogicalScreen.fHeight;
	if (!gce->fTransparentColorFlag && idesc->fLeft == 0 && idesc->fTop == 0
			&& idesc->fWidth >= w && idesc->fHeight >= h)
		pixmap_type = SLIM_WWWIMAGE_SRC_RGB8;
	else
		pixmap_type = SLIM_WWWIMAGE_SRC_A1RGB8;
	pix_w = w; pix_h = h;
	slim_decoder_calc_scale(&pix_w, &pix_h, self->fOutputWidth, self->fOutputHeight);
	/* Ugh!: appropriate coordinate? */
	TRect_SetXYWH(&r, 0, 0, pix_w, pix_h);
	if (self->fClipRect.fWidth == -1 || self->fClipRect.fHeight == -1)
		TRect_SetRect(&self->fClipRect, &r);
	else
		TRect_IntersectRect(&self->fClipRect, &r, &self->fClipRect);
	if (pix_w > self->fClipRect.fWidth)
		pix_w = self->fClipRect.fWidth;
	if (pix_h > self->fClipRect.fHeight)
		pix_h = self->fClipRect.fHeight;
	if (self->fFrames == 0){
		if (!TWWWImage_AppendFirstFrame(self->fImage, pixmap_type, pix_w, pix_h))
			return SLIM_POLL_ERROR;
		pixmap = TWWWImage_LockPixelMap(self->fImage, 0);
		if(gce->fTransparentColorFlag)
			pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_TRANSPARENT;
		/* Ugh!: */
		if (idesc->fLeft > 0 || idesc->fTop > 0 || idesc->fWidth < w || idesc->fHeight < h){
			TRect_SetXYWH(&r, 0, 0, pix_w, pix_h);
			TWWWPixelMap_FillRectTransp(pixmap, &r);
		}
		pixmap->fValidLines = idesc->fTop * pix_h / h; /* Ugh!: 0 division */
		pixmap->fDirtyLineStart = 0;
		pixmap->fDirtyLines = idesc->fTop * pix_h / h; /* Ugh!: 0 division */
		TWWWImage_UnlockPixelMap(self->fImage, 0);
		self->fRestoreFrame = 0;
	}else{
		if (!TWWWImage_AppendFrame(self->fImage, pixmap_type, self->fFrames))
			return SLIM_POLL_ERROR;
		switch (self->fPrevDisposalMethod){
		case 2:
			TWWWImage_CopyFrame(self->fImage, self->fFrames - 1, self->fFrames);
			TRect_SetXYWH(&r, 0, 0, pix_w, pix_h);
			TRect_SetXYWH(&rr, self->fPrevLeft, self->fPrevTop, self->fPrevWidth, self->fPrevHeight);
			GIFDecoder_ResizeRect(&rr, w, h, pix_w, pix_h);
			TRect_Offset(&rr, -self->fClipRect.fX, -self->fClipRect.fY); /* Ugh!: appropriate coordinate? */
			if (TRect_IntersectRect(&r, &rr, &r)){
				pixmap = TWWWImage_LockPixelMap(self->fImage, self->fFrames);
				TWWWPixelMap_FillRectTransp(pixmap, &r);
				TWWWImage_UnlockPixelMap(self->fImage, self->fFrames);
			}
			break;
		case 3:
#ifdef STB_PATCHES_220
			if (self->fFrames == 1) { /* the first frame will disappear when loading the gif image */
				TRect_SetXYWH(&r, 0, 0, w, h);
				pixmap = TWWWImage_LockPixelMap(self->fImage, self->fRestoreFrame);
				TWWWPixelMap_FillRectTransp(pixmap, &r);
				TWWWImage_UnlockPixelMap(self->fImage, self->fRestoreFrame);
			}
#endif
			if (self->fRestoreFrame >= 0) {
				TWWWImage_CopyFrame(self->fImage, self->fRestoreFrame, self->fFrames);
			} else if (self->fRestoreFrame == SLIM_GIF_RESTORE_FRAME_SELF) {
				pixmap = TWWWImage_LockPixelMap(self->fImage, self->fFrames);
				TWWWPixelMap_CopyAllToSameType(&self->fRestorePixelMap, pixmap);
				TWWWImage_UnlockPixelMap(self->fImage, self->fFrames);
			} else {
				SLIM_ASSERT(slim_false);
				/* for safety */
				TWWWImage_CopyFrame(self->fImage, self->fFrames - 1, self->fFrames);
			}
			break;
		default:
			TWWWImage_CopyFrame(self->fImage, self->fFrames - 1, self->fFrames);
			break;
		}
		pixmap = TWWWImage_LockPixelMap(self->fImage, self->fFrames);
		pixmap->fDirtyLineStart = 0;
		pixmap->fDirtyLines = idesc->fTop * pix_h / h; /* Ugh!: 0 division */
		TWWWImage_UnlockPixelMap(self->fImage, self->fFrames);
		if (gce->fDisposalMethod != 3) {
			if (self->fRestoreFrame == SLIM_GIF_RESTORE_FRAME_SELF)
				TWWWPixelMap_Finalize(&self->fRestorePixelMap);
			self->fRestoreFrame = self->fFrames;
		}
		i_image = TWWWImage_Locate(self->fImage);
		if (self->fImageInfo.fNetscapeExtension.fLoopCount == -1) {
			i_image->fLoops = 1;
		} else {
			i_image->fLoops = self->fImageInfo.fNetscapeExtension.fLoopCount;
			if (i_image->fClass->fAnimationImageMaxLoops != -1) {
				if (i_image->fLoops == 0 || i_image->fLoops > i_image->fClass->fAnimationImageMaxLoops)
					i_image->fLoops = i_image->fClass->fAnimationImageMaxLoops;
			}
		}
		TWWWImage_Unlocate(self->fImage);
	}
	pixmap = TWWWImage_LockPixelMap(self->fImage, self->fFrames);
	pixmap->fDelayTime = self->fImageInfo.fGraphicControlExtension.fDelayTime * ((TGIFDecoderClass *)self->fBase.fClass)->fDelayTimeUnit;
	if (pixmap->fDelayTime == 0){
		pixmap->fDelayTime = ((TGIFDecoderClass *)self->fBase.fClass)->fDefaultDelayTime;
	}
	TWWWImage_UnlockPixelMap(self->fImage, self->fFrames);
	self->fPrevLeft = idesc->fLeft; self->fPrevTop = idesc->fTop;
	self->fPrevWidth = idesc->fWidth; self->fPrevHeight = idesc->fHeight;
	self->fPrevDisposalMethod = gce->fDisposalMethod;

	self->fX = idesc->fLeft;
	self->fY = idesc->fTop;
	self->fFrames++;
	self->fInterlaceStep = 0;
	if (gce->fTransparentColorFlag){
		self->fImageInfo.fTransparentColorSave = self->fImageInfo.fCLUT[gce->fTransparentColorIndex];
		self->fImageInfo.fCLUT[gce->fTransparentColorIndex] = SLIM_COLOR_TRANSPARENT;
	}

	return TGIFDecoder_NextState(self, 0, SLIM_GIF_WANT_IMAGE_BLOCKS);
}

static slim_int
TGIFDecoder_ScanImage(TGIFDecoder *self)
{
	TGIFImageDescriptor *idesc;
	void *idec;
	slim_bool e_data;
	slim_int len, src_len, row_width;
	slim_byte *head, *tail, *ptr, *buf;
	slim_int left, top, width, height, x, y, right, bottom, screen_width, screen_height, yy;
	slim_int poll, err, pix_x, pix_y, pix_width, pix_height, pix_start_y, resized_width, resized_height;
	TColor *clut, color;
	TWWWPixelMap *pixmap;
	slim_byte *pixel, *pix, *pix0;

	SLIM_INT_UNINITIALIZE(pix_y);
	SLIM_PTR_UNINITIALIZE(ptr);

	len = 0; head = self->fDataNext; tail = self->fDataTail;
	e_data = self->fEndOfData;
	buf = TGIFDecoder_Buffer(self);
	screen_width = self->fImageInfo.fLogicalScreen.fWidth;
	screen_height = self->fImageInfo.fLogicalScreen.fHeight;
	idesc = &self->fImageInfo.fImageDescriptor;
	left = idesc->fLeft; top = idesc->fTop;
	width = idesc->fWidth; height = idesc->fHeight;
	x = self->fX; y = self->fY;
	right = left + width; bottom = top + height;

	clut = self->fImageInfo.fCLUT;
	idec = &self->fLZWDecompressor;
	pixmap = TWWWImage_LockPixelMap(self->fImage, self->fFrames - 1);
	pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);
	resized_width = screen_width; resized_height = screen_height;
	slim_decoder_calc_scale(&resized_width, &resized_height, self->fOutputWidth, self->fOutputHeight);
	pix_width = pixmap->fWidth; pix_height = pixmap->fHeight;
	pix_start_y = y * resized_height / screen_height; /* Ugh: 0 division */
	pix_start_y -= self->fClipRect.fY;
	if (pixmap->fDirtyLines == 0)
		pixmap->fDirtyLineStart = pix_start_y;

	err = SLIM_E_OK;
	row_width = SLIM_ROUNDUP_P2(pixmap->fWidth * 4, SLIM_WWWPIXMAP_SCANLINEALIGN);
	for (; y < bottom; y++){
		pix_y = (screen_height == resized_height) ? y : y * resized_height / screen_height; /* Ugh!: 0 division */
		pix_y -= self->fClipRect.fY;
		pix0 = pixel + pix_y * row_width;

		
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
		if(pixmap->fPixelMapFlag& !SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA)
			for (; x < right; x++){
				if (!len) {
					src_len = tail - head;
					err = LZWDecompressor_GetPixel(idec, &head, src_len, buf, &len, e_data);
					if (err)
						goto escape;
					ptr = buf + len;
				}
				pix_x = (screen_width == resized_width) ? x : x * resized_width / screen_width; /* Ugh!: 0 division */
				pix_x -= self->fClipRect.fX;
				pix = pix0 + pix_x * 4;
				if (pix_x >= 0 && pix_y >= 0 && pix_x < pix_width && pix_y < pix_height){
					--len; --ptr;
					color = clut[*ptr];
		
					if(SLIM_COLOR_PEEK_ALPHA(color))
						pixmap->fPixelMapFlag|=SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA;
				
					if (self->fFrames == 1 || color != SLIM_COLOR_TRANSPARENT)
						SLIM_POKE_32_NE_AL(pix, color);
				}else{
					--len; --ptr;
				}
			}
		else
		{
#endif

		for (; x < right; x++){
			if (!len) {
				src_len = tail - head;
				err = LZWDecompressor_GetPixel(idec, &head, src_len, buf, &len, e_data);
				if (err)
					goto escape;
				ptr = buf + len;
			}
			pix_x = (screen_width == resized_width) ? x : x * resized_width / screen_width; /* Ugh!: 0 division */
			pix_x -= self->fClipRect.fX;
			pix = pix0 + pix_x * 4;
			if (pix_x >= 0 && pix_y >= 0 && pix_x < pix_width && pix_y < pix_height){
				--len; --ptr;
				color = clut[*ptr];
				if (self->fFrames == 1 || color != SLIM_COLOR_TRANSPARENT)
					SLIM_POKE_32_NE_AL(pix, color);
			}else{
				--len; --ptr;
			}
		}
		
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
		}
#endif	
		x = left;
	}
escape:
	self->fDataNext = head;

	switch (err){
	case SLIM_E_WOULDBLOCK:	poll = SLIM_POLL_SLEEP;		yy = SLIM_MIN(pix_y, pix_height);	break;
	case SLIM_E_GENERIC:	poll = SLIM_POLL_ERROR;		yy = pix_y;							break;
	default:				poll = SLIM_POLL_CONTINUE;	yy = pix_height;					break;
	}
	if (yy - pix_start_y > 0)
		pixmap->fDirtyLines += yy - pix_start_y;
	if (pixmap->fDirtyLines > 0 && pixmap->fDirtyLineStart < 0) {
		pixmap->fDirtyLines += pixmap->fDirtyLineStart;
		if (pixmap->fDirtyLines < 0)
			pixmap->fDirtyLines = 0;
		pixmap->fDirtyLineStart = 0;
	}
	if (pixmap->fValidLines < yy)
		pixmap->fValidLines = yy;
	if (poll != SLIM_POLL_SLEEP)
		pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	TWWWPixelMap_UnlockPixel(pixmap);
	TWWWImage_UnlockPixelMap(self->fImage, self->fFrames - 1);
	self->fX = x;
	self->fY = y;
	return poll;
}

static slim_int
TGIFDecoder_ScanImageInterlace(TGIFDecoder *self)
{
	TGIFImageDescriptor *idesc;
	void *idec;
	slim_bool e_data;
	slim_int src_len, len, row_width;
	slim_byte *head, *tail, *ptr, *buf;
	slim_int left, top, width, height, x, y, right, bottom, screen_width, screen_height, yy;
	slim_int poll, err, pix_x, pix_y, pix_y2, pix_width, pix_height, pix_start_y, y2;
	slim_int step, inter_start, inter_rate, inter_extent, i, resized_width, resized_height;
	slim_bool is_transp;
	TColor *clut, color;
	TWWWPixelMap *pixmap;
	slim_byte *pixel, *pix, *pix2, *pix0;

	SLIM_INT_UNINITIALIZE(pix_y);
	SLIM_PTR_UNINITIALIZE(ptr);
	SLIM_INT_UNINITIALIZE(poll);
	SLIM_INT_UNINITIALIZE(yy);

	len = 0; head = self->fDataNext; tail = self->fDataTail;
	e_data = self->fEndOfData;
	buf = TGIFDecoder_Buffer(self);
	screen_width = self->fImageInfo.fLogicalScreen.fWidth;
	screen_height = self->fImageInfo.fLogicalScreen.fHeight;
	idesc = &self->fImageInfo.fImageDescriptor;
	left = idesc->fLeft; top = idesc->fTop;
	width = idesc->fWidth; height = idesc->fHeight;
	x = self->fX; y = self->fY;
	right = left + width; bottom = top + height;
	step = self->fInterlaceStep;

	clut = self->fImageInfo.fCLUT;
	is_transp = self->fImageInfo.fGraphicControlExtension.fTransparentColorFlag;
	idec = &self->fLZWDecompressor;
	pixmap = TWWWImage_LockPixelMap(self->fImage, self->fFrames - 1);
	pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);
	resized_width = screen_width; resized_height = screen_height;
	slim_decoder_calc_scale(&resized_width, &resized_height, self->fOutputWidth, self->fOutputHeight);
	pix_width = pixmap->fWidth; pix_height = pixmap->fHeight;
	pix_start_y = y * resized_height / screen_height; /* Ugh: 0 division */
	pix_start_y -= self->fClipRect.fY;
	if (pixmap->fDirtyLines == 0)
		pixmap->fDirtyLineStart = pix_start_y;

	err = SLIM_E_OK;
	row_width = SLIM_ROUNDUP_P2(pixmap->fWidth * 4, SLIM_WWWPIXMAP_SCANLINEALIGN);
	for (; step < 4; step++){
		inter_start = cSlim_GIFDecoder_InterlaceStart[step];
		inter_rate = cSlim_GIFDecoder_InterlaceRate[step];
		inter_extent = cSlim_GIFDecoder_InterlaceExtent[step];
		if (self->fFrames != 1 && is_transp)
			inter_extent = 1;
		SLIM_ASSERT(y < bottom);
		for (; y < bottom; y++){
			if (SLIM_POSITIVE_MOD(y - top + inter_start, inter_rate) == 0){
				pix_y = (screen_height == resized_height) ? y : y * resized_height / screen_height; /* Ugh!: 0 division */
				pix_y -= self->fClipRect.fY;
				pix0 = pixel + pix_y * row_width;
				y2 = SLIM_MIN(y + inter_extent, bottom);
				pix_y2 = (screen_height == resized_height) ? y2 : y2 * resized_height / screen_height; /* Ugh!: 0 division */
				pix_y2 -= self->fClipRect.fY;
				for (; x < right; x++){
					if (!len) {
					  src_len = tail - head;
					  err = LZWDecompressor_GetPixel(idec, &head, src_len, buf, &len, e_data);
					  if (err)
					    goto escape;
					  ptr = buf + len;
					}
					pix_x = (screen_width == resized_width) ? x : x * resized_width / screen_width; /* Ugh!: 0 division */
					pix_x -= self->fClipRect.fX;
					pix = pix0 + pix_x * 4;
					pix2 = pix;
					--len; --ptr;
					color = clut[*ptr];
					for (i = pix_y; i < pix_y2; i++) {
						if (pix_x >= 0 && pix_y >= 0 && pix_x < pix_width && i < pix_height){
							if (self->fFrames == 1 || color != SLIM_COLOR_TRANSPARENT)
								SLIM_POKE_32_NE_AL(pix2, color);
						}
						pix2 += row_width;
					}
  				}
				x = left;
			}
		}
		y = top;
	}
escape:
	self->fDataNext = head;
	switch (err){
	case SLIM_E_WOULDBLOCK:	poll = SLIM_POLL_SLEEP;		yy = SLIM_MIN(pix_y, pix_height);				break;
	case SLIM_E_GENERIC:	poll = SLIM_POLL_ERROR;		yy = pix_y;										break;
	case SLIM_GIF_E_EOI:	poll = SLIM_POLL_CONTINUE;	yy = pix_height;								break;
	case SLIM_E_OK:			poll = SLIM_POLL_CONTINUE;	yy = pix_height;					step = 3;	break;
	}
	if (step == 0){
		if (pixmap->fValidLines < yy)
			pixmap->fValidLines = yy;
	}else{
		pixmap->fValidLines = pix_height;
	}
	pixmap->fDirtyLines += pix_height * (step - self->fInterlaceStep) + yy - SLIM_MIN(pix_start_y, pix_height);
	if (pixmap->fDirtyLines > 0 && pixmap->fDirtyLineStart < 0) {
		pixmap->fDirtyLines += pixmap->fDirtyLineStart;
		if (pixmap->fDirtyLines < 0)
			pixmap->fDirtyLines = 0;
		pixmap->fDirtyLineStart = 0;
	}
	if (poll != SLIM_POLL_SLEEP)
		pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	TWWWPixelMap_UnlockPixel(pixmap);
	TWWWImage_UnlockPixelMap(self->fImage, self->fFrames - 1);
	self->fX = x;
	self->fY = y;
	self->fInterlaceStep = step;
	return poll;
}

static slim_int
TGIFDecoder_ScanImageBlocks(TGIFDecoder *self)
{
	slim_int poll;
	TGIFGraphicControlExtension *gce;

	if (self->fImageInfo.fImageDescriptor.fInterlaceFlag)
		poll = TGIFDecoder_ScanImageInterlace(self);
	else
		poll = TGIFDecoder_ScanImage(self);
	if (poll) return poll;

	gce = &self->fImageInfo.fGraphicControlExtension;
	if (gce->fTransparentColorFlag)
		self->fImageInfo.fCLUT[gce->fTransparentColorIndex] = self->fImageInfo.fTransparentColorSave;
	/* since gce is optional, restore to the defaults */
	gce->fDisposalMethod = 0;
	gce->fTransparentColorFlag = 0;
	gce->fDelayTime = 0;

	return SLIM_DECODER_SIGFRAMEBITS | TGIFDecoder_NextState(self, 0, SLIM_GIF_WANT_UNKNOWN_BLOCKS);
}

static slim_int
TGIFDecoder_Trailer(TGIFDecoder *self)
{
	return SLIM_POLL_DONE;
}


/* function */

static slim_int
GIFDecoder_GetSize(void *in_buf, slim_int in_cur_len, slim_int in_whole_len, slim_int in_output_width, slim_int in_output_height,
				   slim_int *out_width, slim_int *out_height)
{
	slim_byte *p;
	slim_int w, h;
	
	if (in_cur_len < 13){
		if (in_cur_len == in_whole_len)
			return SLIM_POLL_ERROR;
		return SLIM_POLL_CONTINUE;
	}
	p = in_buf;
    if (!slim_ss_streq_ss(p, 6, SLIM_SS("GIF87a")) && !slim_ss_streq_ss(p, 6, SLIM_SS("GIF89a")))
		return SLIM_POLL_ERROR;
	w = SLIM_PEEK_16_LE_UA(&p[6]);
	h = SLIM_PEEK_16_LE_UA(&p[8]);
	if (w == 0 || h == 0)
		return SLIM_POLL_ERROR;
	slim_decoder_calc_scale(&w, &h, in_output_width, in_output_height);
	if (w == 0 || h == 0)
		return SLIM_POLL_ERROR;
	*out_width = w;
	*out_height = h;
	return SLIM_POLL_DONE;
}

static TImageDecoder
GIFDecoder_New(void *in_class)
{
	slim_handle h;
	slim_int lzw_size;
	TGIFDecoder *self;
	TGIFGraphicControlExtension *gce;

	SLIM_FROM_PUSH(SLIM_CODEC_FROM_GIF);
	lzw_size = LZWDecompressor_Size();
	if (lzw_size <= 0)
	  return slim_nil;
	h = slim_handle_alloc(sizeof(TGIFDecoder)+lzw_size);
	SLIM_FROM_POP();
	if (h == slim_nil)
		return slim_nil;
	self = slim_handle_locate(h);
	self->fBase.fClass = in_class;

	self->fState = SLIM_GIF_WANT_SIGNATURE;
	self->fFrames = 0;
	self->fDataStart = slim_nil;
	self->fDataNext = slim_nil;
	gce = &self->fImageInfo.fGraphicControlExtension;
	gce->fDisposalMethod = 0;
	gce->fTransparentColorFlag = 0;
	gce->fDelayTime = 0;
	self->fImageInfo.fImageDescriptor.fLocalCLUTFlag = 0;
	self->fImageInfo.fNetscapeExtension.fLoopCount = -1;
	self->fOutputWidth = -2; /* not yet set */
	self->fOutputHeight = -2; /* not yet set */
	TRect_SetXYWH(&self->fClipRect, 0, 0, -1, -1);

	self->fRestoreFrame = SLIM_GIF_RESTORE_FRAME_NODATA;

	slim_handle_unlocate(h);
	return (TImageDecoder)h;
}

static void
GIFDecoder_Delete(TImageDecoder in_decoder)
{
	slim_handle h;
	TGIFDecoder *self;
	h = (slim_handle)in_decoder;

	self = slim_handle_lock(h);
	if (self->fRestoreFrame == SLIM_GIF_RESTORE_FRAME_SELF)
		TWWWPixelMap_Finalize(&self->fRestorePixelMap);
	slim_handle_unlock(h);
	slim_handle_free(h);
}

static slim_int
GIFDecoder_Progress(TImageDecoder in_decoder, TWWWImage in_image,
	slim_byte *in_buf, slim_int in_cur_len, slim_int in_whole_len,
	slim_int in_output_width, slim_int in_output_height)
{
	TGIFDecoder *self;
	slim_int poll;
	iTWWWImage *image;
	slim_int consumed_len;
	slim_bool do_it_again;

	SLIM_ASSERT(in_output_width >= -1 && in_output_height >= -1);

	self = slim_handle_lock((slim_handle)in_decoder);
	if (self->fState == SLIM_GIF_FINISHED){
		slim_handle_unlock((slim_handle)in_decoder);
		return SLIM_POLL_DONE;
	}
	self->fImage = in_image;
	/* adjust pointers; in_buf may be different whenever called */
	consumed_len = self->fDataNext - self->fDataStart;
	if (in_cur_len > consumed_len + SLIM_GIF_MAX_CONSUME_LEN) {
		in_cur_len = consumed_len + SLIM_GIF_MAX_CONSUME_LEN;
		do_it_again = slim_true;
	} else {
		do_it_again = slim_false;
	}
	self->fDataNext = in_buf + consumed_len;
	self->fDataStart = in_buf;
	self->fDataTail = in_buf + in_cur_len;
	self->fEndOfData = (in_cur_len == in_whole_len);

	if (self->fImageInfo.fImageDescriptor.fLocalCLUTFlag)
		self->fImageInfo.fCLUT = self->fImageInfo.fLocalCLUT;
	else
		self->fImageInfo.fCLUT = self->fImageInfo.fGlobalCLUT;

	if (self->fOutputWidth == -2 && in_output_width >= -1)
		self->fOutputWidth = in_output_width;
	if (self->fOutputHeight == -2 && in_output_height >= -1)
		self->fOutputHeight = in_output_height;

	for (;;) {
		switch (self->fState) {
		case SLIM_GIF_WANT_SIGNATURE:
			poll = TGIFDecoder_ScanSignature(self);
			break;
		case SLIM_GIF_WANT_LOGICAL_SCREEN:
			poll = TGIFDecoder_ScanLogicalScreen(self);
			break;
		case SLIM_GIF_WANT_GLOBAL_CLUT:
			poll = TGIFDecoder_ScanGlobalCLUT(self);
			break;
		case SLIM_GIF_WANT_BLOCK_ID:
			poll = TGIFDecoder_ScanBlockID(self);
			break;
		case SLIM_GIF_WANT_EXTENSION_ID:
			poll = TGIFDecoder_ScanExtensionID(self);
			break;
		case SLIM_GIF_WANT_IMAGE_DESCRIPTOR:
			poll = TGIFDecoder_ScanImageDescriptor(self);
			break;
		case SLIM_GIF_WANT_GRAPHIC_CONTROL_EXTENSION:
			poll = TGIFDecoder_ScanGraphicControlExtension(self);
			break;
		case SLIM_GIF_WANT_APPLICATION_EXTENSION:
			poll = TGIFDecoder_ScanApplicationExtension(self);
			break;
		case SLIM_GIF_WANT_LOCAL_CLUT:
			poll = TGIFDecoder_ScanLocalCLUT(self);
			break;
		case SLIM_GIF_WANT_MINIMUM_CODE_SIZE:
			poll = TGIFDecoder_ScanMinimumCodeSize(self);
			break;
		case SLIM_GIF_WANT_IMAGE_BLOCKS:
			poll = TGIFDecoder_ScanImageBlocks(self);
			break;
		case SLIM_GIF_WANT_UNKNOWN_BLOCKS:
			poll = TGIFDecoder_ScanUnknownBlocks(self);
			break;
		case SLIM_GIF_TRAILER:
			poll = TGIFDecoder_Trailer(self);
			break;
		default:
			SLIM_ASSERT(slim_false);
			poll = SLIM_POLL_ERROR;
			break;
		}
		if (poll == SLIM_POLL_CONTINUE)
			continue;
		if (poll & SLIM_POLL_DONEBIT){
			if (self->fFrames > 0){
				image = TWWWImage_Locate(self->fImage);
				if (image->fLoops == -1){	/* loop count unknown */
					SLIM_ASSERT(self->fFrames == 1);
					image->fLoops = -2;		/* no animation */
				}
				TWWWImage_Unlocate(self->fImage);
			} else
				poll = SLIM_POLL_ERROR;
			self->fState = SLIM_GIF_FINISHED;
		}
		break;
	}
	slim_handle_unlock((slim_handle)in_decoder);
	if (do_it_again && poll == SLIM_POLL_SLEEP) {
		poll = SLIM_POLL_CONTINUE;
	}
	return poll;
}

static slim_int
GIFDecoder_SetClipRect(TImageDecoder in_decoder, TRect *in_clip_rect)
{
	TGIFDecoder *self;
	self = slim_handle_lock((slim_handle)in_decoder);
	TRect_SetRect(&self->fClipRect, in_clip_rect);
	slim_handle_unlock((slim_handle)in_decoder);
	return SLIM_E_OK;
}

static void
GIFDecoder_TidyFrame(TImageDecoder in_decoder, TWWWImage in_image, slim_int in_frame)
{
	TGIFDecoder *self;
	TWWWPixelMap *pixmap;
	self = slim_handle_lock((slim_handle)in_decoder);
	SLIM_ASSERT(in_frame >= 0);

#ifdef SLIM_CONFIG_DEBUG
	pixmap = TWWWImage_LockPixelMap(in_image, in_frame);
	SLIM_ASSERT(pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED);
	TWWWImage_UnlockPixelMap(in_image, in_frame);
#endif

	if (in_frame == self->fRestoreFrame) {
		pixmap = TWWWImage_LockPixelMap(in_image, in_frame);
		slim_memcpy(&self->fRestorePixelMap, pixmap, sizeof(TWWWPixelMap));
		TWWWPixelMap_Initialize(pixmap, pixmap->fPixelMapClassPool);
		TWWWImage_UnlockPixelMap(in_image, in_frame);
		self->fRestoreFrame = SLIM_GIF_RESTORE_FRAME_SELF;
	} else {
		TWWWImage_TidyFrame(in_image, in_frame);
	}
	slim_handle_unlock((slim_handle)in_decoder);
}

/* API */

SLIM_API void
GIFDecoder_Initialize(TGIFDecoderClass *in_class)
{
	in_class->fBase.fGetSizeProc = GIFDecoder_GetSize;
	in_class->fBase.fNewProc = GIFDecoder_New;
	in_class->fBase.fDeleteProc = GIFDecoder_Delete;
	in_class->fBase.fProgressProc = GIFDecoder_Progress;
	in_class->fBase.fSetClipRectProc = GIFDecoder_SetClipRect;
	in_class->fBase.fTidyFrameProc = GIFDecoder_TidyFrame;
	in_class->fDelayTimeUnit = 10;
	in_class->fDefaultDelayTime = 100;
}

SLIM_API void
GIFDecoder_Finalize(TGIFDecoderClass *in_class)
{
}

#endif /* SLIM_CONFIG_USE_GIF */
