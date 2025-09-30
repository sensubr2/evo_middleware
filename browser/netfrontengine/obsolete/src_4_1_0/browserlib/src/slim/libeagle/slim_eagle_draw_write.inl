/*
	slim_eagle_draw_write.inl
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
 */

/*
 * DO NOT EDIT! This file is generated automatically.
 * see make_draw_write.rb for detail.
 */


#ifdef SLIM_CONFIG_EAGLE_USE_ARGB32

/*
 *
 */
static slim_word
slim_eagle_compose_argb32(slim_int in_src_r, slim_int in_src_g, slim_int in_src_b, slim_int in_src_a, slim_word in_dst)
{

	slim_int dst_a, dst_r, dst_g, dst_b, src_r, src_g, src_b, a, r, g, b;

	SLIM_ASSERT(SLIM_EAGLE_OPACITY_TRANSP <= in_src_a && in_src_a <= SLIM_EAGLE_OPACITY_OPAQUE);

	dst_a = SLIM_EAGLE_PIXEL_PEEK_A_ARGB32(in_dst);
	dst_a = SLIM_COLOR_ALPHA_TO_OPAQUE(dst_a);
	dst_r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB32(in_dst);
	dst_g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB32(in_dst);
	dst_b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB32(in_dst);

	a = (SLIM_EAGLE_OPACITY_OPAQUE - in_src_a)*dst_a/SLIM_EAGLE_OPACITY_OPAQUE + in_src_a;
	SLIM_ASSERT(SLIM_EAGLE_OPACITY_TRANSP <= a && a <= SLIM_EAGLE_OPACITY_OPAQUE);
	
	if (SLIM_EAGLE_OPACITY_TRANSP == a) {
		r = dst_r;
		g = dst_g;
		b = dst_b;
	} else {
		dst_r = dst_a*dst_r/SLIM_EAGLE_OPACITY_OPAQUE;
		dst_g = dst_a*dst_g/SLIM_EAGLE_OPACITY_OPAQUE;
		dst_b = dst_a*dst_b/SLIM_EAGLE_OPACITY_OPAQUE;

		src_r = in_src_a*in_src_r/SLIM_EAGLE_OPACITY_OPAQUE;
		src_g = in_src_a*in_src_g/SLIM_EAGLE_OPACITY_OPAQUE;
		src_b = in_src_a*in_src_b/SLIM_EAGLE_OPACITY_OPAQUE;

		r = (SLIM_EAGLE_OPACITY_OPAQUE - in_src_a)*dst_r/SLIM_EAGLE_OPACITY_OPAQUE + src_r;
		g = (SLIM_EAGLE_OPACITY_OPAQUE - in_src_a)*dst_g/SLIM_EAGLE_OPACITY_OPAQUE + src_g;
		b = (SLIM_EAGLE_OPACITY_OPAQUE - in_src_a)*dst_b/SLIM_EAGLE_OPACITY_OPAQUE + src_b;

		r = r*SLIM_EAGLE_OPACITY_OPAQUE/a;
		g = g*SLIM_EAGLE_OPACITY_OPAQUE/a;
		b = b*SLIM_EAGLE_OPACITY_OPAQUE/a;
	}

	a = SLIM_COLOR_OPAQUE_TO_ALPHA(a);
	return slim_eagle_c2p_argb32(SLIM_COLOR_ARGB(a,r,g,b));

}



/*
 *
 * Writer : Solid
 * Pixel  : ARGB32
 *
 */

static void 
TPixelWriter_WL_SolidARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_Solid* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */











	self = (TPixelWriter_Solid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	src_pixel = slim_eagle_c2p_argb32(self->fColor);





	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			/* 
			 * pixel-put 
			 */

	

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */

		r = SLIM_COLOR_PEEK_RED(self->fColor);
		g = SLIM_COLOR_PEEK_GREEN(self->fColor);
		b = SLIM_COLOR_PEEK_BLUE(self->fColor);


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */




			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_SolidARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_Solid* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */










	self = (TPixelWriter_Solid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	r = SLIM_COLOR_PEEK_RED(self->fColor);
	g = SLIM_COLOR_PEEK_GREEN(self->fColor);
	b = SLIM_COLOR_PEEK_BLUE(self->fColor);
	src_pixel = slim_eagle_c2p_argb32(self->fColor);




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */



		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_Solid_ARGB32 = {
	SLIM_DRAW_PAINT_TYPE_SOLID,
	SLIM_WWWPIXMAP_ARGB32,
	TPixelWriter_WP_SolidARGB32,
	TPixelWriter_WL_SolidARGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB32



/*
 *
 * Writer : MaskSolid
 * Pixel  : ARGB32
 *
 */

static void 
TPixelWriter_WL_MaskSolidARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskSolid* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;









    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskSolid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	src_pixel = slim_eagle_c2p_argb32(self->fColor);



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;




	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */

		r = SLIM_COLOR_PEEK_RED(self->fColor);
		g = SLIM_COLOR_PEEK_GREEN(self->fColor);
		b = SLIM_COLOR_PEEK_BLUE(self->fColor);


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */



			/* TODO: handle mask */

			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_MaskSolidARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskSolid* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;









    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskSolid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	r = SLIM_COLOR_PEEK_RED(self->fColor);
	g = SLIM_COLOR_PEEK_GREEN(self->fColor);
	b = SLIM_COLOR_PEEK_BLUE(self->fColor);
	src_pixel = slim_eagle_c2p_argb32(self->fColor);



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;




	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */




		msk = msk_head + (ix*1 + iy*msk_rowbytes);
		msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskSolid_ARGB32 = {
	SLIM_DRAW_PAINT_TYPE_MASKSOLID,
	SLIM_WWWPIXMAP_ARGB32,
	TPixelWriter_WP_MaskSolidARGB32,
	TPixelWriter_WL_MaskSolidARGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB32



/*
 *
 * Writer : Image
 * Pixel  : ARGB32
 *
 */

static void 
TPixelWriter_WL_ImageARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_Image* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;









	self = (TPixelWriter_Image*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;









	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);

	

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB32(src_pixel);
			g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB32(src_pixel);
			b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB32(src_pixel);





			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_ImageARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_Image* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;








	self = (TPixelWriter_Image*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;








	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		src       = src_head + (ix*4 + iy*src_rowbytes);
		src_pixel = SLIM_PEEK_32_NE_AL(src);
		r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB32(src_pixel);        
		g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB32(src_pixel);        
		b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB32(src_pixel);




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_Image_ARGB32 = {
	SLIM_DRAW_PAINT_TYPE_IMAGE,
	SLIM_WWWPIXMAP_ARGB32,
	TPixelWriter_WP_ImageARGB32,
	TPixelWriter_WL_ImageARGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB32



/*
 *
 * Writer : MaskImage
 * Pixel  : ARGB32
 *
 */

static void 
TPixelWriter_WL_MaskImageARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskImage* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;







    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskImage*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB32(src_pixel);
			g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB32(src_pixel);
			b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB32(src_pixel);




			/* TODO: handle mask */

			msk = msk_head + (ix*4 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB32(msk);
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_MaskImageARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskImage* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;







    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskImage*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		src       = src_head + (ix*4 + iy*src_rowbytes);
		src_pixel = SLIM_PEEK_32_NE_AL(src);
		r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB32(src_pixel);        
		g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB32(src_pixel);        
		b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB32(src_pixel);





		msk = msk_head + (ix*4 + iy*msk_rowbytes);
		msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB32(msk);
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskImage_ARGB32 = {
	SLIM_DRAW_PAINT_TYPE_MASKIMAGE,
	SLIM_WWWPIXMAP_ARGB32,
	TPixelWriter_WP_MaskImageARGB32,
	TPixelWriter_WL_MaskImageARGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB32



/*
 *
 * Writer : LGrad
 * Pixel  : ARGB32
 *
 */

static void 
TPixelWriter_WL_LGradARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_LGrad* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;







	self = (TPixelWriter_LGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;









	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);

	

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*4 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_32_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB32(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB32(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB32(src_pixel);
			}





			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_LGradARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_LGrad* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;






	self = (TPixelWriter_LGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;








	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB32(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB32(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB32(src_pixel);
		}




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_LGrad_ARGB32 = {
	SLIM_DRAW_PAINT_TYPE_LGRAD,
	SLIM_WWWPIXMAP_ARGB32,
	TPixelWriter_WP_LGradARGB32,
	TPixelWriter_WL_LGradARGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB32



/*
 *
 * Writer : MaskLGrad
 * Pixel  : ARGB32
 *
 */

static void 
TPixelWriter_WL_MaskLGradARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskLGrad* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;





    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskLGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*4 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_32_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB32(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB32(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB32(src_pixel);
			}




			/* TODO: handle mask */

			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
			} else {
				msk = msk_head + (ix*4 + iy*msk_rowbytes);
				msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB32(msk);
			}
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_MaskLGradARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskLGrad* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;





    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskLGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB32(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB32(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB32(src_pixel);
		}





		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
			msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
		} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
			msk_pixel = SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
		} else {
			msk = msk_head + (ix*4 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB32(msk);
		}
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskLGrad_ARGB32 = {
	SLIM_DRAW_PAINT_TYPE_MASKLGRAD,
	SLIM_WWWPIXMAP_ARGB32,
	TPixelWriter_WP_MaskLGradARGB32,
	TPixelWriter_WL_MaskLGradARGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB32



/*
 *
 * Writer : RGrad
 * Pixel  : ARGB32
 *
 */

static void 
TPixelWriter_WL_RGradARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_RGrad* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;





	self = (TPixelWriter_RGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;





	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;





	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);

	

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*4 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_32_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB32(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB32(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB32(src_pixel);
			}





			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_RGradARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_RGrad* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;




	self = (TPixelWriter_RGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;





	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB32(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB32(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB32(src_pixel);
		}




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_RGrad_ARGB32 = {
	SLIM_DRAW_PAINT_TYPE_RGRAD,
	SLIM_WWWPIXMAP_ARGB32,
	TPixelWriter_WP_RGradARGB32,
	TPixelWriter_WL_RGradARGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB32



/*
 *
 * Writer : MaskRGrad
 * Pixel  : ARGB32
 *
 */

static void 
TPixelWriter_WL_MaskRGradARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskRGrad* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;



    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskRGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;



	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;





	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*4 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_32_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB32(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB32(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB32(src_pixel);
			}




			/* TODO: handle mask */

			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
			} else {
				msk = msk_head + (ix*4 + iy*msk_rowbytes);
				msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB32(msk);
			}
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_MaskRGradARGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskRGrad* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;



    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskRGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;



	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB32(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB32(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB32(src_pixel);
		}





		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
			msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
		} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
			msk_pixel = SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
		} else {
			msk = msk_head + (ix*4 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB32(msk);
		}
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskRGrad_ARGB32 = {
	SLIM_DRAW_PAINT_TYPE_MASKRGRAD,
	SLIM_WWWPIXMAP_ARGB32,
	TPixelWriter_WP_MaskRGradARGB32,
	TPixelWriter_WL_MaskRGradARGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB32

/*
 *
 */
static slim_word
slim_eagle_compose_rgb32(slim_int in_src_r, slim_int in_src_g, slim_int in_src_b, slim_int in_src_a, slim_word in_dst)
{

	/* almost copy from rgb32 */
	slim_int dst_r, dst_g, dst_b, r, g, b;

	SLIM_ASSERT(SLIM_EAGLE_OPACITY_TRANSP <= in_src_a && in_src_a <= SLIM_EAGLE_OPACITY_OPAQUE);

	dst_r = SLIM_EAGLE_PIXEL_PEEK_R_RGB32(in_dst);
	dst_g = SLIM_EAGLE_PIXEL_PEEK_G_RGB32(in_dst);
	dst_b = SLIM_EAGLE_PIXEL_PEEK_B_RGB32(in_dst);

	r = ((in_src_r - dst_r)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_r;
	g = ((in_src_g - dst_g)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_g;
	b = ((in_src_b - dst_b)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_b;

	return slim_eagle_c2p_rgb32(SLIM_COLOR_RGB(r,g,b));

}



/*
 *
 * Writer : Solid
 * Pixel  : RGB32
 *
 */

static void 
TPixelWriter_WL_SolidRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_Solid* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */











	self = (TPixelWriter_Solid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	src_pixel = slim_eagle_c2p_rgb32(self->fColor);





	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			/* 
			 * pixel-put 
			 */

	

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */

		r = SLIM_COLOR_PEEK_RED(self->fColor);
		g = SLIM_COLOR_PEEK_GREEN(self->fColor);
		b = SLIM_COLOR_PEEK_BLUE(self->fColor);


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */




			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_SolidRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_Solid* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */










	self = (TPixelWriter_Solid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	r = SLIM_COLOR_PEEK_RED(self->fColor);
	g = SLIM_COLOR_PEEK_GREEN(self->fColor);
	b = SLIM_COLOR_PEEK_BLUE(self->fColor);
	src_pixel = slim_eagle_c2p_rgb32(self->fColor);




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */



		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_Solid_RGB32 = {
	SLIM_DRAW_PAINT_TYPE_SOLID,
	SLIM_WWWPIXMAP_RGB32,
	TPixelWriter_WP_SolidRGB32,
	TPixelWriter_WL_SolidRGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB32



/*
 *
 * Writer : MaskSolid
 * Pixel  : RGB32
 *
 */

static void 
TPixelWriter_WL_MaskSolidRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskSolid* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;









    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskSolid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	src_pixel = slim_eagle_c2p_rgb32(self->fColor);



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;




	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */

		r = SLIM_COLOR_PEEK_RED(self->fColor);
		g = SLIM_COLOR_PEEK_GREEN(self->fColor);
		b = SLIM_COLOR_PEEK_BLUE(self->fColor);


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */



			/* TODO: handle mask */

			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_MaskSolidRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskSolid* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;









    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskSolid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	r = SLIM_COLOR_PEEK_RED(self->fColor);
	g = SLIM_COLOR_PEEK_GREEN(self->fColor);
	b = SLIM_COLOR_PEEK_BLUE(self->fColor);
	src_pixel = slim_eagle_c2p_rgb32(self->fColor);



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;




	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */




		msk = msk_head + (ix*1 + iy*msk_rowbytes);
		msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskSolid_RGB32 = {
	SLIM_DRAW_PAINT_TYPE_MASKSOLID,
	SLIM_WWWPIXMAP_RGB32,
	TPixelWriter_WP_MaskSolidRGB32,
	TPixelWriter_WL_MaskSolidRGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB32



/*
 *
 * Writer : Image
 * Pixel  : RGB32
 *
 */

static void 
TPixelWriter_WL_ImageRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_Image* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;









	self = (TPixelWriter_Image*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;









	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);

	

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB32(src_pixel);
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB32(src_pixel);
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB32(src_pixel);





			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_ImageRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_Image* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;








	self = (TPixelWriter_Image*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;








	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		src       = src_head + (ix*4 + iy*src_rowbytes);
		src_pixel = SLIM_PEEK_32_NE_AL(src);
		r = SLIM_EAGLE_PIXEL_PEEK_R_RGB32(src_pixel);        
		g = SLIM_EAGLE_PIXEL_PEEK_G_RGB32(src_pixel);        
		b = SLIM_EAGLE_PIXEL_PEEK_B_RGB32(src_pixel);




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_Image_RGB32 = {
	SLIM_DRAW_PAINT_TYPE_IMAGE,
	SLIM_WWWPIXMAP_RGB32,
	TPixelWriter_WP_ImageRGB32,
	TPixelWriter_WL_ImageRGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB32



/*
 *
 * Writer : MaskImage
 * Pixel  : RGB32
 *
 */

static void 
TPixelWriter_WL_MaskImageRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskImage* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;







    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskImage*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB32(src_pixel);
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB32(src_pixel);
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB32(src_pixel);




			/* TODO: handle mask */

			msk = msk_head + (ix*4 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB32(msk);
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_MaskImageRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskImage* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;







    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskImage*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		src       = src_head + (ix*4 + iy*src_rowbytes);
		src_pixel = SLIM_PEEK_32_NE_AL(src);
		r = SLIM_EAGLE_PIXEL_PEEK_R_RGB32(src_pixel);        
		g = SLIM_EAGLE_PIXEL_PEEK_G_RGB32(src_pixel);        
		b = SLIM_EAGLE_PIXEL_PEEK_B_RGB32(src_pixel);





		msk = msk_head + (ix*4 + iy*msk_rowbytes);
		msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB32(msk);
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskImage_RGB32 = {
	SLIM_DRAW_PAINT_TYPE_MASKIMAGE,
	SLIM_WWWPIXMAP_RGB32,
	TPixelWriter_WP_MaskImageRGB32,
	TPixelWriter_WL_MaskImageRGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB32



/*
 *
 * Writer : LGrad
 * Pixel  : RGB32
 *
 */

static void 
TPixelWriter_WL_LGradRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_LGrad* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;







	self = (TPixelWriter_LGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;









	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);

	

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*4 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_32_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_RGB32(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_RGB32(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_RGB32(src_pixel);
			}





			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_LGradRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_LGrad* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;






	self = (TPixelWriter_LGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;








	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB32(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB32(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB32(src_pixel);
		}




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_LGrad_RGB32 = {
	SLIM_DRAW_PAINT_TYPE_LGRAD,
	SLIM_WWWPIXMAP_RGB32,
	TPixelWriter_WP_LGradRGB32,
	TPixelWriter_WL_LGradRGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB32



/*
 *
 * Writer : MaskLGrad
 * Pixel  : RGB32
 *
 */

static void 
TPixelWriter_WL_MaskLGradRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskLGrad* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;





    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskLGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*4 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_32_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_RGB32(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_RGB32(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_RGB32(src_pixel);
			}




			/* TODO: handle mask */

			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
			} else {
				msk = msk_head + (ix*4 + iy*msk_rowbytes);
				msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB32(msk);
			}
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_MaskLGradRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskLGrad* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;





    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskLGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB32(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB32(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB32(src_pixel);
		}





		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
			msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
		} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
			msk_pixel = SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
		} else {
			msk = msk_head + (ix*4 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB32(msk);
		}
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskLGrad_RGB32 = {
	SLIM_DRAW_PAINT_TYPE_MASKLGRAD,
	SLIM_WWWPIXMAP_RGB32,
	TPixelWriter_WP_MaskLGradRGB32,
	TPixelWriter_WL_MaskLGradRGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB32



/*
 *
 * Writer : RGrad
 * Pixel  : RGB32
 *
 */

static void 
TPixelWriter_WL_RGradRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_RGrad* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;





	self = (TPixelWriter_RGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;





	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;





	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);

	

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*4 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_32_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_RGB32(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_RGB32(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_RGB32(src_pixel);
			}





			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_RGradRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_RGrad* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;




	self = (TPixelWriter_RGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;





	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB32(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB32(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB32(src_pixel);
		}




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_RGrad_RGB32 = {
	SLIM_DRAW_PAINT_TYPE_RGRAD,
	SLIM_WWWPIXMAP_RGB32,
	TPixelWriter_WP_RGradRGB32,
	TPixelWriter_WL_RGradRGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB32



/*
 *
 * Writer : MaskRGrad
 * Pixel  : RGB32
 *
 */

static void 
TPixelWriter_WL_MaskRGradRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskRGrad* self;
	slim_word   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;



    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskRGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;



	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;





	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_32_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*4 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_32_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_RGB32(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_RGB32(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_RGB32(src_pixel);
			}




			/* TODO: handle mask */

			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
			} else {
				msk = msk_head + (ix*4 + iy*msk_rowbytes);
				msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB32(msk);
			}
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_32_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_32_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 4;
		}

	}

}

static void
TPixelWriter_WP_MaskRGradRGB32(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskRGrad* self;
	slim_word dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;



    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskRGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;



	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*4 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_32_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB32(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB32(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB32(src_pixel);
		}





		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
			msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
		} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
			msk_pixel = SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
		} else {
			msk = msk_head + (ix*4 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB32(msk);
		}
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_32_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb32(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_32_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 4;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskRGrad_RGB32 = {
	SLIM_DRAW_PAINT_TYPE_MASKRGRAD,
	SLIM_WWWPIXMAP_RGB32,
	TPixelWriter_WP_MaskRGradRGB32,
	TPixelWriter_WL_MaskRGradRGB32
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB12

/*
 *
 */
static slim_half
slim_eagle_compose_rgb12(slim_int in_src_r, slim_int in_src_g, slim_int in_src_b, slim_int in_src_a, slim_half in_dst)
{

	/* almost copy from rgb32 */
	slim_int dst_r, dst_g, dst_b, r, g, b;

	SLIM_ASSERT(SLIM_EAGLE_OPACITY_TRANSP <= in_src_a && in_src_a <= SLIM_EAGLE_OPACITY_OPAQUE);

	dst_r = SLIM_EAGLE_PIXEL_PEEK_R_RGB12(in_dst);
	dst_g = SLIM_EAGLE_PIXEL_PEEK_G_RGB12(in_dst);
	dst_b = SLIM_EAGLE_PIXEL_PEEK_B_RGB12(in_dst);

	r = ((in_src_r - dst_r)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_r;
	g = ((in_src_g - dst_g)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_g;
	b = ((in_src_b - dst_b)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_b;

	return slim_eagle_c2p_rgb12(SLIM_COLOR_RGB(r,g,b));

}



/*
 *
 * Writer : Solid
 * Pixel  : RGB12
 *
 */

static void 
TPixelWriter_WL_SolidRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_Solid* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */











	self = (TPixelWriter_Solid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	src_pixel = slim_eagle_c2p_rgb12(self->fColor);





	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			/* 
			 * pixel-put 
			 */

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */

		r = SLIM_COLOR_PEEK_RED(self->fColor);
		g = SLIM_COLOR_PEEK_GREEN(self->fColor);
		b = SLIM_COLOR_PEEK_BLUE(self->fColor);


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */




			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_SolidRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_Solid* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */










	self = (TPixelWriter_Solid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	r = SLIM_COLOR_PEEK_RED(self->fColor);
	g = SLIM_COLOR_PEEK_GREEN(self->fColor);
	b = SLIM_COLOR_PEEK_BLUE(self->fColor);
	src_pixel = slim_eagle_c2p_rgb12(self->fColor);




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */



		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_Solid_RGB12 = {
	SLIM_DRAW_PAINT_TYPE_SOLID,
	SLIM_WWWPIXMAP_RGB12,
	TPixelWriter_WP_SolidRGB12,
	TPixelWriter_WL_SolidRGB12
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB12



/*
 *
 * Writer : MaskSolid
 * Pixel  : RGB12
 *
 */

static void 
TPixelWriter_WL_MaskSolidRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskSolid* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;









    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskSolid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	src_pixel = slim_eagle_c2p_rgb12(self->fColor);



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;




	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */

		r = SLIM_COLOR_PEEK_RED(self->fColor);
		g = SLIM_COLOR_PEEK_GREEN(self->fColor);
		b = SLIM_COLOR_PEEK_BLUE(self->fColor);


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */



			/* TODO: handle mask */

			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskSolidRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskSolid* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;









    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskSolid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	r = SLIM_COLOR_PEEK_RED(self->fColor);
	g = SLIM_COLOR_PEEK_GREEN(self->fColor);
	b = SLIM_COLOR_PEEK_BLUE(self->fColor);
	src_pixel = slim_eagle_c2p_rgb12(self->fColor);



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;




	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */




		msk = msk_head + (ix*1 + iy*msk_rowbytes);
		msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskSolid_RGB12 = {
	SLIM_DRAW_PAINT_TYPE_MASKSOLID,
	SLIM_WWWPIXMAP_RGB12,
	TPixelWriter_WP_MaskSolidRGB12,
	TPixelWriter_WL_MaskSolidRGB12
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB12



/*
 *
 * Writer : Image
 * Pixel  : RGB12
 *
 */

static void 
TPixelWriter_WL_ImageRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_Image* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;









	self = (TPixelWriter_Image*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;









	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB12(src_pixel);
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB12(src_pixel);
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB12(src_pixel);





			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_ImageRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_Image* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;








	self = (TPixelWriter_Image*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;








	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		src       = src_head + (ix*2 + iy*src_rowbytes);
		src_pixel = SLIM_PEEK_16_NE_AL(src);
		r = SLIM_EAGLE_PIXEL_PEEK_R_RGB12(src_pixel);        
		g = SLIM_EAGLE_PIXEL_PEEK_G_RGB12(src_pixel);        
		b = SLIM_EAGLE_PIXEL_PEEK_B_RGB12(src_pixel);




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_Image_RGB12 = {
	SLIM_DRAW_PAINT_TYPE_IMAGE,
	SLIM_WWWPIXMAP_RGB12,
	TPixelWriter_WP_ImageRGB12,
	TPixelWriter_WL_ImageRGB12
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB12



/*
 *
 * Writer : MaskImage
 * Pixel  : RGB12
 *
 */

static void 
TPixelWriter_WL_MaskImageRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskImage* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;







    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskImage*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB12(src_pixel);
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB12(src_pixel);
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB12(src_pixel);




			/* TODO: handle mask */

			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskImageRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskImage* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;







    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskImage*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		src       = src_head + (ix*2 + iy*src_rowbytes);
		src_pixel = SLIM_PEEK_16_NE_AL(src);
		r = SLIM_EAGLE_PIXEL_PEEK_R_RGB12(src_pixel);        
		g = SLIM_EAGLE_PIXEL_PEEK_G_RGB12(src_pixel);        
		b = SLIM_EAGLE_PIXEL_PEEK_B_RGB12(src_pixel);





		msk = msk_head + (ix*1 + iy*msk_rowbytes);
		msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskImage_RGB12 = {
	SLIM_DRAW_PAINT_TYPE_MASKIMAGE,
	SLIM_WWWPIXMAP_RGB12,
	TPixelWriter_WP_MaskImageRGB12,
	TPixelWriter_WL_MaskImageRGB12
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB12



/*
 *
 * Writer : LGrad
 * Pixel  : RGB12
 *
 */

static void 
TPixelWriter_WL_LGradRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_LGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;







	self = (TPixelWriter_LGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;









	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_RGB12(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_RGB12(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_RGB12(src_pixel);
			}





			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_LGradRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_LGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;






	self = (TPixelWriter_LGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;








	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB12(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB12(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB12(src_pixel);
		}




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_LGrad_RGB12 = {
	SLIM_DRAW_PAINT_TYPE_LGRAD,
	SLIM_WWWPIXMAP_RGB12,
	TPixelWriter_WP_LGradRGB12,
	TPixelWriter_WL_LGradRGB12
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB12



/*
 *
 * Writer : MaskLGrad
 * Pixel  : RGB12
 *
 */

static void 
TPixelWriter_WL_MaskLGradRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskLGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;





    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskLGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_RGB12(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_RGB12(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_RGB12(src_pixel);
			}




			/* TODO: handle mask */

			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
			} else {
				msk = msk_head + (ix*1 + iy*msk_rowbytes);
				msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			}
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskLGradRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskLGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;





    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskLGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB12(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB12(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB12(src_pixel);
		}





		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
			msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
		} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
			msk_pixel = SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
		} else {
			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		}
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskLGrad_RGB12 = {
	SLIM_DRAW_PAINT_TYPE_MASKLGRAD,
	SLIM_WWWPIXMAP_RGB12,
	TPixelWriter_WP_MaskLGradRGB12,
	TPixelWriter_WL_MaskLGradRGB12
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB12



/*
 *
 * Writer : RGrad
 * Pixel  : RGB12
 *
 */

static void 
TPixelWriter_WL_RGradRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_RGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;





	self = (TPixelWriter_RGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;





	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;





	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_RGB12(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_RGB12(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_RGB12(src_pixel);
			}





			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_RGradRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_RGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;




	self = (TPixelWriter_RGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;





	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB12(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB12(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB12(src_pixel);
		}




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_RGrad_RGB12 = {
	SLIM_DRAW_PAINT_TYPE_RGRAD,
	SLIM_WWWPIXMAP_RGB12,
	TPixelWriter_WP_RGradRGB12,
	TPixelWriter_WL_RGradRGB12
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB12



/*
 *
 * Writer : MaskRGrad
 * Pixel  : RGB12
 *
 */

static void 
TPixelWriter_WL_MaskRGradRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskRGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;



    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskRGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;



	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;





	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_RGB12(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_RGB12(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_RGB12(src_pixel);
			}




			/* TODO: handle mask */

			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
			} else {
				msk = msk_head + (ix*1 + iy*msk_rowbytes);
				msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			}
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskRGradRGB12(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskRGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;



    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskRGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;



	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB12(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB12(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB12(src_pixel);
		}





		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
			msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
		} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
			msk_pixel = SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
		} else {
			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		}
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb12(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskRGrad_RGB12 = {
	SLIM_DRAW_PAINT_TYPE_MASKRGRAD,
	SLIM_WWWPIXMAP_RGB12,
	TPixelWriter_WP_MaskRGradRGB12,
	TPixelWriter_WL_MaskRGradRGB12
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB16

/*
 *
 */
static slim_half
slim_eagle_compose_rgb16(slim_int in_src_r, slim_int in_src_g, slim_int in_src_b, slim_int in_src_a, slim_half in_dst)
{

	/* almost copy from rgb32 */
	slim_int dst_r, dst_g, dst_b, r, g, b;

	SLIM_ASSERT(SLIM_EAGLE_OPACITY_TRANSP <= in_src_a && in_src_a <= SLIM_EAGLE_OPACITY_OPAQUE);

	dst_r = SLIM_EAGLE_PIXEL_PEEK_R_RGB16(in_dst);
	dst_g = SLIM_EAGLE_PIXEL_PEEK_G_RGB16(in_dst);
	dst_b = SLIM_EAGLE_PIXEL_PEEK_B_RGB16(in_dst);

	r = ((in_src_r - dst_r)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_r;
	g = ((in_src_g - dst_g)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_g;
	b = ((in_src_b - dst_b)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_b;

	return slim_eagle_c2p_rgb16(SLIM_COLOR_RGB(r,g,b));

}



/*
 *
 * Writer : Solid
 * Pixel  : RGB16
 *
 */

static void 
TPixelWriter_WL_SolidRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_Solid* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */











	self = (TPixelWriter_Solid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	src_pixel = slim_eagle_c2p_rgb16(self->fColor);





	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			/* 
			 * pixel-put 
			 */

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */

		r = SLIM_COLOR_PEEK_RED(self->fColor);
		g = SLIM_COLOR_PEEK_GREEN(self->fColor);
		b = SLIM_COLOR_PEEK_BLUE(self->fColor);


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */




			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_SolidRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_Solid* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */










	self = (TPixelWriter_Solid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	r = SLIM_COLOR_PEEK_RED(self->fColor);
	g = SLIM_COLOR_PEEK_GREEN(self->fColor);
	b = SLIM_COLOR_PEEK_BLUE(self->fColor);
	src_pixel = slim_eagle_c2p_rgb16(self->fColor);




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */



		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_Solid_RGB16 = {
	SLIM_DRAW_PAINT_TYPE_SOLID,
	SLIM_WWWPIXMAP_RGB16,
	TPixelWriter_WP_SolidRGB16,
	TPixelWriter_WL_SolidRGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB16



/*
 *
 * Writer : MaskSolid
 * Pixel  : RGB16
 *
 */

static void 
TPixelWriter_WL_MaskSolidRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskSolid* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;









    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskSolid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	src_pixel = slim_eagle_c2p_rgb16(self->fColor);



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;




	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */

		r = SLIM_COLOR_PEEK_RED(self->fColor);
		g = SLIM_COLOR_PEEK_GREEN(self->fColor);
		b = SLIM_COLOR_PEEK_BLUE(self->fColor);


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */



			/* TODO: handle mask */

			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskSolidRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskSolid* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;









    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskSolid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	r = SLIM_COLOR_PEEK_RED(self->fColor);
	g = SLIM_COLOR_PEEK_GREEN(self->fColor);
	b = SLIM_COLOR_PEEK_BLUE(self->fColor);
	src_pixel = slim_eagle_c2p_rgb16(self->fColor);



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;




	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */




		msk = msk_head + (ix*1 + iy*msk_rowbytes);
		msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskSolid_RGB16 = {
	SLIM_DRAW_PAINT_TYPE_MASKSOLID,
	SLIM_WWWPIXMAP_RGB16,
	TPixelWriter_WP_MaskSolidRGB16,
	TPixelWriter_WL_MaskSolidRGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB16



/*
 *
 * Writer : Image
 * Pixel  : RGB16
 *
 */

static void 
TPixelWriter_WL_ImageRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_Image* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;









	self = (TPixelWriter_Image*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;









	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB16(src_pixel);
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB16(src_pixel);
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB16(src_pixel);





			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_ImageRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_Image* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;








	self = (TPixelWriter_Image*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;








	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		src       = src_head + (ix*2 + iy*src_rowbytes);
		src_pixel = SLIM_PEEK_16_NE_AL(src);
		r = SLIM_EAGLE_PIXEL_PEEK_R_RGB16(src_pixel);        
		g = SLIM_EAGLE_PIXEL_PEEK_G_RGB16(src_pixel);        
		b = SLIM_EAGLE_PIXEL_PEEK_B_RGB16(src_pixel);




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_Image_RGB16 = {
	SLIM_DRAW_PAINT_TYPE_IMAGE,
	SLIM_WWWPIXMAP_RGB16,
	TPixelWriter_WP_ImageRGB16,
	TPixelWriter_WL_ImageRGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB16



/*
 *
 * Writer : MaskImage
 * Pixel  : RGB16
 *
 */

static void 
TPixelWriter_WL_MaskImageRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskImage* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;







    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskImage*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB16(src_pixel);
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB16(src_pixel);
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB16(src_pixel);




			/* TODO: handle mask */

			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskImageRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskImage* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;







    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskImage*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		src       = src_head + (ix*2 + iy*src_rowbytes);
		src_pixel = SLIM_PEEK_16_NE_AL(src);
		r = SLIM_EAGLE_PIXEL_PEEK_R_RGB16(src_pixel);        
		g = SLIM_EAGLE_PIXEL_PEEK_G_RGB16(src_pixel);        
		b = SLIM_EAGLE_PIXEL_PEEK_B_RGB16(src_pixel);





		msk = msk_head + (ix*1 + iy*msk_rowbytes);
		msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskImage_RGB16 = {
	SLIM_DRAW_PAINT_TYPE_MASKIMAGE,
	SLIM_WWWPIXMAP_RGB16,
	TPixelWriter_WP_MaskImageRGB16,
	TPixelWriter_WL_MaskImageRGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB16



/*
 *
 * Writer : LGrad
 * Pixel  : RGB16
 *
 */

static void 
TPixelWriter_WL_LGradRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_LGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;







	self = (TPixelWriter_LGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;









	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_RGB16(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_RGB16(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_RGB16(src_pixel);
			}





			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_LGradRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_LGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;






	self = (TPixelWriter_LGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;








	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB16(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB16(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB16(src_pixel);
		}




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_LGrad_RGB16 = {
	SLIM_DRAW_PAINT_TYPE_LGRAD,
	SLIM_WWWPIXMAP_RGB16,
	TPixelWriter_WP_LGradRGB16,
	TPixelWriter_WL_LGradRGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB16



/*
 *
 * Writer : MaskLGrad
 * Pixel  : RGB16
 *
 */

static void 
TPixelWriter_WL_MaskLGradRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskLGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;





    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskLGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_RGB16(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_RGB16(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_RGB16(src_pixel);
			}




			/* TODO: handle mask */

			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
			} else {
				msk = msk_head + (ix*1 + iy*msk_rowbytes);
				msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			}
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskLGradRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskLGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;





    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskLGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB16(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB16(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB16(src_pixel);
		}





		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
			msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
		} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
			msk_pixel = SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
		} else {
			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		}
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskLGrad_RGB16 = {
	SLIM_DRAW_PAINT_TYPE_MASKLGRAD,
	SLIM_WWWPIXMAP_RGB16,
	TPixelWriter_WP_MaskLGradRGB16,
	TPixelWriter_WL_MaskLGradRGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB16



/*
 *
 * Writer : RGrad
 * Pixel  : RGB16
 *
 */

static void 
TPixelWriter_WL_RGradRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_RGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;





	self = (TPixelWriter_RGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;





	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;





	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_RGB16(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_RGB16(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_RGB16(src_pixel);
			}





			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_RGradRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_RGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;




	self = (TPixelWriter_RGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;





	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB16(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB16(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB16(src_pixel);
		}




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_RGrad_RGB16 = {
	SLIM_DRAW_PAINT_TYPE_RGRAD,
	SLIM_WWWPIXMAP_RGB16,
	TPixelWriter_WP_RGradRGB16,
	TPixelWriter_WL_RGradRGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_RGB16



/*
 *
 * Writer : MaskRGrad
 * Pixel  : RGB16
 *
 */

static void 
TPixelWriter_WL_MaskRGradRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskRGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;



    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskRGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;



	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;





	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_RGB16(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_RGB16(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_RGB16(src_pixel);
			}




			/* TODO: handle mask */

			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
			} else {
				msk = msk_head + (ix*1 + iy*msk_rowbytes);
				msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			}
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskRGradRGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskRGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;



    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskRGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;



	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_RGB16(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_RGB16(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_RGB16(src_pixel);
		}





		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
			msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
		} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
			msk_pixel = SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
		} else {
			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		}
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_rgb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskRGrad_RGB16 = {
	SLIM_DRAW_PAINT_TYPE_MASKRGRAD,
	SLIM_WWWPIXMAP_RGB16,
	TPixelWriter_WP_MaskRGradRGB16,
	TPixelWriter_WL_MaskRGradRGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB16

/*
 *
 */
static slim_half
slim_eagle_compose_argb16(slim_int in_src_r, slim_int in_src_g, slim_int in_src_b, slim_int in_src_a, slim_half in_dst)
{

	/* almost copy from rgb32 */
	slim_int dst_r, dst_g, dst_b, r, g, b;

	SLIM_ASSERT(SLIM_EAGLE_OPACITY_TRANSP <= in_src_a && in_src_a <= SLIM_EAGLE_OPACITY_OPAQUE);

	dst_r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(in_dst);
	dst_g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(in_dst);
	dst_b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(in_dst);

	r = ((in_src_r - dst_r)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_r;
	g = ((in_src_g - dst_g)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_g;
	b = ((in_src_b - dst_b)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_b;

	return slim_eagle_c2p_argb16(SLIM_COLOR_RGB(r,g,b));

}



/*
 *
 * Writer : Solid
 * Pixel  : ARGB16
 *
 */

static void 
TPixelWriter_WL_SolidARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_Solid* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */











	self = (TPixelWriter_Solid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	src_pixel = slim_eagle_c2p_argb16(self->fColor);





	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			/* 
			 * pixel-put 
			 */

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */

		r = SLIM_COLOR_PEEK_RED(self->fColor);
		g = SLIM_COLOR_PEEK_GREEN(self->fColor);
		b = SLIM_COLOR_PEEK_BLUE(self->fColor);


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */




			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_SolidARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_Solid* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */










	self = (TPixelWriter_Solid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	r = SLIM_COLOR_PEEK_RED(self->fColor);
	g = SLIM_COLOR_PEEK_GREEN(self->fColor);
	b = SLIM_COLOR_PEEK_BLUE(self->fColor);
	src_pixel = slim_eagle_c2p_argb16(self->fColor);




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */



		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_Solid_ARGB16 = {
	SLIM_DRAW_PAINT_TYPE_SOLID,
	SLIM_WWWPIXMAP_ARGB16,
	TPixelWriter_WP_SolidARGB16,
	TPixelWriter_WL_SolidARGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB16



/*
 *
 * Writer : MaskSolid
 * Pixel  : ARGB16
 *
 */

static void 
TPixelWriter_WL_MaskSolidARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskSolid* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;









    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskSolid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	src_pixel = slim_eagle_c2p_argb16(self->fColor);



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;




	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */

		r = SLIM_COLOR_PEEK_RED(self->fColor);
		g = SLIM_COLOR_PEEK_GREEN(self->fColor);
		b = SLIM_COLOR_PEEK_BLUE(self->fColor);


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */



			/* TODO: handle mask */

			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskSolidARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskSolid* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;









    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskSolid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	r = SLIM_COLOR_PEEK_RED(self->fColor);
	g = SLIM_COLOR_PEEK_GREEN(self->fColor);
	b = SLIM_COLOR_PEEK_BLUE(self->fColor);
	src_pixel = slim_eagle_c2p_argb16(self->fColor);



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;




	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */




		msk = msk_head + (ix*1 + iy*msk_rowbytes);
		msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskSolid_ARGB16 = {
	SLIM_DRAW_PAINT_TYPE_MASKSOLID,
	SLIM_WWWPIXMAP_ARGB16,
	TPixelWriter_WP_MaskSolidARGB16,
	TPixelWriter_WL_MaskSolidARGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB16



/*
 *
 * Writer : Image
 * Pixel  : ARGB16
 *
 */

static void 
TPixelWriter_WL_ImageARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_Image* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;









	self = (TPixelWriter_Image*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;









	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(src_pixel);
			g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(src_pixel);
			b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(src_pixel);





			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_ImageARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_Image* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;








	self = (TPixelWriter_Image*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;








	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		src       = src_head + (ix*2 + iy*src_rowbytes);
		src_pixel = SLIM_PEEK_16_NE_AL(src);
		r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(src_pixel);        
		g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(src_pixel);        
		b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(src_pixel);




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_Image_ARGB16 = {
	SLIM_DRAW_PAINT_TYPE_IMAGE,
	SLIM_WWWPIXMAP_ARGB16,
	TPixelWriter_WP_ImageARGB16,
	TPixelWriter_WL_ImageARGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB16



/*
 *
 * Writer : MaskImage
 * Pixel  : ARGB16
 *
 */

static void 
TPixelWriter_WL_MaskImageARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskImage* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;







    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskImage*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(src_pixel);
			g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(src_pixel);
			b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(src_pixel);




			/* TODO: handle mask */

			msk = msk_head + (ix*2 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB16(msk);
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskImageARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskImage* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;







    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskImage*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		src       = src_head + (ix*2 + iy*src_rowbytes);
		src_pixel = SLIM_PEEK_16_NE_AL(src);
		r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(src_pixel);        
		g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(src_pixel);        
		b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(src_pixel);





		msk = msk_head + (ix*2 + iy*msk_rowbytes);
		msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB16(msk);
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskImage_ARGB16 = {
	SLIM_DRAW_PAINT_TYPE_MASKIMAGE,
	SLIM_WWWPIXMAP_ARGB16,
	TPixelWriter_WP_MaskImageARGB16,
	TPixelWriter_WL_MaskImageARGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB16



/*
 *
 * Writer : LGrad
 * Pixel  : ARGB16
 *
 */

static void 
TPixelWriter_WL_LGradARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_LGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;







	self = (TPixelWriter_LGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;









	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(src_pixel);
			}





			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_LGradARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_LGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;






	self = (TPixelWriter_LGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;








	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(src_pixel);
		}




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_LGrad_ARGB16 = {
	SLIM_DRAW_PAINT_TYPE_LGRAD,
	SLIM_WWWPIXMAP_ARGB16,
	TPixelWriter_WP_LGradARGB16,
	TPixelWriter_WL_LGradARGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB16



/*
 *
 * Writer : MaskLGrad
 * Pixel  : ARGB16
 *
 */

static void 
TPixelWriter_WL_MaskLGradARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskLGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;





    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskLGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(src_pixel);
			}




			/* TODO: handle mask */

			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
			} else {
				msk = msk_head + (ix*2 + iy*msk_rowbytes);
				msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB16(msk);
			}
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskLGradARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskLGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;





    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskLGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(src_pixel);
		}





		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
			msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
		} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
			msk_pixel = SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
		} else {
			msk = msk_head + (ix*2 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB16(msk);
		}
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskLGrad_ARGB16 = {
	SLIM_DRAW_PAINT_TYPE_MASKLGRAD,
	SLIM_WWWPIXMAP_ARGB16,
	TPixelWriter_WP_MaskLGradARGB16,
	TPixelWriter_WL_MaskLGradARGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB16



/*
 *
 * Writer : RGrad
 * Pixel  : ARGB16
 *
 */

static void 
TPixelWriter_WL_RGradARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_RGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;





	self = (TPixelWriter_RGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;





	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;





	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(src_pixel);
			}





			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_RGradARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_RGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;




	self = (TPixelWriter_RGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;





	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(src_pixel);
		}




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_RGrad_ARGB16 = {
	SLIM_DRAW_PAINT_TYPE_RGRAD,
	SLIM_WWWPIXMAP_ARGB16,
	TPixelWriter_WP_RGradARGB16,
	TPixelWriter_WL_RGradARGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_ARGB16



/*
 *
 * Writer : MaskRGrad
 * Pixel  : ARGB16
 *
 */

static void 
TPixelWriter_WL_MaskRGradARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskRGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;



    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskRGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;



	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;





	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(src_pixel);
			}




			/* TODO: handle mask */

			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
			} else {
				msk = msk_head + (ix*2 + iy*msk_rowbytes);
				msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB16(msk);
			}
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskRGradARGB16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskRGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;



    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskRGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;



	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(src_pixel);
		}





		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
			msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
		} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
			msk_pixel = SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
		} else {
			msk = msk_head + (ix*2 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_ARGB16(msk);
		}
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_argb16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskRGrad_ARGB16 = {
	SLIM_DRAW_PAINT_TYPE_MASKRGRAD,
	SLIM_WWWPIXMAP_ARGB16,
	TPixelWriter_WP_MaskRGradARGB16,
	TPixelWriter_WL_MaskRGradARGB16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_SPECIAL16

/*
 *
 */
static slim_half
slim_eagle_compose_special16(slim_int in_src_r, slim_int in_src_g, slim_int in_src_b, slim_int in_src_a, slim_half in_dst)
{

	/* almost copy from rgb32 */
	slim_int dst_r, dst_g, dst_b, r, g, b;

	SLIM_ASSERT(SLIM_EAGLE_OPACITY_TRANSP <= in_src_a && in_src_a <= SLIM_EAGLE_OPACITY_OPAQUE);

	dst_r = SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(in_dst);
	dst_g = SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(in_dst);
	dst_b = SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(in_dst);

	r = ((in_src_r - dst_r)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_r;
	g = ((in_src_g - dst_g)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_g;
	b = ((in_src_b - dst_b)*in_src_a)/SLIM_EAGLE_OPACITY_OPAQUE + dst_b;

	return slim_eagle_c2p_special16(SLIM_COLOR_RGB(r,g,b));

}



/*
 *
 * Writer : Solid
 * Pixel  : SPECIAL16
 *
 */

static void 
TPixelWriter_WL_SolidSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_Solid* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */











	self = (TPixelWriter_Solid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	src_pixel = slim_eagle_c2p_special16(self->fColor);





	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			/* 
			 * pixel-put 
			 */

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */

		r = SLIM_COLOR_PEEK_RED(self->fColor);
		g = SLIM_COLOR_PEEK_GREEN(self->fColor);
		b = SLIM_COLOR_PEEK_BLUE(self->fColor);


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */




			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_SolidSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_Solid* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */










	self = (TPixelWriter_Solid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	r = SLIM_COLOR_PEEK_RED(self->fColor);
	g = SLIM_COLOR_PEEK_GREEN(self->fColor);
	b = SLIM_COLOR_PEEK_BLUE(self->fColor);
	src_pixel = slim_eagle_c2p_special16(self->fColor);




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */



		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_Solid_SPECIAL16 = {
	SLIM_DRAW_PAINT_TYPE_SOLID,
	SLIM_WWWPIXMAP_SPECIAL16,
	TPixelWriter_WP_SolidSPECIAL16,
	TPixelWriter_WL_SolidSPECIAL16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_SPECIAL16



/*
 *
 * Writer : MaskSolid
 * Pixel  : SPECIAL16
 *
 */

static void 
TPixelWriter_WL_MaskSolidSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskSolid* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;









    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskSolid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	src_pixel = slim_eagle_c2p_special16(self->fColor);



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;




	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */

		r = SLIM_COLOR_PEEK_RED(self->fColor);
		g = SLIM_COLOR_PEEK_GREEN(self->fColor);
		b = SLIM_COLOR_PEEK_BLUE(self->fColor);


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */



			/* TODO: handle mask */

			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskSolidSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskSolid* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;









    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskSolid*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */

	r = SLIM_COLOR_PEEK_RED(self->fColor);
	g = SLIM_COLOR_PEEK_GREEN(self->fColor);
	b = SLIM_COLOR_PEEK_BLUE(self->fColor);
	src_pixel = slim_eagle_c2p_special16(self->fColor);



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;




	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */




		msk = msk_head + (ix*1 + iy*msk_rowbytes);
		msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskSolid_SPECIAL16 = {
	SLIM_DRAW_PAINT_TYPE_MASKSOLID,
	SLIM_WWWPIXMAP_SPECIAL16,
	TPixelWriter_WP_MaskSolidSPECIAL16,
	TPixelWriter_WL_MaskSolidSPECIAL16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_SPECIAL16



/*
 *
 * Writer : Image
 * Pixel  : SPECIAL16
 *
 */

static void 
TPixelWriter_WL_ImageSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_Image* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;









	self = (TPixelWriter_Image*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;









	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(src_pixel);
			g = SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(src_pixel);
			b = SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(src_pixel);





			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_ImageSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_Image* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;








	self = (TPixelWriter_Image*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;








	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		src       = src_head + (ix*2 + iy*src_rowbytes);
		src_pixel = SLIM_PEEK_16_NE_AL(src);
		r = SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(src_pixel);        
		g = SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(src_pixel);        
		b = SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(src_pixel);




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_Image_SPECIAL16 = {
	SLIM_DRAW_PAINT_TYPE_IMAGE,
	SLIM_WWWPIXMAP_SPECIAL16,
	TPixelWriter_WP_ImageSPECIAL16,
	TPixelWriter_WL_ImageSPECIAL16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_SPECIAL16



/*
 *
 * Writer : MaskImage
 * Pixel  : SPECIAL16
 *
 */

static void 
TPixelWriter_WL_MaskImageSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskImage* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;







    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskImage*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(src_pixel);
			g = SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(src_pixel);
			b = SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(src_pixel);




			/* TODO: handle mask */

			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskImageSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskImage* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;







    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskImage*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */


			ix = SLIM_FXP_IFLOOR(t_src.fX);
			ix = SLIM_CLAMP(ix, 0, max_x);
			iy = SLIM_FXP_IFLOOR(t_src.fY);
			iy = SLIM_CLAMP(iy, 0, max_y);



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		src       = src_head + (ix*2 + iy*src_rowbytes);
		src_pixel = SLIM_PEEK_16_NE_AL(src);
		r = SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(src_pixel);        
		g = SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(src_pixel);        
		b = SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(src_pixel);





		msk = msk_head + (ix*1 + iy*msk_rowbytes);
		msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskImage_SPECIAL16 = {
	SLIM_DRAW_PAINT_TYPE_MASKIMAGE,
	SLIM_WWWPIXMAP_SPECIAL16,
	TPixelWriter_WP_MaskImageSPECIAL16,
	TPixelWriter_WL_MaskImageSPECIAL16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_SPECIAL16



/*
 *
 * Writer : LGrad
 * Pixel  : SPECIAL16
 *
 */

static void 
TPixelWriter_WL_LGradSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_LGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;







	self = (TPixelWriter_LGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;









	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(src_pixel);
			}





			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_LGradSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_LGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;






	self = (TPixelWriter_LGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;








	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(src_pixel);
		}




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_LGrad_SPECIAL16 = {
	SLIM_DRAW_PAINT_TYPE_LGRAD,
	SLIM_WWWPIXMAP_SPECIAL16,
	TPixelWriter_WP_LGradSPECIAL16,
	TPixelWriter_WL_LGradSPECIAL16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_SPECIAL16



/*
 *
 * Writer : MaskLGrad
 * Pixel  : SPECIAL16
 *
 */

static void 
TPixelWriter_WL_MaskLGradSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskLGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;





    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskLGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;







	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(src_pixel);
			}




			/* TODO: handle mask */

			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
			} else {
				msk = msk_head + (ix*1 + iy*msk_rowbytes);
				msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			}
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskLGradSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskLGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;





    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskLGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;






	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */




			ix = SLIM_FXP_IFLOOR(t_src.fX);
			iy = 0;




			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(src_pixel);
		}





		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
			msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
		} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
			msk_pixel = SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
		} else {
			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		}
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskLGrad_SPECIAL16 = {
	SLIM_DRAW_PAINT_TYPE_MASKLGRAD,
	SLIM_WWWPIXMAP_SPECIAL16,
	TPixelWriter_WP_MaskLGradSPECIAL16,
	TPixelWriter_WL_MaskLGradSPECIAL16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_SPECIAL16



/*
 *
 * Writer : RGrad
 * Pixel  : SPECIAL16
 *
 */

static void 
TPixelWriter_WL_RGradSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_RGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;





	self = (TPixelWriter_RGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;





	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;





	if (SLIM_EAGLE_OPACITY_OPAQUE == in_a) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(src_pixel);
			}





			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_RGradSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_RGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;




	self = (TPixelWriter_RGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;





	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(src_pixel);
		}




		src_alpha = *in_a;


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_RGrad_SPECIAL16 = {
	SLIM_DRAW_PAINT_TYPE_RGRAD,
	SLIM_WWWPIXMAP_SPECIAL16,
	TPixelWriter_WP_RGradSPECIAL16,
	TPixelWriter_WL_RGradSPECIAL16
};

#endif



#ifdef SLIM_CONFIG_EAGLE_USE_SPECIAL16



/*
 *
 * Writer : MaskRGrad
 * Pixel  : SPECIAL16
 *
 */

static void 
TPixelWriter_WL_MaskRGradSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len)
{
	slim_int     i;
	slim_byte*   dst;
	slim_opacity src_alpha;
	slim_word    r, g, b;
	TPixelWriter_MaskRGrad* self;
	slim_half   dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;



    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int msk_rowbytes;



	self = (TPixelWriter_MaskRGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;



	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;





	if (slim_false) {


		/* can just copy if color is fully opaque and with no mask*/
	
		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));
			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				ix = SLIM_CLAMP(ix, 0, max_x);
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * pixel-put 
			 */

			src = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);

	

			SLIM_ASSERT(slim_false);

			
			SLIM_POKE_16_NE_AL(dst, src_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	} else {

		src_alpha = in_a;

		/* 
		 * pre-loop hook
		 */


		for (i=0; i<in_len; ++i) {
			SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, (slim_byte*)dst));

			/* 
			 * pre-write hook
			 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



			/* 
			 * src-pixel computation (done at setup when "Solid")
			 */


			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
			} else {
				src = src_head + (ix*2 + iy*src_rowbytes);
				src_pixel = SLIM_PEEK_16_NE_AL(src);
				r = SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(src_pixel);        
				g = SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(src_pixel);        
				b = SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(src_pixel);
			}




			/* TODO: handle mask */

			if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
			} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
			} else {
				msk = msk_head + (ix*1 + iy*msk_rowbytes);
				msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
			}
			src_alpha = msk_pixel*in_a/SLIM_EAGLE_OPACITY_OPAQUE;



			dst_pixel = SLIM_PEEK_16_NE_AL(dst);
			dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);	
			SLIM_POKE_16_NE_AL(dst, dst_pixel);

			/* 
			 * post-write hook
			 */

			TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


			dst += 2;
		}

	}

}

static void
TPixelWriter_WP_MaskRGradSPECIAL16(TPixelWriter* base, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len)
{
	slim_int i;
	slim_byte* dst;
	slim_opacity src_alpha;
	slim_word r, g, b;
	TPixelWriter_MaskRGrad* self;
	slim_half dst_pixel, src_pixel;

	/*
	 * type specific variable declaration
	 */

	TFXPTuple  t_src, t_tmp;
	slim_int   ix, iy, max_x, max_y;



	slim_byte *src, *src_head;
	slim_int  src_rowbytes;



	slim_int   mx;



	slim_fxp   dist;
	TFXPTuple  fdir;
	slim_bool  fgiven;



    slim_word msk_pixel;
	slim_byte *msk, *msk_head;
	slim_int  msk_rowbytes;


	self = (TPixelWriter_MaskRGrad*)base;
	dst  = TPixelMapView_Seek(self->fBase.fTarget, in_x, in_y);

	/*
	 * type specific setup
	 */



	t_src = self->fCursor.fOrigin;
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDX.fX, in_x);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDX.fY, in_x);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	SLIM_FXP_IMUL(t_tmp.fX, self->fCursor.fDY.fX, in_y);
	SLIM_FXP_IMUL(t_tmp.fY, self->fCursor.fDY.fY, in_y);
	TFXPTuple_SetAdd(&t_src, &t_src, &t_tmp);
	max_x = self->fCursor.fWidth-1;
	max_y = self->fCursor.fHeight-1;


	src_head     = self->fCursor.fPixels;
	src_rowbytes = self->fCursor.fRowBytes;



	msk_head     = self->fCursor.fMasks;
	msk_rowbytes = self->fCursor.fMaskRowBytes;



	fdir    = self->fCursor.fFocalDir;
	fgiven  = self->fCursor.fFocalGiven;




	for (i=0; i<in_len; ++i) {
		SLIM_ASSERT(TPixelMapView_IsSafe(self->fBase.fTarget, dst));

		/* 
		 * pre-write hook
		 */






			if (!fgiven) {
				TFXPTuple_Length(&t_src, &dist);
			} else {
				slim_fxp max_x_fxp;
				SLIM_FXP_SET_INT(max_x_fxp, max_x);
				slim_eagle_compute_ring_radius(&fdir, &t_src, max_x_fxp, &dist);
			}
			ix = SLIM_FXP_IFLOOR(dist);
			iy = 0;


			switch (self->fSpread) {
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD:
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT:
				if (ix < 0) {
					ix = max_x - SLIM_ABS(ix)%max_x;
				} else {
					ix = ix%max_x;
				}
				break;
			case SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT:
				ix = SLIM_ABS(ix);
				mx = ix/max_x;
				ix = ix%max_x;
				if (mx%2) {
					ix = max_x - ix;
				}
				break;	
			default:
				SLIM_ASSERT(slim_false);
				break;
			}



		/* 
		 * src-pixel computation (done at setup when "Solid")
		 */


		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
				r = SLIM_COLOR_PEEK_RED(self->fLastStopColor);        
				g = SLIM_COLOR_PEEK_GREEN(self->fLastStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fLastStopColor);
		}  else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
				r = SLIM_COLOR_PEEK_RED(self->fFirstStopColor);
				g = SLIM_COLOR_PEEK_GREEN(self->fFirstStopColor);
				b = SLIM_COLOR_PEEK_BLUE(self->fFirstStopColor);
		} else{
			src       = src_head + (ix*2 + iy*src_rowbytes);
			src_pixel = SLIM_PEEK_16_NE_AL(src);
			r = SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(src_pixel);        
			g = SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(src_pixel);        
			b = SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(src_pixel);
		}





		if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix > max_x)) {
			msk_pixel =  SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fLastStopColor));
		} else if ((self->fSpread == SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD) && (ix < 0)) {
			msk_pixel = SLIM_COLOR_OPAQUE_TO_ALPHA(SLIM_COLOR_PEEK_ALPHA(self->fFirstStopColor));
		} else {
			msk = msk_head + (ix*1 + iy*msk_rowbytes);
			msk_pixel = SLIM_EAGLE_PEEK_OPACITY_INDEX8(msk);
		}
		src_alpha = msk_pixel*(*in_a)/SLIM_EAGLE_OPACITY_OPAQUE;
 


		dst_pixel = SLIM_PEEK_16_NE_AL(dst);
		dst_pixel = slim_eagle_compose_special16(r, g, b, src_alpha, dst_pixel);
		SLIM_POKE_16_NE_AL(dst, dst_pixel);

		/* 
		 * post-write hook
		 */

		TFXPTuple_SetAdd(&t_src, &t_src, &(self->fCursor.fDX));


		dst += 2;
		in_a++;
	}

}

/* class constant */
SLIM_PRIVATE SLIM_ROM TPixelWriterClass cSlim_PixelWriterClass_MaskRGrad_SPECIAL16 = {
	SLIM_DRAW_PAINT_TYPE_MASKRGRAD,
	SLIM_WWWPIXMAP_SPECIAL16,
	TPixelWriter_WP_MaskRGradSPECIAL16,
	TPixelWriter_WL_MaskRGradSPECIAL16
};

#endif

