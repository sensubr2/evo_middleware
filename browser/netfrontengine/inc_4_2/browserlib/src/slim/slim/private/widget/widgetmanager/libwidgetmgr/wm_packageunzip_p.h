/*
 * wm_packageunzip_p.h
 * Copyright (C) 2000-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 */

#ifndef WM_PACKAGEUNZIP_P_H
#define WM_PACKAGEUNZIP_P_H
#include <slim/libinet.h>

#define kWM_Success             (0)
#define kWM_IOError             (-1)
#define kWM_WouldBlock          (-2)


typedef struct STZipResource_tag{
  slim_int (*read)(struct STZipResource_tag *self,
           slim_int in_offset,
           slim_int in_len,
           slim_char *out_buf);
  slim_int (*size)(struct STZipResource_tag *self);
  void (*close)(struct STZipResource_tag *self);
  const slim_char *(*stzr_locate)(struct STZipResource_tag *self);
  void (*stzr_unlocate)(struct STZipResource_tag *self);
} STZipResource;

typedef struct STCentralRecord_tag{
  slim_int compression_method;
  slim_int crc32;
  slim_int compressed_size;
  slim_int uncompressed_size;
  slim_int filename_length;
  slim_int localfile_offset;
  slim_handle filename;
} STCentralRecord;

typedef struct STZipCentralRecordInfo_tag {
  slim_char *name;           /* must be set before call */
  slim_int name_len;
  slim_int max_name_len;    /* must be set before call */
  /* Add more if you want... */
} STZipCentralRecordInfo;

slim_handle package_open_unzip(slim_handle zipResource, slim_int *out_status);
void      package_close_unzip(slim_handle unzip);
slim_bool   packge_check_file_exists(slim_handle unzip, slim_char *in_name, slim_int in_len);

slim_handle package_open_unzip_stream_with_error(slim_handle unzip, slim_char *in_name, slim_int in_len, slim_int *out_err);
slim_handle package_open_unzip_stream_nocase_with_error(slim_handle unzip, slim_char *in_name, slim_int in_len, slim_int *out_err);
slim_handle package_open_unzip_stream(slim_handle unzip, slim_char *in_name, slim_int in_len);
void      package_close_unzip_stream(slim_handle unzipStream);
slim_int    package_read_unzip_stream(slim_handle hStream, slim_char *out_buf, slim_int in_len);
slim_int    package_get_output_rest_bytes_of_unzip_stream(slim_handle hStream);
slim_handle package_get_central_record_cursor(slim_handle unzip);
slim_bool   package_central_record_cursor_advance(slim_handle cursor);
slim_bool   package_get_central_record_info(slim_handle cursor, STZipCentralRecordInfo *out_info);
slim_handle package_open_unzip_stream_from_central_record(slim_handle cursor);
void      package_central_record_cursor_free(slim_handle cursor);
STCentralRecord *package_lock_central_record(slim_handle cursor);
void package_unlock_central_record(slim_handle cursor);
slim_int package_get_canonical_path(slim_char *path, slim_int path_len, slim_char *buf, slim_int buf_len);

enum{
	WMPACKAGE_ERROR_IO = -1,
	MPACKAGE_ERROR_PACKAGEFORMAT = -2,
	MPACKAGE_ERROR_OUTOFMEMORY = -3,
	WMPACKAGE_ERROR_NOTFOUND = -4
};

#endif /* !WM_PACKAGEUNZIP_P_H */

