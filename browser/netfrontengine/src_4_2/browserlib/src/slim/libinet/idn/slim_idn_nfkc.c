/*
	slim_idn_nfkc.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

/* NFKC compatibility decomposition */
slim_int
slim_idn_nfkc_decomposition(slim_int in_len, slim_word *in_buf, slim_int *out_len, slim_word *out_buf)
{
	slim_int i, j;

	for (;;) {
		for (i = j = 0; i < in_len; i++) {
			/** HARFWIDTH KATAKANA -> FULLWIDTH KATAKANA **/
			/* A..O */
			if ((0xFF71 <= in_buf[i]) && (in_buf[i] <= 0xFF75)) {
				out_buf[j++] = 0x30A2 + 2 * (in_buf[i] - 0xFF71); 	
			}
			/* KA..TA */
			else if ((0xFF76 <= in_buf[i]) && (in_buf[i] <= 0xFF80)) {
				out_buf[j++] = 0x30AB + 2 * (in_buf[i] - 0xFF76); 
			}
			/* TI */
			else if (in_buf[i] == 0xFF81) {
				out_buf[j++] = 0x30C1;
			}
			/* TU..TO */
			else if ((0xFF82 <= in_buf[i]) && (in_buf[i] <= 0xFF84)) {
				out_buf[j++] = 0x30C4 + 2 * (in_buf[i] - 0xFF82);
			}
			/* NA..NO */
			else if ((0xFF85 <= in_buf[i]) && (in_buf[i] <= 0xFF89)) {
				out_buf[j++] = in_buf[i] - 0xCEBB;
			}
			/* HA..HO */
			else if ((0xFF8A <= in_buf[i]) && (in_buf[i] <= 0xFF8E)) {
				out_buf[j++] = 0x30CF + 3 * (in_buf[i] - 0xFF8A);
			}
			/* MA..MO */
			else if ((0xFF8F <= in_buf[i]) && (in_buf[i] <= 0xFF93)) {
				out_buf[j++] = in_buf[i] - 0xCEB1;
			}
			/* YA..YO */
			else if ((0xFF94 <= in_buf[i]) && (in_buf[i] <= 0xFF96)) {
				out_buf[j++] = 0x30E4 + 2 * (in_buf[i] - 0xFF94);
			}
			/* RA..RO */
			else if ((0xFF97 <= in_buf[i]) && (in_buf[i] <= 0xFF9B)) {
				out_buf[j++] = in_buf[i] - 0xCEAE;
			}
			/* WA */
			else if (in_buf[i] == 0xFF9C) {
				out_buf[j++] = 0x30EF;
			}
			/* WO */
			else if (in_buf[i] == 0xFF66) {
				out_buf[j++] = 0x30F2;
			}
			/* N */
			else if (in_buf[i] == 0xFF9D) {
				out_buf[j++] = 0x30F3;
			}
			/* A..O(SMALL) */
			else if ((0xFF67 <= in_buf[i]) && (in_buf[i] <= 0xFF6B)) {
				out_buf[j++] = 0x30A1 + 2 * (in_buf[i] - 0xFF67);
			}
			/* YA..YO(SMALL) */
			else if ((0xFF6C <= in_buf[i]) && (in_buf[i] <= 0xFF6E)) {
				out_buf[j++] = 0x30E3 + 2 * (in_buf[i] - 0xFF6C);
			}
			/* TU(SMALL) */
			else if (in_buf[i] == 0xFF6F) {
				out_buf[j++] = 0x30C3;
			}
			/* VOICED SOUND MARK, SEMI-VOICED SOUND MARK */
			else if ((0xFF9E <= in_buf[i]) && (in_buf[i] <= 0xFF9F)) {
				out_buf[j++] = in_buf[i] - 0xCF05;
			}
			/* PROLONGED SOUND MARK */
			else if (in_buf[i] == 0xFF70) {
				out_buf[j++] = 0x30FC;
			}
			/* MIDDLE DOT */
			else if (in_buf[i] == 0xFF65) {
				out_buf[j++] = 0x30FB;
			}
			/** FULLWIDTH (LATIN SMALL LETTER, DIGIT) -> HALFWIDTH (LATIN SMALL LETTER, DIGIT) **/
			/* FULLWIDTH HYPHEN-MINUS -> HYPHEN-MINUS */
			else if (in_buf[i] == 0xFF0D) {
				out_buf[j++] = 0x002D;
			}
			/* FULLWIDTH DIGIT -> HALFWIDTH DIGIT */
			else if ((0xFF10 <= in_buf[i]) && (in_buf[i] <= 0xFF19)) {
				out_buf[j++] = in_buf[i] - 0xFEE0;
			}
			/* FULLWIDTH LATIN SMALL LETTER -> HALFWIDTH LATIN SMALL LETTER */
			else if ((0xFF41 <= in_buf[i]) && (in_buf[i] <= 0xFF5A)) {
				out_buf[j++] = in_buf[i] - 0xFEE0;
			}
			else {
				out_buf[j++] = in_buf[i]; 
			}
		}
		*out_len = j;
		if (slim_memcmp(out_buf, in_buf, (in_len * 4)) == 0) {
			break;
		}
		slim_memset(in_buf, 0, in_len * 4);
		slim_memcpy(in_buf, out_buf, (*out_len) * 4);
		slim_memset(out_buf, 0, (*out_len) * 4);
		in_len = *out_len;
	}
	return SLIM_E_OK;
}

/* NFKC canonical composition */
slim_int
slim_idn_nfkc_composition(slim_int in_len, slim_word *in_buf, slim_int *out_len, slim_word *out_buf)
{
	slim_int i, j;

	for (i = j = 0; i < in_len; i++) {
		/*** VOICED SOUND MARK ***/
		if ((i > 0) &&  (in_buf[i] == 0x3099)) {
			/** HIRAGANA **/
			/* VOICED ITERATION MARK */
			if (in_buf[i - 1] == 0x309D) {
				out_buf[j - 1] = in_buf[i - 1] + 1;	
			}
			/* GA..GO ZA..ZO DA..DI */
			else if (((0x304B <= in_buf[i - 1]) && (in_buf[i - 1] <= 0x3061)) && (in_buf[i - 1] % 2)) {
				out_buf[j - 1] = in_buf[i - 1] + 1;	
			}
			/* DU..DO */
			else if (((0x3064 <= in_buf[i - 1]) && (in_buf[i - 1] <= 0x3068)) && !(in_buf[i - 1] % 2)) {
				out_buf[j - 1] = in_buf[i - 1] + 1;
			}
			/* BA..BO */
			else if (((0x306F <= in_buf[i - 1]) && (in_buf[i - 1] <= 0x307B)) && !(in_buf[i - 1] % 3)) {
				out_buf[j - 1] = in_buf[i - 1] + 1;	
			}
			/** KATAKANA **/
			/* VOICED ITERATION MARK */
			else if (in_buf[i - 1] == 0x30FD) {
				out_buf[j - 1] = in_buf[i - 1] + 1;	
			}
			/* VU */
			else if (in_buf[i - 1] == 0x30A6) {
				out_buf[j - 1] = 0x30F4;	
			}
			/* GA..GO ZA..ZO DA..DI */
			else if (((0x30AB <= in_buf[i - 1]) && (in_buf[i - 1] <= 0x30C1)) && (in_buf[i - 1] % 2)) {
				out_buf[j - 1] = in_buf[i - 1] + 1;
			}
			/* DU..DO */
			else if (((0x30C4 <= in_buf[i - 1]) && (in_buf[i - 1] <= 0x30C8)) && !(in_buf[i - 1] % 2)) {
				out_buf[j - 1] = in_buf[i - 1] + 1;
			}
			/* BA..BO */
			else if (((0x30CF <= in_buf[i - 1]) && (in_buf[i - 1] <= 0x30DB)) && !(in_buf[i - 1] % 3)) {
				out_buf[j - 1] = in_buf[i - 1] + 1;
			}
			else {
				out_buf[j++] = in_buf[i]; 
			}
		}
		/*** SEMI-VOICED SOUND MARK ***/
		else if ((i > 0) &&  (in_buf[i] == 0x309A)) {
			/** HIRAGANA **/
			/* PA..PO */
			if (((0x306F <= in_buf[i - 1]) && (in_buf[i - 1] <= 0x307B)) && !(in_buf[i - 1] % 3)) {
				out_buf[j - 1] = in_buf[i - 1] + 2;	
			}
			/** KATAKANA **/
			/* PA..PO */
			else if (((0x30CF <= in_buf[i - 1]) && (in_buf[i - 1] <= 0x30DB)) && !(in_buf[i - 1] % 3)) {
				out_buf[j - 1] = in_buf[i - 1] + 2;
			}
			else {
				out_buf[j++] = in_buf[i]; 
			}
		}
		else {
			out_buf[j++] = in_buf[i]; 
		}		
	}
	*out_len = j;
	return SLIM_E_OK;
}
