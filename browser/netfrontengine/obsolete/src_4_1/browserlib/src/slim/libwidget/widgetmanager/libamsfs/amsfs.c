/*
 * amsfs.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/widget/widgetmanager/libamsfs/amsfs.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

/**
 * @brief The file name is created by the pair
 *
 * @param[in]  in_filename   Filename for Create
 * @param[in]  in_pairname1  Name1 for identify
 * @param[in]  in_pairname2  Name2 for identify
 * @param[out] out_filename1 Created filename1
 * @param[out] out_filename2 Created filename2
 *
 * @return SLIM_E_OK    Create succeeded
 * @return SLIM_E_INVAL in_filename is illegal
 * @return SLIM_E_NOMEM Memory shortage
 */
slim_int
AMSFSUtil_CreateFileNamePair(const slim_char *in_filename,
							 slim_char in_pairname1, slim_char in_pairname2,
							 TString *out_filename1, TString *out_filename2)
{
	TStringFormatCookie cookie;
	TString             filename1;
	TString             filename2;
	slim_int            length;
	slim_int            part_length;
	slim_int            dot_pos;
	slim_int            err_code;
	slim_bool           ok;
	slim_char           *filename;
	
	SLIM_ASSERT(out_filename1);
	SLIM_ASSERT(out_filename2);
	
	/* Check file name */
	err_code = SLIM_E_INVAL;
	
	filename = (slim_char *)in_filename;
	if (!filename) {
		goto escape;
	}
	length = slim_strlen(filename);
	if (length == 0) {
		goto escape;
	}
	
	/* Serch for dot */
	part_length = length;
	for (dot_pos = length - 1; dot_pos >= 0; dot_pos--) {
		if (*(filename + dot_pos) == '.') {
			part_length = dot_pos;
			break;
		}
	}
	
	/* Create file name */
	err_code = SLIM_E_NOMEM;
	ok       = slim_true;
	
	filename1 = String_NewSS(filename, part_length);
	if (!filename1) {
		goto escape;
	}
	filename2 = String_NewTS(filename1);
	if (!filename2) {
		goto escape_1;
	}
	
	TString_StartFormat(filename1, &cookie);
	ok = ok && TString_FormatChar(filename1, &cookie, in_pairname1);
	ok = ok && TString_FormatCS(filename1, &cookie, (filename + part_length));
	TString_EndFormat(filename1, &cookie);
	if (!ok) {
		goto escape_2;
	}
	
	TString_StartFormat(filename2, &cookie);
	ok = ok && TString_FormatChar(filename2, &cookie, in_pairname2);
	ok = ok && TString_FormatCS(filename2, &cookie, (filename + part_length));
	TString_EndFormat(filename2, &cookie);
	if (!ok) {
		goto escape_2;
	}
	
	*out_filename1 = filename1;
	*out_filename2 = filename2;
	
	return SLIM_E_OK;
	
escape_2:
	TString_Delete(filename2);
escape_1:
	TString_Delete(filename1);
escape:
	return err_code;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */
