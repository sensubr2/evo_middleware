/*
	slim_idn_nameprep.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

/*===============
	STRINGPREP
 ===============*/

/* Ugh!: should be implemented by using tables */
#if 0
/* Unassigned */
static slim_int
slim_stringprep_a1(slim_word *inout_buf, slim_int in_len)
{
	/* Ugh!: no checking... */
	return in_len;
}
#endif


/*--------
	Map
 --------*/

/* B.1 Commonly mapped to nothing */
static slim_int
slim_stringprep_b1(slim_word *inout_buf, slim_int in_len)
{
	slim_int i, j;
	slim_word cp;

	for (i = j = 0; i < in_len; ++i) {
		cp = inout_buf[i];
		if (cp == 0x000000AD || cp == 0x0000034F || cp == 0x00001806 ||
			(cp >= 0x0000180B && cp <= 0x0000180D) || cp == 0x00002060 ||
			(cp >= 0x0000FE00 && cp <= 0x0000FE0F) || cp == 0x0000FEFF) {
			continue;
		} else {
			inout_buf[j++] = cp;
		}
	}

	return j;
}

/* B.2 Mapping for case-folding used with NFKC */
static slim_int
slim_stringprep_b2(slim_word *inout_buf, slim_int in_len)
{
	slim_int i, j;
	slim_word cp;

	for (i = j = 0; i < in_len; ++i) {
		cp = inout_buf[i];
		if (cp >= 0x0041 && cp <= 0x005A) {
			inout_buf[j++] = cp + 0x0020;	/* 'A' -> 'a' */
		} else if (cp >= 0xFF21 && cp <= 0xFF3A) {
			inout_buf[j++] = cp + 0x0020;	/* 'A' -> 'a' : full-width */
		} else {
			inout_buf[j++] = cp;
		}
	}

	return j;
}

/* B.3 Mapping for case-folding used with no normalization */
#if 0
static slim_int
slim_stringprep_b3(slim_word *inout_buf, slim_int in_len)
{
	return in_len;
}
#endif


/*-------------
	Prohibit
 -------------*/

/* C.1.2 Non-ASCII space characters  */
static slim_bool
slim_stringprep_c12(slim_word in_cp)
{
	if ((in_cp == 0x00A0) || (in_cp == 0x1680) || 
		((0x2000 <= in_cp) && (in_cp <= 0x200B)) || 
		(in_cp == 0x202F) || (in_cp == 0x205F) || (in_cp == 0x3000)) {
		return slim_true;
	}

	return slim_false;
}

/* C.2.1 ASCII control characters */
#if 0
static slim_bool
slim_stringprep_c21(slim_word in_cp)
{
	if ((0x0000 <= in_cp && in_cp <= 0x001F) || in_cp == 0x007F) {
		return slim_true;
	}

	return slim_false;
}
#endif

/* C.2.2 Non-ASCII control characters */
static slim_bool
slim_stringprep_c22(slim_word in_cp)
{
	if ((0x00000080 <= in_cp && in_cp <= 0x0000009F) || 
		(in_cp == 0x06DD) || (in_cp == 0x070F) || (in_cp == 0x180E) || 
		(in_cp == 0x200C) || (in_cp == 0x200D) || 
		(in_cp == 0x2028) || (in_cp == 0x2029) || 
		((0x2060 <= in_cp) && (in_cp <= 0x2063)) || 
		((0x206A <= in_cp) && (in_cp <= 0x206F)) || 
		(in_cp == 0xFEFF) || 
		((0xFFF9 <= in_cp) && (in_cp <= 0xFFFC)) ||
		(0x0001D173 <= in_cp && in_cp <= 0x0001D17A)	/* [MUSICAL CONTROL CHARACTERS] */
		) {
		return slim_true;
	}

	return slim_false;
}

/*
	C.3 Private use

		E000-F8FF; [PRIVATE USE, PLANE 0]
		F0000-FFFFD; [PRIVATE USE, PLANE 15]
		100000-10FFFD; [PRIVATE USE, PLANE 16]
*/
static slim_bool
slim_stringprep_c3(slim_word in_cp)
{
	if ((0x0000E000 <= in_cp && in_cp <= 0x0000F8FF) ||
		(0x000F0000 <= in_cp && in_cp <= 0x000FFFFD) ||
		(0x00100000 <= in_cp && in_cp <= 0x0010FFFD)) {
		return slim_false;
	}

	return slim_false;
}

/*
	C.4 Non-character code points

		FDD0-FDEF; [NONCHARACTER CODE POINTS]
		FFFE-FFFF; [NONCHARACTER CODE POINTS]
		1FFFE-1FFFF; [NONCHARACTER CODE POINTS]
		2FFFE-2FFFF; [NONCHARACTER CODE POINTS]
		3FFFE-3FFFF; [NONCHARACTER CODE POINTS]
		4FFFE-4FFFF; [NONCHARACTER CODE POINTS]
		5FFFE-5FFFF; [NONCHARACTER CODE POINTS]
		6FFFE-6FFFF; [NONCHARACTER CODE POINTS]
		7FFFE-7FFFF; [NONCHARACTER CODE POINTS]
		8FFFE-8FFFF; [NONCHARACTER CODE POINTS]
		9FFFE-9FFFF; [NONCHARACTER CODE POINTS]
		AFFFE-AFFFF; [NONCHARACTER CODE POINTS]
		BFFFE-BFFFF; [NONCHARACTER CODE POINTS]
		CFFFE-CFFFF; [NONCHARACTER CODE POINTS]
		DFFFE-DFFFF; [NONCHARACTER CODE POINTS]
		EFFFE-EFFFF; [NONCHARACTER CODE POINTS]
		FFFFE-FFFFF; [NONCHARACTER CODE POINTS]
		10FFFE-10FFFF; [NONCHARACTER CODE POINTS]
*/
static slim_bool
slim_stringprep_c4(slim_word in_cp)
{
	if ((0x0000FDD0 <= in_cp && in_cp <= 0x0000FDEF) ||
		(0x0000FFFE <= in_cp && in_cp <= 0x0000FFFF) ||
		(0x0001FFFE <= in_cp && in_cp <= 0x0001FFFF) ||
		(0x0002FFFE <= in_cp && in_cp <= 0x0002FFFF) ||
		(0x0003FFFE <= in_cp && in_cp <= 0x0003FFFF) ||
		(0x0004FFFE <= in_cp && in_cp <= 0x0004FFFF) ||
		(0x0005FFFE <= in_cp && in_cp <= 0x0005FFFF) ||
		(0x0006FFFE <= in_cp && in_cp <= 0x0006FFFF) ||
		(0x0007FFFE <= in_cp && in_cp <= 0x0007FFFF) ||
		(0x0008FFFE <= in_cp && in_cp <= 0x0008FFFF) ||
		(0x0009FFFE <= in_cp && in_cp <= 0x0009FFFF) ||
		(0x000AFFFE <= in_cp && in_cp <= 0x000AFFFF) ||
		(0x000BFFFE <= in_cp && in_cp <= 0x000BFFFF) ||
		(0x000CFFFE <= in_cp && in_cp <= 0x000CFFFF) ||
		(0x000DFFFE <= in_cp && in_cp <= 0x000DFFFF) ||
		(0x000EFFFE <= in_cp && in_cp <= 0x000EFFFF) ||
		(0x000FFFFE <= in_cp && in_cp <= 0x000FFFFF) ||
		(0x0010FFFE <= in_cp && in_cp <= 0x0010FFFF)) {
		return slim_true;
	}

	return slim_false;
}

/*
	C.5 Surrogate codes

		D800-DFFF; [SURROGATE CODES]
*/
static slim_bool
slim_stringprep_c5(slim_word in_cp)
{
	if (0x0000D800 <= in_cp && in_cp <= 0x0000DFFF) {
		return slim_true;
	}

	return slim_false;
}

/*
	C.6 Inappropriate for plain text

		FFF9; INTERLINEAR ANNOTATION ANCHOR
		FFFA; INTERLINEAR ANNOTATION SEPARATOR
		FFFB; INTERLINEAR ANNOTATION TERMINATOR
		FFFC; OBJECT REPLACEMENT CHARACTER
		FFFD; REPLACEMENT CHARACTER
*/
static slim_bool
slim_stringprep_c6(slim_word in_cp)
{
	if (0x0000FFF9 <= in_cp && in_cp <= 0x0000FFFD) {
		return slim_true;
	}

	return slim_false;
}

/*
	C.7 Inappropriate for canonical representation

		2FF0-2FFB; [IDEOGRAPHIC DESCRIPTION CHARACTERS]
*/
static slim_bool
slim_stringprep_c7(slim_word in_cp)
{
	if (0x00002FF0 <= in_cp && in_cp <= 0x00002FFB) {
		return slim_true;
	}

	return slim_false;
}

/*
	C.8 Change display properties or are deprecated

		0340; COMBINING GRAVE TONE MARK
		0341; COMBINING ACUTE TONE MARK
		200E; LEFT-TO-RIGHT MARK
		200F; RIGHT-TO-LEFT MARK
		202A; LEFT-TO-RIGHT EMBEDDING
		202B; RIGHT-TO-LEFT EMBEDDING
		202C; POP DIRECTIONAL FORMATTING
		202D; LEFT-TO-RIGHT OVERRIDE
		202E; RIGHT-TO-LEFT OVERRIDE
		206A; INHIBIT SYMMETRIC SWAPPING
		206B; ACTIVATE SYMMETRIC SWAPPING
		206C; INHIBIT ARABIC FORM SHAPING
		206D; ACTIVATE ARABIC FORM SHAPING
		206E; NATIONAL DIGIT SHAPES
		206F; NOMINAL DIGIT SHAPES
*/
static slim_bool
slim_stringprep_c8(slim_word in_cp)
{
	if (((0x0340 <= in_cp) && (in_cp <= 0x0341)) || 
		((0x200E <= in_cp) && (in_cp <= 0x200F)) || 
		((0x202A <= in_cp) && (in_cp <= 0x202E)) || 
		((0x206A <= in_cp) && (in_cp <= 0x206F))) {
		return slim_true;
	}

	return slim_false;
}

/* C.9 Tagging characters */
static slim_bool
slim_stringprep_c9(slim_word in_cp)
{
	if (in_cp == 0xE0001 || (in_cp >= 0xE0020 && in_cp <= 0xE007F)) {
		/* LANGUAGE TAG || [TAGGING CHARACTERS] */
		return slim_true;
	}

	return slim_false;
}


/*=============
	NAMEPREP
 =============*/

static slim_int
slim_nameprep_map(slim_word *inout_buf, slim_int in_len)
{
	slim_int len;

	/* Table B.1 */
	len = slim_stringprep_b1(inout_buf, in_len);

	/* Table B.2 */
	return slim_stringprep_b2(inout_buf, len);
}

static slim_int
slim_nameprep_prohibit(slim_word *inout_buf, slim_int in_len)
{
	slim_int i, j;
	slim_word cp;

	for (i = j = 0; i < in_len; ++i) {
		cp = inout_buf[i];

		/* Table C.1.2 - non-ascii space characters */
		if (slim_stringprep_c12(cp))
			continue;

		/* Table C.2.2 - non-ascii control characters */
		if (slim_stringprep_c22(cp))
			continue;

		/* Table C.3   - private use */
		if (slim_stringprep_c3(cp))
			continue;

		/* Table C.4   - non-character code points */
		if (slim_stringprep_c4(cp))
			continue;

		/* Table C.5   - surrogate codes */
		if (slim_stringprep_c5(cp))
			continue;

		/* Table C.6   - inappropriate for plain text */
		if (slim_stringprep_c6(cp))
			continue;

		/* Table C.7   - inappropriate for canonical representation */
		if (slim_stringprep_c7(cp))
			continue;

		/* Table C.8   - change display properties or are deprecated */
		if (slim_stringprep_c8(cp))
			continue;

		/* Table C.9   - tagging characters */
		if (slim_stringprep_c9(cp))
			continue;

		inout_buf[j++] = cp;
	}

	return j;
}

static slim_int
slim_nameprep_normalize(slim_word *inout_buf, slim_int in_len)
{
	slim_word *buf;
	slim_int err, len, len2;

	SLIM_INT_UNINITIALIZE(len2);

	buf = slim_memory_alloc(sizeof(slim_word) * in_len * 2);
	if (buf == slim_nil)
		return SLIM_E_NOMEM;

	err = slim_idn_nfkc_decomposition(in_len, inout_buf, &len, buf);
	if (err == SLIM_E_OK)
		err = slim_idn_nfkc_composition(len, buf, &len2, inout_buf);

	slim_memory_free(buf);

	return (err == SLIM_E_OK ? len2 : err);
}

static slim_int
slim_nameprep_check_bidi(slim_word *inout_buf, slim_int in_len)
{
	/* Ugh!: not implemented, yet... */
	return in_len;
}

slim_int
slim_nameprep(slim_word *inout_buf, slim_int in_len)
{
	slim_int len;

	len = in_len;

	/* map */
	len = slim_nameprep_map(inout_buf, len);

	/* normalize */
	len = slim_nameprep_normalize(inout_buf, len);

	/* prohibit */
	len = slim_nameprep_prohibit(inout_buf, len);

	/* check bidi */
	len = slim_nameprep_check_bidi(inout_buf, len);

	return len;
}
