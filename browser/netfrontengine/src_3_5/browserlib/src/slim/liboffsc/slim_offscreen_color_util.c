/*
	slim_pixmap_offscreen.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/libcodec.h>

#ifdef SLIM_CONFIG_USE_OFFSCREEN

#define SLIM_COLOR_FAST_CONVERT
#define SLIM_COLOR_FAST_COMPOSITE

#define SLIM_COLORTYPEDB_BIT_A 0
#define SLIM_COLORTYPEDB_BIT_R 1
#define SLIM_COLORTYPEDB_BIT_G 2
#define SLIM_COLORTYPEDB_BIT_B 3
#define SLIM_COLORTYPEDB_MASK_A 4
#define SLIM_COLORTYPEDB_MASK_R 5
#define SLIM_COLORTYPEDB_MASK_G 6
#define SLIM_COLORTYPEDB_MASK_B 7
#define SLIM_COLORTYPEDB_SHIFT_A 8
#define SLIM_COLORTYPEDB_SHIFT_R 9
#define SLIM_COLORTYPEDB_SHIFT_G 10
#define SLIM_COLORTYPEDB_SHIFT_B 11

/* Ugh!: This depends on SLIM_WWWPIXMAP_XXX declarations. */
SLIM_PRIVATE SLIM_ROM slim_int cSlim_ColorTypeDatabase[SLIM_WWWPIXMAP_TYPES][12] = {
	/*
         bit    |         mask          |     shift
	 A  R  G  B |  A     R     G     B  | A   R   G   B
	*/
	{0, 0, 0, 0, 0x00, 0x00, 0x00, 0x00,  0,  0,  0,  0}, /* SLIM_WWWPIXMAP_TYPE_UNKNOWN */
#ifdef SLIM_CONFIG_COLOR_RGB
	{0, 8, 8, 8, 0x00, 0xFF, 0xFF, 0xFF,  0, 16,  8,  0}, /* SLIM_WWWPIXMAP_RGB32 */
	{8, 8, 8, 8, 0xFF, 0xFF, 0xFF, 0xFF, 24, 16,  8,  0}, /* SLIM_WWWPIXMAP_ARGB32 */
	{0, 8, 8, 8, 0x00, 0xFF, 0xFF, 0xFF,  0, 16,  8,  0}, /* SLIM_WWWPIXMAP_RGB32MASK */
#endif
#ifdef SLIM_CONFIG_COLOR_BGR
	{0, 8, 8, 8, 0x00, 0xFF, 0xFF, 0xFF,  0,  0,  8, 16}, /* SLIM_WWWPIXMAP_RGB32 */
	{8, 8, 8, 8, 0xFF, 0xFF, 0xFF, 0xFF, 24,  0,  8, 16}, /* SLIM_WWWPIXMAP_ARGB32 */
	{0, 8, 8, 8, 0x00, 0xFF, 0xFF, 0xFF,  0,  0,  8, 16}, /* SLIM_WWWPIXMAP_RGB32MASK */
#endif
	{0, 5, 6, 5, 0x00, 0x1F, 0x3F, 0x1F,  0, 11,  5,  0}, /* SLIM_WWWPIXMAP_RGB16 */
	{0, 5, 6, 5, 0x00, 0x1F, 0x3F, 0x1F,  0, 11,  5,  0}, /* SLIM_WWWPIXMAP_RGB16_RE */
	{1, 5, 5, 5, 0x01, 0x1F, 0x1F, 0x1F, 15, 10,  5,  0}, /* SLIM_WWWPIXMAP_ARGB16 */
	{1, 5, 5, 5, 0x01, 0x1F, 0x1F, 0x1F, 15, 10,  5,  0}, /* SLIM_WWWPIXMAP_ARGB16_RE */
	{0, 5, 6, 5, 0x00, 0x1F, 0x3F, 0x1F,  0, 11,  5,  0}, /* SLIM_WWWPIXMAP_RGB16MASK */
	{0, 5, 6, 5, 0x00, 0x1F, 0x3F, 0x1F,  0, 11,  5,  0}, /* SLIM_WWWPIXMAP_RGB16MASK_RE */
	{1, 5, 5, 5, 0x01, 0x1F, 0x1F, 0x1F,  5, 11,  6,  0}, /* SLIM_WWWPIXMAP_RGAB16 */
	{0, 4, 4, 4, 0x00, 0x0F, 0x0F, 0x0F,  0,  8,  4,  0}, /* SLIM_WWWPIXMAP_RGB12 */
	{4, 4, 4, 4, 0x0F, 0x0F, 0x0F, 0x0F, 12,  8,  4,  0}, /* SLIM_WWWPIXMAP_ARGB12 */
	{0, 4, 4, 4, 0x00, 0x0F, 0x0F, 0x0F,  0,  8,  4,  0}, /* SLIM_WWWPIXMAP_RGB12MASK */
	{0, 3, 3, 2, 0x00, 0x07, 0x07, 0x03,  0,  5,  2,  0}, /* SLIM_WWWPIXMAP_RGB8 */
	{2, 2, 2, 2, 0x03, 0x03, 0x03, 0x03,  6,  4,  2,  0}, /* SLIM_WWWPIXMAP_ARGB8 */
	{0, 3, 3, 2, 0x00, 0x07, 0x07, 0x03,  0,  5,  2,  0}, /* SLIM_WWWPIXMAP_RGB8MASK */
	{0, 0, 0, 0, 0x00, 0x00, 0x00, 0x00,  0,  0,  0,  0}, /* SLIM_WWWPIXMAP_RGB8_PAL216 */
	{0, 0, 0, 0, 0x00, 0x00, 0x00, 0x00,  0,  0,  0,  0}, /* SLIM_WWWPIXMAP_ARGB8_PAL216 */
	{0, 0, 0, 0, 0x00, 0x00, 0x00, 0x00,  0,  0,  0,  0}, /* SLIM_WWWPIXMAP_RGB8MASK_PAL216 */
	{0, 0, 0, 0, 0x00, 0x00, 0x00, 0x00,  0,  0,  0,  0}, /* SLIM_WWWPIXMAP_CLUTINDEX */
	{0, 0, 0, 0, 0x00, 0x00, 0x00, 0x00,  0,  0,  0,  0}, /* SLIM_WWWPIXMAP_INDEX8 */
	{0, 0, 0, 0, 0x00, 0x00, 0x00, 0x00,  0,  0,  0,  0}, /* SLIM_WWWPIXMAP_INDEX4 */
	{0, 0, 0, 0, 0x00, 0x00, 0x00, 0x00,  0,  0,  0,  0}, /* SLIM_WWWPIXMAP_INDEX2 */
	{0, 0, 0, 0, 0x00, 0x00, 0x00, 0x00,  0,  0,  0,  0}, /* SLIM_WWWPIXMAP_INDEX1 */
	{0, 8, 8, 8, 0x00, 0xFF, 0xFF, 0xFF,  0,  0,  8, 16}, /* SLIM_WWWPIXMAP_SPECIAL32 */ /* sample */
	{0, 8, 8, 8, 0x00, 0xFF, 0xFF, 0xFF,  0,  0,  8, 16}, /* SLIM_WWWPIXMAP_SPECIAL32MASK */ /* sample */
	{0, 0, 0, 0, 0x00, 0x00, 0x00, 0x00,  0,  0,  0,  0}, /* SLIM_WWWPIXMAP_SPECIAL16 */
	{0, 0, 0, 0, 0x00, 0x00, 0x00, 0x00,  0,  0,  0,  0}, /* SLIM_WWWPIXMAP_SPECIAL16MASK */
	{0, 0, 0, 0, 0x00, 0x00, 0x00, 0x00,  0,  0,  0,  0}, /* SLIM_WWWPIXMAP_SPECIAL8 */
	{0, 0, 0, 0, 0x00, 0x00, 0x00, 0x00,  0,  0,  0,  0}  /* SLIM_WWWPIXMAP_SPECIAL8MASK */
};

#define SLIM_COLOR_REDUCE_ALPHA(a, type) ((a) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_A] >> 8)
#define SLIM_COLOR_REDUCE_RED(r, type) ((r) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_R] >> 8)
#define SLIM_COLOR_REDUCE_GREEN(g, type) ((g) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_G] >> 8)
#define SLIM_COLOR_REDUCE_BLUE(b, type) ((b) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_B] >> 8)
#define SLIM_COLOR_REDUCE_ARGB(a, r, g, b, type) (\
	(SLIM_COLOR_REDUCE_ALPHA((a), (type)) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_A]) |\
	(SLIM_COLOR_REDUCE_RED((r), (type)) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_R]) |\
	(SLIM_COLOR_REDUCE_GREEN((g), (type)) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_G]) |\
	(SLIM_COLOR_REDUCE_BLUE((b), (type)) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_B]))
#define SLIM_COLOR_REDUCE_ARGB_TO_ARGB16(a, r, g, b) ((SLIM_COLOR_ALPHA_IS_OPAQUE((a)) ? 0 : (1 << 15)) | ((r) >> 3) << 10 | ((g) >> 3) << 5 | (b) >> 3)
#define SLIM_COLOR_REDUCE_ARGB_TO_RGAB16(a, r, g, b) ((SLIM_COLOR_ALPHA_IS_OPAQUE((a)) ? (1 << 5) : 0) | ((r) >> 3) << 11 | ((g) >> 3) << 6 | (b) >> 3)
#define SLIM_COLOR_REDUCE(c, type) (SLIM_COLOR_REDUCE_ARGB(SLIM_COLOR_PEEK_ALPHA((c)), SLIM_COLOR_PEEK_RED((c)), SLIM_COLOR_PEEK_GREEN((c)), SLIM_COLOR_PEEK_BLUE((c)), (type)))
#define SLIM_COLOR_REDUCE_TO_ARGB16(c) (SLIM_COLOR_REDUCE_ARGB_TO_ARGB16(SLIM_COLOR_PEEK_ALPHA((c)), SLIM_COLOR_PEEK_RED((c)), SLIM_COLOR_PEEK_GREEN((c)), SLIM_COLOR_PEEK_BLUE((c))))
#define SLIM_COLOR_REDUCE_TO_RGAB16(c) (SLIM_COLOR_REDUCE_ARGB_TO_RGAB16(SLIM_COLOR_PEEK_ALPHA((c)), SLIM_COLOR_PEEK_RED((c)), SLIM_COLOR_PEEK_GREEN((c)), SLIM_COLOR_PEEK_BLUE((c))))

#define SLIM_COLOR_PEEK_RAW_ALPHA(c, type) (((c) >> cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_A]) & cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_A])
#define SLIM_COLOR_PEEK_RAW_RED(c, type) (((c) >> cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_R]) & cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_R])
#define SLIM_COLOR_PEEK_RAW_GREEN(c, type) (((c) >> cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_G]) & cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_G])
#define SLIM_COLOR_PEEK_RAW_BLUE(c, type) (((c) >> cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_B]) & cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_B])
#ifdef SLIM_COLOR_FAST_CONVERT
#define SLIM_COLOR_PEEK_AMPLIFIED_ALPHA(c, type) (SLIM_COLOR_PEEK_RAW_ALPHA((c), (type)) << 8 >> cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_A])
#define SLIM_COLOR_PEEK_AMPLIFIED_RED(c, type) (SLIM_COLOR_PEEK_RAW_RED((c), (type)) << 8 >> cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_R])
#define SLIM_COLOR_PEEK_AMPLIFIED_GREEN(c, type) (SLIM_COLOR_PEEK_RAW_GREEN((c), (type)) << 8 >> cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_G])
#define SLIM_COLOR_PEEK_AMPLIFIED_BLUE(c, type) (SLIM_COLOR_PEEK_RAW_BLUE((c), (type)) << 8 >> cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_B])
#else
#define SLIM_COLOR_PEEK_AMPLIFIED_ALPHA(c, type) (SLIM_COLOR_PEEK_RAW_ALPHA((c), (type)) * 0xFF / cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_A])
#define SLIM_COLOR_PEEK_AMPLIFIED_RED(c, type) (SLIM_COLOR_PEEK_RAW_RED((c), (type)) * 0xFF / cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_R])
#define SLIM_COLOR_PEEK_AMPLIFIED_GREEN(c, type) (SLIM_COLOR_PEEK_RAW_GREEN((c), (type)) * 0xFF / cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_G])
#define SLIM_COLOR_PEEK_AMPLIFIED_BLUE(c, type) (SLIM_COLOR_PEEK_RAW_BLUE((c), (type)) * 0xFF / cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_B])
#endif

#define SLIM_COLOR_HAS_ALPHA(type) (cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_A] > 0)

#ifdef SLIM_COLOR_FAST_CONVERT
#define SLIM_COLOR_CONVERT(c, from_type, to_type) (\
	(!SLIM_COLOR_HAS_ALPHA((from_type)) ? (SLIM_COLOR_REDUCE_ALPHA(SLIM_COLOR_ALPHA_OPAQUE, (to_type)) << cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_SHIFT_A]) :\
	(SLIM_COLOR_PEEK_RAW_ALPHA((c), (from_type)) << cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_BIT_A] >> cSlim_ColorTypeDatabase[from_type][SLIM_COLORTYPEDB_BIT_A] << cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_SHIFT_A])) |\
	(SLIM_COLOR_PEEK_RAW_RED((c), (from_type)) << cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_BIT_R] >> cSlim_ColorTypeDatabase[from_type][SLIM_COLORTYPEDB_BIT_R] << cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_SHIFT_R]) |\
	(SLIM_COLOR_PEEK_RAW_GREEN((c), (from_type)) << cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_BIT_G] >> cSlim_ColorTypeDatabase[from_type][SLIM_COLORTYPEDB_BIT_G] << cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_SHIFT_G]) |\
	(SLIM_COLOR_PEEK_RAW_BLUE((c), (from_type)) << cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_BIT_B] >> cSlim_ColorTypeDatabase[from_type][SLIM_COLORTYPEDB_BIT_B] << cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_SHIFT_B]))
#define SLIM_COLOR_CONVERT_TO_ARGB16(c, type) (\
	(!SLIM_COLOR_HAS_ALPHA((type)) || SLIM_COLOR_ALPHA_IS_OPAQUE(SLIM_COLOR_PEEK_AMPLIFIED_ALPHA((c), (type))) ? 0 : (1 << 15)) |\
	(SLIM_COLOR_PEEK_RAW_RED((c), (type)) << 5 >> cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_R] << 10) |\
	(SLIM_COLOR_PEEK_RAW_GREEN((c), (type)) << 5 >> cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_G] << 5) |\
	(SLIM_COLOR_PEEK_RAW_BLUE((c), (type)) << 5 >> cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_B]))
#define SLIM_COLOR_CONVERT_TO_RGAB16(c, type) (\
	(!SLIM_COLOR_HAS_ALPHA((type)) || SLIM_COLOR_ALPHA_IS_OPAQUE(SLIM_COLOR_PEEK_AMPLIFIED_ALPHA((c), (type))) ? (1 << 5) : 0) |\
	(SLIM_COLOR_PEEK_RAW_RED((c), (type)) << 5 >> cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_R] << 11) |\
	(SLIM_COLOR_PEEK_RAW_GREEN((c), (type)) << 5 >> cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_G] << 6) |\
	(SLIM_COLOR_PEEK_RAW_BLUE((c), (type)) << 5 >> cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_B]))
#define SLIM_COLOR_CONVERT_FROM_ARGB16(c, type) (\
	(SLIM_COLOR_REDUCE_ALPHA((c) & (1 << 15) ? SLIM_COLOR_ALPHA_TRANSPARENT : SLIM_COLOR_ALPHA_OPAQUE, (type)) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_A]) |\
	((((c) >> 10) & 0x1F) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_R] >> 5 << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_R]) |\
	((((c) >> 5) & 0x1F) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_G] >> 5 << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_G]) |\
	(((c) & 0x1F) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_B] >> 5 << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_B]))
#define SLIM_COLOR_CONVERT_FROM_RGAB16(c, type) (\
	(SLIM_COLOR_REDUCE_ALPHA((c) & (1 << 5) ? SLIM_COLOR_ALPHA_OPAQUE : SLIM_COLOR_ALPHA_TRANSPARENT, (type)) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_A]) |\
	((((c) >> 11) & 0x1F) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_R] >> 5 << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_R]) |\
	((((c) >> 5) & 0x1F) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_G] >> 5 << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_G]) |\
	(((c) & 0x1F) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_BIT_B] >> 5 << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_B]))
#else
#define SLIM_COLOR_CONVERT(c, from_type, to_type) (\
	(!SLIM_COLOR_HAS_ALPHA((from_type)) ? (SLIM_COLOR_REDUCE_ALPHA(SLIM_COLOR_ALPHA_OPAQUE, (to_type)) << cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_SHIFT_A]) :\
	(SLIM_COLOR_PEEK_RAW_ALPHA((c), (from_type)) * cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_MASK_A] / cSlim_ColorTypeDatabase[from_type][SLIM_COLORTYPEDB_MASK_A]) << cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_SHIFT_A]) |\
	((SLIM_COLOR_PEEK_RAW_RED((c), (from_type)) * cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_MASK_R] / cSlim_ColorTypeDatabase[from_type][SLIM_COLORTYPEDB_MASK_R]) << cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_SHIFT_R]) |\
	((SLIM_COLOR_PEEK_RAW_GREEN((c), (from_type)) * cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_MASK_G] / cSlim_ColorTypeDatabase[from_type][SLIM_COLORTYPEDB_MASK_G]) << cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_SHIFT_G]) |\
	((SLIM_COLOR_PEEK_RAW_BLUE((c), (from_type)) * cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_MASK_B] / cSlim_ColorTypeDatabase[from_type][SLIM_COLORTYPEDB_MASK_B]) << cSlim_ColorTypeDatabase[to_type][SLIM_COLORTYPEDB_SHIFT_B]))
#define SLIM_COLOR_CONVERT_TO_ARGB16(c, type) (\
	(!SLIM_COLOR_HAS_ALPHA((type)) || SLIM_COLOR_ALPHA_IS_OPAQUE(SLIM_COLOR_PEEK_AMPLIFIED_ALPHA((c), (type))) ? 0 : (1 << 15)) |\
	((SLIM_COLOR_PEEK_RAW_RED((c), (type)) * 0x1F / cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_R]) << 10) |\
	((SLIM_COLOR_PEEK_RAW_GREEN((c), (type)) * 0x1F / cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_G]) << 5) |\
	((SLIM_COLOR_PEEK_RAW_BLUE((c), (type)) * 0x1F / cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_B])))
#define SLIM_COLOR_CONVERT_TO_RGAB16(c, type) (\
	(!SLIM_COLOR_HAS_ALPHA((type)) || SLIM_COLOR_ALPHA_IS_OPAQUE(SLIM_COLOR_PEEK_AMPLIFIED_ALPHA((c), (type))) ? (1 << 5) : 0) |\
	((SLIM_COLOR_PEEK_RAW_RED((c), (type)) * 0x1F / cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_R]) << 11) |\
	((SLIM_COLOR_PEEK_RAW_GREEN((c), (type)) * 0x1F / cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_G]) << 6) |\
	((SLIM_COLOR_PEEK_RAW_BLUE((c), (type)) * 0x1F / cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_B])))
#define SLIM_COLOR_CONVERT_FROM_ARGB16(c, type) (\
	(SLIM_COLOR_REDUCE_ALPHA((c) & (1 << 15) ? SLIM_COLOR_ALPHA_TRANSPARENT : SLIM_COLOR_ALPHA_OPAQUE, (type)) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_A]) |\
	((((c) >> 10) & 0x1F) * cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_R] / 0x1F) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_R] |\
	((((c) >> 5) & 0x1F) * cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_G] / 0x1F) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_G] |\
	(((c) & 0x1F) * cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_B] / 0x1F) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_B])
#define SLIM_COLOR_CONVERT_FROM_RGAB16(c, type) (\
	(SLIM_COLOR_REDUCE_ALPHA((c) & (1 << 5) ? SLIM_COLOR_ALPHA_OPAQUE : SLIM_COLOR_ALPHA_TRANSPARENT, (type)) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_A]) |\
	((((c) >> 11) & 0x1F) * cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_R] / 0x1F) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_R] |\
	((((c) >> 5) & 0x1F) * cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_G] / 0x1F) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_G] |\
	(((c) & 0x1F) * cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_B] / 0x1F) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_B])
#endif
#define SLIM_COLOR_CONVERT_ARGB16_TO_RGAB16(c) (((c) & (1 << 15) ? 0 : (1 << 5)) | (((c) & 0x7FE0) << 1) | ((c) & 0x001F))
#define SLIM_COLOR_CONVERT_RGAB16_TO_ARGB16(c) (((c) & (1 << 5) ? 0 : (1 << 15)) | (((c) & 0xFFC0) >> 1) | ((c) & 0x001F))

#define SLIM_COLOR_SET_ALPHA(c, type, a) ((SLIM_COLOR_REDUCE_ALPHA((a), (type)) << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_A]) | ((c) & ~(cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_MASK_A] << cSlim_ColorTypeDatabase[type][SLIM_COLORTYPEDB_SHIFT_A])))
#define SLIM_COLOR_SET_ALPHA_ARGB16(c, a) ((SLIM_COLOR_ALPHA_IS_OPAQUE((a)) ? 0 : (1 << 15)) | ((c) & 0x7FFF))
#define SLIM_COLOR_SET_ALPHA_RGAB16(c, a) ((SLIM_COLOR_ALPHA_IS_OPAQUE((a)) ? (1 << 5) : 0) | ((c) & 0xFFDF))

static slim_word
slim_color_set_alpha(slim_word in_color, slim_int in_type, slim_int in_alpha)
{
	if (in_type == SLIM_WWWPIXMAP_ARGB16) {
		return SLIM_COLOR_SET_ALPHA_ARGB16(in_color, in_alpha);
	} else if (in_type == SLIM_WWWPIXMAP_RGAB16) {
		return SLIM_COLOR_SET_ALPHA_RGAB16(in_color, in_alpha);
	} else {
		return SLIM_COLOR_SET_ALPHA(in_color, in_type, in_alpha);
	}
}

slim_word
slim_color_convert(slim_word in_color, slim_int in_from_type, slim_int in_to_type)
{
	if (in_from_type == in_to_type) {
		return in_color;
	}
	if (in_from_type == SLIM_WWWPIXMAP_ARGB16 || in_from_type == SLIM_WWWPIXMAP_ARGB16_RE) {
		if (in_to_type == SLIM_WWWPIXMAP_RGAB16) {
			return SLIM_COLOR_CONVERT_ARGB16_TO_RGAB16(in_color);
		}
		return SLIM_COLOR_CONVERT_FROM_ARGB16(in_color, in_to_type);
	}
	if (in_from_type == SLIM_WWWPIXMAP_RGAB16) {
		if (in_to_type == SLIM_WWWPIXMAP_ARGB16 || in_to_type == SLIM_WWWPIXMAP_ARGB16_RE) {
			return SLIM_COLOR_CONVERT_RGAB16_TO_ARGB16(in_color);
		}
		return SLIM_COLOR_CONVERT_FROM_RGAB16(in_color, in_to_type);
	}
	if (in_from_type == SLIM_WWWPIXMAP_RGB32 || in_from_type == SLIM_WWWPIXMAP_RGB32MASK) {
		if (in_to_type == SLIM_WWWPIXMAP_ARGB16 || in_to_type == SLIM_WWWPIXMAP_ARGB16_RE) {
			return SLIM_COLOR_REDUCE_ARGB_TO_ARGB16(SLIM_COLOR_ALPHA_OPAQUE, SLIM_COLOR_PEEK_RED(in_color), SLIM_COLOR_PEEK_GREEN(in_color), SLIM_COLOR_PEEK_BLUE(in_color));
		}
		if (in_to_type == SLIM_WWWPIXMAP_RGAB16) {
			return SLIM_COLOR_REDUCE_ARGB_TO_RGAB16(SLIM_COLOR_ALPHA_OPAQUE, SLIM_COLOR_PEEK_RED(in_color), SLIM_COLOR_PEEK_GREEN(in_color), SLIM_COLOR_PEEK_BLUE(in_color));
		}
		return SLIM_COLOR_REDUCE_ARGB(SLIM_COLOR_ALPHA_OPAQUE, SLIM_COLOR_PEEK_RED(in_color), SLIM_COLOR_PEEK_GREEN(in_color), SLIM_COLOR_PEEK_BLUE(in_color), in_to_type);
	}
	if (in_from_type == SLIM_WWWPIXMAP_ARGB32) {
		if (in_to_type == SLIM_WWWPIXMAP_ARGB16 || in_to_type == SLIM_WWWPIXMAP_ARGB16_RE) {
			return SLIM_COLOR_REDUCE_TO_ARGB16(in_color);
		}
		if (in_to_type == SLIM_WWWPIXMAP_RGAB16) {
			return SLIM_COLOR_REDUCE_TO_RGAB16(in_color);
		}
		return SLIM_COLOR_REDUCE(in_color, in_to_type);
	}
	if (in_to_type == SLIM_WWWPIXMAP_ARGB16 || in_to_type == SLIM_WWWPIXMAP_ARGB16_RE) {
		return SLIM_COLOR_CONVERT_TO_ARGB16(in_color, in_from_type);
	}
	if (in_to_type == SLIM_WWWPIXMAP_RGAB16) {
		return SLIM_COLOR_CONVERT_TO_RGAB16(in_color, in_from_type);
	}
	return SLIM_COLOR_CONVERT(in_color, in_from_type, in_to_type);
}

slim_word
slim_color_composite(slim_int in_dest_alpha, slim_word in_dest_color, slim_int in_dest_type,
	slim_int in_src_alpha, slim_word in_src_color, slim_int in_src_type, slim_int *out_alpha)
{
	slim_word color, color_rb, color_g;
	slim_int opacity, transp, a, r, g, b, dest_r, dest_g, dest_b, src_r, src_g, src_b;
	slim_int dest_opacity, dest_transp, src_opacity, src_transp;

	SLIM_ASSERT(in_dest_alpha >= 0 && in_dest_alpha <= 0xFF);
	SLIM_ASSERT(in_src_alpha >= 0 && in_src_alpha <= 0xFF);

	if (in_src_alpha == SLIM_COLOR_ALPHA_TRANSPARENT) {
		if (out_alpha != slim_nil) {
			*out_alpha = in_dest_alpha;
		}
		return in_dest_color;
	}
	if (in_dest_alpha == SLIM_COLOR_ALPHA_TRANSPARENT || in_src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
		if (out_alpha != slim_nil) {
			*out_alpha = in_src_alpha;
		}
		color = slim_color_convert(in_src_color, in_src_type, in_dest_type);
		return slim_color_set_alpha(color, in_dest_type, in_src_alpha);
	}

	if (in_src_type == SLIM_WWWPIXMAP_RGB32 || in_src_type == SLIM_WWWPIXMAP_ARGB32 ||
		in_src_type == SLIM_WWWPIXMAP_RGB32MASK) {
		src_r = SLIM_COLOR_PEEK_RED(in_src_color);
		src_g = SLIM_COLOR_PEEK_GREEN(in_src_color);
		src_b = SLIM_COLOR_PEEK_BLUE(in_src_color);
	} else {
		src_r = SLIM_COLOR_PEEK_AMPLIFIED_RED(in_src_color, in_src_type);
		src_g = SLIM_COLOR_PEEK_AMPLIFIED_GREEN(in_src_color, in_src_type);
		src_b = SLIM_COLOR_PEEK_AMPLIFIED_BLUE(in_src_color, in_src_type);
	}
	src_opacity = SLIM_COLOR_ALPHA_TO_OPAQUE(in_src_alpha);
	if (in_dest_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
		a = SLIM_COLOR_ALPHA_OPAQUE;
		if (in_dest_type == SLIM_WWWPIXMAP_RGB32 || in_dest_type == SLIM_WWWPIXMAP_ARGB32 ||
			in_dest_type == SLIM_WWWPIXMAP_RGB32MASK) {
			dest_r = SLIM_COLOR_PEEK_RED(in_dest_color);
			dest_g = SLIM_COLOR_PEEK_GREEN(in_dest_color);
			dest_b = SLIM_COLOR_PEEK_BLUE(in_dest_color);
		} else {
			dest_r = SLIM_COLOR_PEEK_AMPLIFIED_RED(in_dest_color, in_dest_type);
			dest_g = SLIM_COLOR_PEEK_AMPLIFIED_GREEN(in_dest_color, in_dest_type);
			dest_b = SLIM_COLOR_PEEK_AMPLIFIED_BLUE(in_dest_color, in_dest_type);
		}
#ifdef SLIM_COLOR_FAST_COMPOSITE
		if (src_opacity >= 128) {
			src_opacity++;
		}
		SLIM_ASSERT_MSG((-2 >> 1) == -1, "Arithmetic shift is not supported.");
		r = dest_r + (((src_r - dest_r) * src_opacity) >> 8);
		g = dest_g + (((src_g - dest_g) * src_opacity) >> 8);
		b = dest_b + (((src_b - dest_b) * src_opacity) >> 8);
#else
		r = dest_r + (src_r - dest_r) * src_opacity / 255;
		g = dest_g + (src_g - dest_g) * src_opacity / 255;
		b = dest_b + (src_b - dest_b) * src_opacity / 255;
#endif
	} else {
		dest_opacity = SLIM_COLOR_ALPHA_TO_OPAQUE(in_dest_alpha);
		dest_transp = SLIM_COLOR_ALPHA_TO_TRANSPARENT(in_dest_alpha);
		src_transp = SLIM_COLOR_ALPHA_TO_TRANSPARENT(in_src_alpha);
#ifdef SLIM_COLOR_FAST_COMPOSITE
		if (dest_transp >= 128) {
			dest_transp++;
		}
		transp = (src_transp * dest_transp) >> 8;
#else
		transp = src_transp * dest_transp / 255;
#endif
		a = SLIM_COLOR_TRANSPARENT_TO_ALPHA(transp);
		opacity = SLIM_COLOR_ALPHA_TO_OPAQUE(a);
		if (in_dest_type == SLIM_WWWPIXMAP_RGB32 || in_dest_type == SLIM_WWWPIXMAP_ARGB32 ||
			in_dest_type == SLIM_WWWPIXMAP_RGB32MASK) {
#ifdef SLIM_COLOR_FAST_COMPOSITE
			if (dest_opacity >= 128) {
				dest_opacity++;
			}
			color_rb = (in_dest_color & 0x00FF00FF) * dest_opacity;
			color_g = (in_dest_color & 0x0000FF00) * dest_opacity;
#ifdef SLIM_CONFIG_COLOR_RGB
			dest_r = color_rb >> 24;
			dest_g = color_g >> 16;
			dest_b = (color_rb >> 8) & 0x000000FF;
#endif
#ifdef SLIM_CONFIG_COLOR_BGR
			dest_r = (color_rb >> 8) & 0x000000FF;
			dest_g = color_g >> 16;
			dest_b = color_rb >> 24;
#endif
#else
			dest_r = SLIM_COLOR_PEEK_RED(in_dest_color);
			dest_g = SLIM_COLOR_PEEK_GREEN(in_dest_color);
			dest_b = SLIM_COLOR_PEEK_BLUE(in_dest_color);
			dest_r = dest_r * dest_opacity / 255;
			dest_g = dest_g * dest_opacity / 255;
			dest_b = dest_b * dest_opacity / 255;
#endif
		} else {
#ifdef SLIM_COLOR_FAST_COMPOSITE
			color_rb = SLIM_COLOR_PEEK_RAW_RED(in_dest_color, in_dest_type) << 24 >> cSlim_ColorTypeDatabase[in_dest_type][SLIM_COLORTYPEDB_BIT_R];
			color_rb |= SLIM_COLOR_PEEK_RAW_BLUE(in_dest_color, in_dest_type) << 8 >> cSlim_ColorTypeDatabase[in_dest_type][SLIM_COLORTYPEDB_BIT_B];
			color_g = SLIM_COLOR_PEEK_RAW_GREEN(in_dest_color, in_dest_type) << 16 >> cSlim_ColorTypeDatabase[in_dest_type][SLIM_COLORTYPEDB_BIT_G];
			if (dest_opacity >= 128) {
				dest_opacity++;
			}
			color_rb = color_rb * dest_opacity;
			color_g = color_g * dest_opacity;
			dest_r = color_rb >> 24;
			dest_g = color_g >> 16;
			dest_b = (color_rb >> 8) & 0x000000FF;
#else
			dest_r = SLIM_COLOR_PEEK_RAW_RED(in_dest_color, in_dest_type);
			dest_g = SLIM_COLOR_PEEK_RAW_GREEN(in_dest_color, in_dest_type);
			dest_b = SLIM_COLOR_PEEK_RAW_BLUE(in_dest_color, in_dest_type);
			dest_r = dest_r * dest_opacity / cSlim_ColorTypeDatabase[in_dest_type][SLIM_COLORTYPEDB_MASK_R];
			dest_g = dest_g * dest_opacity / cSlim_ColorTypeDatabase[in_dest_type][SLIM_COLORTYPEDB_MASK_G];
			dest_b = dest_b * dest_opacity / cSlim_ColorTypeDatabase[in_dest_type][SLIM_COLORTYPEDB_MASK_B];
#endif
		}
		SLIM_ASSERT(opacity > 0);
		r = (dest_r * src_transp + src_r * src_opacity) / opacity;
		g = (dest_g * src_transp + src_g * src_opacity) / opacity;
		b = (dest_b * src_transp + src_b * src_opacity) / opacity;
	}

	switch (in_dest_type) {
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_RGB32MASK:
		color = SLIM_COLOR_RGB(r, g, b);
		break;
	case SLIM_WWWPIXMAP_ARGB32:
		color = SLIM_COLOR_ARGB(a, r, g, b);
		break;
	case SLIM_WWWPIXMAP_ARGB16:
		color = SLIM_COLOR_REDUCE_ARGB_TO_ARGB16(a, r, g, b);
		break;
	case SLIM_WWWPIXMAP_RGAB16:
		color = SLIM_COLOR_REDUCE_ARGB_TO_RGAB16(a, r, g, b);
		break;
	default:
		color = SLIM_COLOR_REDUCE_ARGB(a, r, g, b, in_dest_type);
		break;
	}
	if (out_alpha != slim_nil) {
		*out_alpha = a;
	}
	return color;
}

slim_word
slim_color_reduce(TColor in_color, slim_int in_to_type)
{
	slim_word color;

	switch (in_to_type) {
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_RGB32MASK:
		color = in_color;
		break;
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		color = SLIM_COLOR_REDUCE_TO_ARGB16(in_color);
		break;
	case SLIM_WWWPIXMAP_RGAB16:
		color = SLIM_COLOR_REDUCE_TO_RGAB16(in_color);
		break;
	default:
		color = SLIM_COLOR_REDUCE(in_color, in_to_type);
		break;
	}
	return color;
}

slim_int
slim_color_alpha(slim_word in_color, slim_int in_type)
{
	slim_int alpha;

	if (!SLIM_COLOR_HAS_ALPHA(in_type)) {
		return SLIM_COLOR_ALPHA_OPAQUE;
	}
	switch (in_type) {
	case SLIM_WWWPIXMAP_ARGB32:
		alpha = SLIM_COLOR_PEEK_ALPHA(in_color);
		break;
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		alpha = in_color & (1 << 15) ? SLIM_COLOR_ALPHA_TRANSPARENT : SLIM_COLOR_ALPHA_OPAQUE;
		break;
	case SLIM_WWWPIXMAP_RGAB16:
		alpha = in_color & (1 << 5) ? SLIM_COLOR_ALPHA_OPAQUE : SLIM_COLOR_ALPHA_TRANSPARENT;
		break;
	default:
		alpha = SLIM_COLOR_PEEK_AMPLIFIED_ALPHA(in_color, in_type);
		break;
	}
	return alpha;
}

#endif /* SLIM_CONFIG_USE_OFFSCREEN */
