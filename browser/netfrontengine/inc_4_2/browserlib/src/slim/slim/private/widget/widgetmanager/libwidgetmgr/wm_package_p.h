/*
 * wm_package_p.h
 * Copyright (C) 2002-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO., LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#ifndef WM_PACKAGE_P_H
#define WM_PACKAGE_P_H

/* an extracted content */
typedef struct TWMPackage_ {
	slim_handle data_h;
	slim_int data_len;
} TWMPackage;

typedef slim_int (*wmpackage_record_proc)(slim_opaque in_arg, STCentralRecord *in_record);

#define wmpackage_get_central_record_cursor(unzip_h) jar_get_central_record_cursor(unzip_h)
#define wmpackage_central_record_cursor_free(cursor_h) jar_central_record_cursor_free(cursor_h)

slim_handle wmpackage_open(slim_vhandle  jar_h, slim_int jar_len, slim_int *out_status);
void wmpackage_close(slim_handle unzip_h);

slim_int wmpackage_extract(slim_handle unzip_h, slim_char *in_name, slim_int in_name_len, TWMPackage *xout);
slim_int wmpackage_extract_nocase(slim_handle unzip_h, slim_char *in_name, slim_int in_name_len, TWMPackage *xout);
void wmpackage_dispose(TWMPackage *self);

slim_int wmpackage_check_file_exists(slim_handle unzip_h, slim_char *in_name, slim_int in_name_len);
slim_int wmpackage_foreach_record(slim_handle unzip_h, wmpackage_record_proc in_proc, slim_opaque in_proc_arg);

slim_int wmpackage_central_record_cursor_advance_classfile(slim_handle cursor_h);
slim_int wmpackage_central_record_cursor_advance_classname(slim_handle cursor_h, slim_byte *in_name, slim_int in_name_len);
slim_int wmpackage_central_record_cursor_foreach(slim_handle cursor_h, wmpackage_record_proc in_proc, slim_opaque in_proc_arg);
slim_bool wmpackage_extract_from_central_record(slim_handle cursor_h, TWMPackage *xout);
slim_int wmutil_get_canonical_path(slim_char *in_path, slim_int in_path_len, slim_char *in_buf, slim_int in_buf_len);

extern const slim_char *const g_wm_manifest_string;
#define WMPACKAGE_MANIFEST_STRING ((slim_char *)g_wm_manifest_string)

#endif /* WM_PACKAGE_P_H */

/*
Local Variables:
mode: c
tab-width: 4
c-basic-offset: 4
indent-tabs-mode: t
End:
*/
