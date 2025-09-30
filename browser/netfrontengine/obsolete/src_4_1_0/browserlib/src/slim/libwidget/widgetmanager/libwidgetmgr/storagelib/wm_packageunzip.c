/*
 * wm_packageunzip.c
 * Copyright (C) 2000-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access CO., LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <ext/zlib/zlib.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_packageunzip_p.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

#define MAX_END 0x00ffff

#define SIG_CENTRAL_HEADER 0x02014b50
#define SIG_LOCAL_HEADER   0x04034b50

#define METHOD_STORED   0
#define METHOD_DEFLATED 8

#define BYTES_TO_UINT(b) \
          ((slim_int)(b)[0] \
        | ((slim_int)(b)[1] << 8) \
        | ((slim_int)(b)[2] << 16) \
        | ((slim_int)(b)[3] << 24))

#define BYTES_TO_USHORT(b) ((slim_short)(b)[0] | ((slim_short)(b)[1] << 8))



typedef struct STUnzip_tag{
  slim_handle zipResource;
  slim_int record_count;
  slim_handle central_records;
} STUnzip;

typedef struct STUnzipStream_tag{
  z_stream zStream;
  slim_handle zipResource;
  slim_int current_offset;
  slim_int crc32, current_crc32;
  slim_int rest_in, rest_out;
  slim_short method;
} STUnzipStream;

typedef struct STCentralRecordCursor_tag {
  slim_handle unzip; /* STUnzip */
  slim_int current_record;
} STCentralRecordCursor;

static const slim_char endsig[] = {0x50, 0x4b, 0x05, 0x06};

/* **************************************************************** */
/* get_bytes                                                        */
/* **************************************************************** */
static slim_bool
get_bytes(STZipResource *pResource, slim_int off, slim_int len, slim_char *buf)
{
  while (len>0) {
    slim_int ret=
      (*pResource->read)(pResource, off, len, buf);
    
    if (ret>0) {
      off+=ret;
      buf+=ret;
      len-=ret;
    } else if (kWM_WouldBlock!=ret) {
      return slim_false;
    }
  }

  SLIM_ASSERT(0==len);
  return slim_true;
}

/* **************************************************************** */
/* read_central_record                                              */
/* **************************************************************** */
static slim_int 
read_central_record(STZipResource *pResource,
		    STCentralRecord *pRecord, slim_int *inout_offset,
                    slim_int reslen)
{
  slim_char record_data[46];
  slim_char *filename;

  if (*inout_offset < 0 || reslen - sizeof(record_data) <= *inout_offset) {
    return MPACKAGE_ERROR_PACKAGEFORMAT;
  }
  if(!get_bytes(pResource, *inout_offset, sizeof(record_data), record_data)) {
    return WMPACKAGE_ERROR_IO;
  }
  if (BYTES_TO_UINT(record_data)!=SIG_CENTRAL_HEADER) {
    return MPACKAGE_ERROR_PACKAGEFORMAT;
  }
  if (record_data[0x08] & 1) { /* general purpose bit flag Bit 0: encrypted */
    return MPACKAGE_ERROR_PACKAGEFORMAT;
  }
  pRecord->compression_method = BYTES_TO_USHORT(record_data + 0x0a);
  pRecord->crc32 = BYTES_TO_UINT(record_data + 0x10);
  pRecord->compressed_size = BYTES_TO_UINT(record_data + 0x14);
  pRecord->uncompressed_size = BYTES_TO_UINT(record_data + 0x18);
  pRecord->filename_length =BYTES_TO_USHORT(record_data+28);
  pRecord->localfile_offset=BYTES_TO_UINT(record_data+42);

  pRecord->filename = wm_handle_alloc(pRecord->filename_length + 1);
  if (pRecord->filename == slim_nil) {
    return MPACKAGE_ERROR_OUTOFMEMORY;
  }

  filename = wm_handle_lock(pRecord->filename);
  if (!get_bytes(pResource, *inout_offset + 0x2e, pRecord->filename_length, filename)) {
    wm_handle_unlock(pRecord->filename);
    wm_handle_free(pRecord->filename);
    pRecord->filename = slim_nil;
    return WMPACKAGE_ERROR_IO;
  }
  filename[pRecord->filename_length] = SLIM_C('\0');
  wm_handle_unlock(pRecord->filename);

  *inout_offset+=sizeof(record_data)+pRecord->filename_length
    +BYTES_TO_USHORT(record_data+30)
    +BYTES_TO_USHORT(record_data+32);

  return 0;
}

/* **************************************************************** */
/* read_central_records                                             */
/* **************************************************************** */
static slim_int
read_central_records(STUnzip *pUnzip, STZipResource *pResource)
{
  slim_int endsig_off, offset, minoff, reslen, i, out_status;
  slim_char buf[0x16];
  STCentralRecord *pRecords;

  reslen    =(*pResource->size)(pResource);
  if (reslen < 0x16) {
    return MPACKAGE_ERROR_PACKAGEFORMAT;
  }
  minoff    =reslen>MAX_END?reslen-MAX_END:0;
  endsig_off=reslen-0x16; /* 0x16: size of fixed area of [end of central directory record] */
  /* check package format */
  if (!get_bytes(pResource, 0, 4, buf)) {
    return WMPACKAGE_ERROR_IO;
  } else if (SIG_LOCAL_HEADER != BYTES_TO_UINT(buf)) {
    return MPACKAGE_ERROR_PACKAGEFORMAT;
  }
  /* find end of central dir record */
  while (endsig_off>=minoff) {
    if (!get_bytes(pResource, endsig_off, 4, buf)) {
      return WMPACKAGE_ERROR_IO;
    }
    if (slim_memcmp((void *)endsig, buf, 4)==0) {
      break;
    }
    endsig_off--;
  }
  if (endsig_off < minoff) {
    return MPACKAGE_ERROR_PACKAGEFORMAT;
  }

  /* read central dir records */
  if (!get_bytes(pResource, endsig_off, 0x16, buf)) {
    return WMPACKAGE_ERROR_IO;
  }
  offset = BYTES_TO_UINT(buf + 0x10);
  pUnzip->record_count = BYTES_TO_USHORT(buf + 0x0a);

  pUnzip->central_records
    = wm_handle_alloc(sizeof(STCentralRecord) * pUnzip->record_count);
  if (pUnzip->central_records==slim_nil) {
    return MPACKAGE_ERROR_OUTOFMEMORY;
  }
  pRecords = (STCentralRecord *)wm_handle_lock(pUnzip->central_records);

  for (i = 0; i < pUnzip->record_count; i++) {
    if ((out_status = read_central_record(pResource, &pRecords[i], &offset, reslen)) != 0) {
      for (i = i - 1; i >= 0; i--) {
        if (pRecords[i].filename != slim_nil) {
          wm_handle_free(pRecords[i].filename);
        }
      }
      wm_handle_unlock(pUnzip->central_records);
      wm_handle_free(pUnzip->central_records);
      return out_status;
    }
  }

  wm_handle_unlock(pUnzip->central_records);
  return 0;
}

/* **************************************************************** */
/* package_open_unzip                                                   */
/* **************************************************************** */
slim_handle
package_open_unzip(slim_handle zipResource,slim_int *out_status)
{
  slim_handle hUnzip;
  STUnzip *pUnzip;
  slim_int retval;

  hUnzip = wm_handle_alloc(sizeof(STUnzip));
  if (hUnzip == slim_nil) {
	  *out_status = MPACKAGE_ERROR_OUTOFMEMORY;
	  return slim_nil;
  }
  pUnzip = (STUnzip *)wm_handle_lock(hUnzip);

  pUnzip->zipResource = zipResource;
  retval=read_central_records
    (pUnzip, (STZipResource *)wm_handle_lock(zipResource));
  wm_handle_unlock(zipResource);
  wm_handle_unlock(hUnzip);

  *out_status = retval;

  if (retval == 0) {
    return hUnzip;
  }

  wm_handle_free(hUnzip);
  wm_handle_free(zipResource);
  return slim_nil;
}

/* **************************************************************** */
/* package_close_unzip                                                  */
/* **************************************************************** */
void
package_close_unzip(slim_handle unzip)
{
  slim_int i;
  STUnzip *pUnzip;
  STZipResource *pZipResource;
  STCentralRecord *pRecords;

  pUnzip = (STUnzip *)wm_handle_lock(unzip);

  pZipResource = (STZipResource *)wm_handle_lock(pUnzip->zipResource);
  (*pZipResource->close)(pZipResource);
  wm_handle_unlock(pUnzip->zipResource);
  wm_handle_free(pUnzip->zipResource);

  pRecords = (STCentralRecord *)wm_handle_lock(pUnzip->central_records);
  for (i = 0; i < pUnzip->record_count; i++) {
    if (pRecords[i].filename != slim_nil) {
      wm_handle_free(pRecords[i].filename);
    }
  }
  wm_handle_unlock(pUnzip->central_records);
  wm_handle_free(pUnzip->central_records);
  wm_handle_unlock(unzip);
  wm_handle_free(unzip);
}

/* **************************************************************** */
/* get_file_data_offset                                             */
/* **************************************************************** */
static slim_int
get_file_data_offset(STZipResource *pResource, STCentralRecord *pRecord)
{
  slim_char buf[0x1e];

  if (!get_bytes(pResource, pRecord->localfile_offset, 0x1e, buf)) {
    return -1;
  }
  if (BYTES_TO_UINT(buf)!=SIG_LOCAL_HEADER) {
    return -1;
  }

  return
    pRecord->localfile_offset + 0x1e
    + BYTES_TO_USHORT(buf + 0x1a) + BYTES_TO_USHORT(buf + 0x1c);
}

/* **************************************************************** */
/* init_stream                                                      */
/* **************************************************************** */
static slim_handle
init_stream_with_error(slim_handle hResource, STCentralRecord *pRecord, 
                       slim_int start_offset, slim_int *out_err)
{
  slim_handle hStream;
  STUnzipStream *pStream;
  STZipResource *pResource;

  *out_err = 0; /* No Err */

  hStream = wm_handle_alloc(sizeof(STUnzipStream));
  if (hStream==slim_nil) {
    *out_err = MPACKAGE_ERROR_OUTOFMEMORY;
    return slim_nil;
  }
  pStream = (STUnzipStream *)wm_handle_lock(hStream);
  pResource = (STZipResource *)wm_handle_lock(hResource);

  pStream->zipResource = hResource;
  pStream->current_offset = start_offset;
  pStream->current_crc32 = 0;

  pStream->method = (slim_short)pRecord->compression_method;
  pStream->crc32 = pRecord->crc32;
  pStream->rest_in = pRecord->compressed_size;
  pStream->rest_out = pRecord->uncompressed_size;

  if (pStream->method==METHOD_DEFLATED) {
    slim_memset(&pStream->zStream, 0, sizeof(pStream->zStream));
    switch(inflateInit2(&pStream->zStream, -MAX_WBITS)){
    case Z_MEM_ERROR:
      *out_err = MPACKAGE_ERROR_OUTOFMEMORY;
      wm_handle_unlock(hResource);
      wm_handle_unlock(hStream);
      wm_handle_free(hStream);
      return slim_nil;
    case Z_OK:
      break;
    default:
      goto error_out;
    }
  } else if(pStream->method!=METHOD_STORED) {
    goto error_out;
  }
  wm_handle_unlock(hResource);
  wm_handle_unlock(hStream);
  return hStream;

error_out:
  wm_handle_unlock(hResource);
  wm_handle_unlock(hStream);
  wm_handle_free(hStream);
  *out_err = WMPACKAGE_ERROR_IO;
  return slim_nil;
}
static slim_handle
init_stream(slim_handle hResource, STCentralRecord *pRecord, 
            slim_int start_offset)
{
  slim_int err;
  return init_stream_with_error(hResource, pRecord, start_offset , &err);
}

/* **************************************************************** */
/* read_stream_stored                                               */
/* **************************************************************** */
static slim_int
read_stream_stored(STUnzipStream *pStream, slim_char *out_buf, slim_int in_len)
{
  STZipResource *pResource;
  slim_int result;

  pResource = (STZipResource *)wm_handle_lock(pStream->zipResource);
  if ((slim_int)in_len > pStream->rest_in) {
    in_len = pStream->rest_in;
  }
  result
    = (*pResource->read)(pResource, pStream->current_offset, in_len, out_buf);
  if (result > 0) {
    pStream->rest_in-=result;
    pStream->current_offset+=result;
  }

  wm_handle_unlock(pStream->zipResource);
  return result;  
}

/* **************************************************************** */
/* read_stream_deflated                                             */
/* **************************************************************** */
static slim_int
read_stream_deflated(STUnzipStream *pStream, slim_char *out_buf, slim_int in_len)
{
  slim_int src_len, bytes_in;
  slim_char buf[1024];
  int    status;

  if (pStream->rest_in>0) {
    STZipResource *pResource;

    pResource=(STZipResource *)wm_handle_lock(pStream->zipResource);
    src_len  =pStream->rest_in>sizeof(buf)?sizeof(buf):pStream->rest_in;
    src_len  =(*pResource->read)
      (pResource, pStream->current_offset, src_len, buf);
    wm_handle_unlock(pStream->zipResource);
    if (src_len<=0) {
      return src_len;
    }
  } else {
    src_len=0;
  }

  pStream->zStream.next_out =out_buf;
  pStream->zStream.avail_out=in_len;
  pStream->zStream.next_in  =buf;
  pStream->zStream.avail_in =src_len;

  status=inflate(&pStream->zStream, Z_SYNC_FLUSH);
  if (!(status==Z_OK||status==Z_STREAM_END)) {
    return kWM_IOError;
  }
  bytes_in=src_len-pStream->zStream.avail_in;

  pStream->rest_in       -=bytes_in;
  pStream->current_offset+=bytes_in;

  return in_len-pStream->zStream.avail_out;
}

/* **************************************************************** */
/* package_get_canonical_path                                           */
/* **************************************************************** */
slim_int
package_get_canonical_path(slim_char *path, slim_int path_len,
                       slim_char *buf, slim_int buf_len)
{
  slim_char *p, *q, *r, *tmp, *sep_buf[1024];
  slim_int  sep_len=0;

  if (buf_len<path_len) {
    return 0;
  }
  p=path;
  q=p+path_len;
  r=buf;

  while (p<q) {
    tmp=p;

    while ('/'!=*p) {
      *r++=*p++;
      if (p>=q) {
        goto out;
      }
    }

    switch (p-tmp) {
    case 0:
      r--;
      break;
    case 1:
      if ('.'==tmp[0]) {
        r-=2;
        if (0!=sep_len) {
          sep_len--;
        } else {
          r=buf;
        }
      }
      break;
    case 2:
      if ('.'==tmp[0] && '.'==tmp[1]) {
        if (sep_len>=2) {
          sep_len-=2;
          r=sep_buf[sep_len];
        } else {
          return 0;
        }
      }
      break;
    }

    if ('/'==*p && buf!=r) {
      int r_done = 0;
      if(r < buf){
        r++;
        r_done = 1;
      }
      *r='/';
      sep_buf[sep_len++]=r;
      if(r_done == 0){
        r++;
      }
      p++;
    }
  }
 out:

  return r-buf;
}

/* **************************************************************** */
/* package_open_unzip_stream_with_error                                 */
/*                                                                  */
/* This function opens the unzip input stream.                      */
/* If failed, error code can be gotten.                             */
/*                                                                  */
/* Parameters:                                                      */
/*   unzip   - the unzip handle                                     */
/*   in_name - the file name                                        */
/*   in_len  - the length of 'in_name'                              */
/*   out_err - the error code                                       */
/*               WMPACKAGE_ERROR_IO           generic error             */
/*               MPACKAGE_ERROR_OUTOFMEMORY  memory error              */
/* ReturnValue:                                                     */
/*   the unzip input stream handle (slim_nil if error)                */
/* **************************************************************** */
slim_handle
package_open_unzip_stream_with_error(slim_handle unzip, slim_char *in_name, slim_int in_len, slim_int *out_err)
{
  slim_char           canonical_path[1024];
  slim_int           canonical_path_len;
  STUnzip         *pUnzip;
  STCentralRecord *pRecords, *pRecord=slim_nil;
  STZipResource   *pResource;
  slim_int           i, start_offset;
  slim_char           *name_buf;
  slim_handle         hUnzipStream;

  *out_err = 0; /* No Err */

  canonical_path_len=package_get_canonical_path
    (in_name, in_len, canonical_path, 1024);
  if (0!=canonical_path) {
    in_name =canonical_path;
    in_len  =canonical_path_len;
  }

  pUnzip   =(STUnzip *)wm_handle_lock(unzip);
  pRecords =(STCentralRecord *)wm_handle_lock(pUnzip->central_records);
  pResource=(STZipResource *)wm_handle_lock(pUnzip->zipResource);

  for(i = 0; i < pUnzip->record_count; i++){
    pRecord = &pRecords[i];

    if(in_len == pRecord->filename_length){
      name_buf = (slim_char *)wm_handle_lock(pRecord->filename);
      if(slim_memcmp(in_name, name_buf, in_len)==0){
        wm_handle_unlock(pRecord->filename);
	break;
      }
      wm_handle_unlock(pRecord->filename);
    }
  }
  if (i>=pUnzip->record_count) {
    *out_err = WMPACKAGE_ERROR_IO;
    goto error_out;
  }

  start_offset = get_file_data_offset(pResource, pRecord);
  if (start_offset < 0) {
    *out_err = WMPACKAGE_ERROR_IO;
    goto error_out;
  }
  hUnzipStream = init_stream_with_error(pUnzip->zipResource, pRecord, start_offset,out_err);

  wm_handle_unlock(pUnzip->zipResource);
  wm_handle_unlock(pUnzip->central_records);
  wm_handle_unlock(unzip);
  return hUnzipStream;

error_out:
#ifdef JV_DEBUG
  {
    jv_char          *msg;

/*
    JV_DP(("### package_open_unzip_stream : can't open %.*s(len=%d)", 
    in_len, in_name, in_len));
*/

    for(i=0; i<pUnzip->record_count; i++) {
      msg = (jv_char *)wm_handle_lock(pRecords[i].filename);
/*      JV_DP(("### str=%s, len=%d", msg, pRecord->filename_length)); */
      wm_handle_unlock(pRecords[i].filename);
    }
  }
#endif /* JV_DEBUG */

  wm_handle_unlock(pUnzip->zipResource);
  wm_handle_unlock(pUnzip->central_records);
  wm_handle_unlock(unzip);

  return slim_nil;
}

/* **************************************************************** */
/* package_open_unzip_stream_nocase_with_error                      */
/*                                                                  */
/* This function opens the unzip input stream                       */
/* matched by filename case-insensitively.                          */
/* If failed, error code can be gotten.                             */
/*                                                                  */
/* Parameters:                                                      */
/*   unzip   - the unzip handle                                     */
/*   in_name - the file name                                        */
/*   in_len  - the length of 'in_name'                              */
/*   out_err - the error code                                       */
/*               WMPACKAGE_ERROR_IO           generic error         */
/*               MPACKAGE_ERROR_OUTOFMEMORY  memory error           */
/*               WMPACKAGE_ERROR_NOTFOUND    stream not found       */
/*                                                                  */
/*             Caution! Values returned to 'out_err' are different  */
/*             from the ones of                                     */
/*             package_open_unzip_stream_nocase_with_error().       */
/*                                                                  */
/* ReturnValue:                                                     */
/*   the unzip input stream handle (slim_nil if error)              */
/* **************************************************************** */
slim_handle
package_open_unzip_stream_nocase_with_error(slim_handle unzip, slim_char *in_name, slim_int in_len, slim_int *out_err)
{
  slim_char           canonical_path[1024];
  slim_int           canonical_path_len;
  STUnzip         *pUnzip;
  STCentralRecord *pRecords, *pRecord=slim_nil;
  STZipResource   *pResource;
  slim_int           i, start_offset;
  slim_char           *name_buf;
  slim_handle         hUnzipStream;

  *out_err = 0; /* No Err */

  canonical_path_len=package_get_canonical_path
    (in_name, in_len, canonical_path, 1024);
  if (0!=canonical_path) {
    in_name =canonical_path;
    in_len  =canonical_path_len;
  }

  pUnzip   =(STUnzip *)wm_handle_lock(unzip);
  pRecords =(STCentralRecord *)wm_handle_lock(pUnzip->central_records);
  pResource=(STZipResource *)wm_handle_lock(pUnzip->zipResource);

  for(i = 0; i < pUnzip->record_count; i++){
    pRecord = &pRecords[i];

    if(in_len == pRecord->filename_length){
      name_buf = (slim_char *)wm_handle_lock(pRecord->filename);
      if(slim_strncmp_nocase(in_name, name_buf, in_len)==0){
        wm_handle_unlock(pRecord->filename);
	break;
      }
      wm_handle_unlock(pRecord->filename);
    }
  }
  if (i>=pUnzip->record_count) {
    *out_err = WMPACKAGE_ERROR_NOTFOUND;
    goto error_out;
  }

  start_offset = get_file_data_offset(pResource, pRecord);
  if (start_offset < 0) {
    *out_err = WMPACKAGE_ERROR_IO;
    goto error_out;
  }
  hUnzipStream = init_stream_with_error(pUnzip->zipResource, pRecord, start_offset,out_err);

  wm_handle_unlock(pUnzip->zipResource);
  wm_handle_unlock(pUnzip->central_records);
  wm_handle_unlock(unzip);
  return hUnzipStream;

error_out:
#ifdef JV_DEBUG
  {
    jv_char          *msg;

/*
    JV_DP(("### package_open_unzip_stream_nocase : can't open %.*s(len=%d)", 
    in_len, in_name, in_len));
*/

    for(i=0; i<pUnzip->record_count; i++) {
      msg = (jv_char *)wm_handle_lock(pRecords[i].filename);
/*      JV_DP(("### str=%s, len=%d", msg, pRecord->filename_length)); */
      wm_handle_unlock(pRecords[i].filename);
    }
  }
#endif /* JV_DEBUG */

  wm_handle_unlock(pUnzip->zipResource);
  wm_handle_unlock(pUnzip->central_records);
  wm_handle_unlock(unzip);

  return slim_nil;
}

/* **************************************************************** */
/* package_open_unzip_stream                                            */
/*                                                                  */
/* This function opens the unzip input stream.                      */
/*                                                                  */
/* Parameters:                                                      */
/*   unzip   - the unzip handle                                     */
/*   in_name - the file name                                        */
/*   in_len  - the length of 'in_name'                              */
/* ReturnValue:                                                     */
/*   the unzip input stream handle (slim_nil if error)                */
/* **************************************************************** */
slim_handle
package_open_unzip_stream(slim_handle unzip, slim_char *in_name, slim_int in_len)
{
  slim_int err;
  
  return package_open_unzip_stream_with_error(unzip, in_name, in_len, &err);
}

/* **************************************************************** */
/* package_close_unzip                                                  */
/*                                                                  */
/* This function closes the unzip input stream.                     */
/*                                                                  */
/* Parameters:                                                      */
/*   unzipStream - the unzip input stream handle                    */
/* **************************************************************** */
void
package_close_unzip_stream(slim_handle unzipStream)
{
  STUnzipStream *pStream;

  pStream = (STUnzipStream *)wm_handle_lock(unzipStream);

  if (pStream->method==METHOD_DEFLATED) {
    inflateEnd(&pStream->zStream);
  }
  wm_handle_unlock(unzipStream);
  wm_handle_free(unzipStream);
}

/* **************************************************************** */
/* package_read_unzip_stream                                            */
/*                                                                  */
/* This function reads the data from the unzip input stream.        */
/*                                                                  */
/* Parameters:                                                      */
/*   hStream - the unzip input stream handle                        */
/*   out_buf - the output buffer                                    */
/*   in_len  - the length of 'out_buf'                              */
/* ReturnValue:                                                     */
/*   the read byte count (0 if end of file,                         */
/*   kWM_WouldBlock if stream is blocked, kWM_IOError if error)     */
/* **************************************************************** */
slim_int
package_read_unzip_stream(slim_handle hStream, slim_char *out_buf, slim_int in_len)
{
  STUnzipStream *pStream;
  slim_int result;

  pStream = (STUnzipStream *)wm_handle_lock(hStream);
  if (pStream->rest_out==0) {
    result = 0;
    goto escape_point;
  }

  if (pStream->method==METHOD_STORED) {
    result = read_stream_stored(pStream, out_buf, in_len);
  } else if (pStream->method==METHOD_DEFLATED) {
    result = read_stream_deflated(pStream, out_buf, in_len);
  } else {
    result = kWM_IOError;
  }
  if(result > 0){
    if (pStream->rest_out-(slim_int)result > 0) {
      pStream->rest_out -= result;
    } else {
      pStream->rest_out = 0;
    }
    pStream->current_crc32 = crc32(pStream->current_crc32, out_buf, result);
  }

  if (pStream->rest_out == 0) {
escape_point:
    /* end of stream */
    if (pStream->crc32!=pStream->current_crc32) {
      result = kWM_IOError;
    }
  }
  wm_handle_unlock(hStream);
  return result;
}

/* **************************************************************** */
/* package_get_output_rest_bytes_of_unzip_stream                        */
/* **************************************************************** */
slim_int
package_get_output_rest_bytes_of_unzip_stream(slim_handle hStream)
{
  STUnzipStream *pStream;
  slim_int result;

  pStream = (STUnzipStream *)wm_handle_lock(hStream);
  result = (slim_int)pStream->rest_out;
  wm_handle_unlock(hStream);
  SLIM_ASSERT(result>=0);
  return result;
}

/* **************************************************************** */
/* package_get_central_record_cursor                                    */
/*                                                                  */
/* ReturnValue:                                                     */
/*   Cursor object                                                  */
/*   slim_nil if out of memory                                        */
/* **************************************************************** */
slim_handle
package_get_central_record_cursor(slim_handle unzip)
{
  STUnzip *pUnzip;
  STCentralRecordCursor *pRecordCursor;
  slim_handle hRecordCursor;

  pUnzip = (STUnzip *)wm_handle_lock(unzip);
  hRecordCursor = wm_handle_alloc(sizeof(STCentralRecordCursor));
  if (hRecordCursor == slim_nil) {
    goto bailout;
  }
  pRecordCursor = (STCentralRecordCursor *)wm_handle_lock(hRecordCursor);
  pRecordCursor->unzip = unzip;
  pRecordCursor->current_record = -1;
  wm_handle_unlock(hRecordCursor);

bailout:
  wm_handle_unlock(unzip);
  return hRecordCursor;
}
  
/* **************************************************************** */
/* package_central_record_cursor_advance                                */
/*                                                                  */
/* ReturnValue:                                                     */
/*   slim_true if record exists                                       */
/*   slim_false if record exhausted                                   */
/* **************************************************************** */
slim_bool
package_central_record_cursor_advance(slim_handle cursor)
{
  STUnzip *pUnzip;
  STCentralRecordCursor *pRecordCursor;
  slim_handle hUnzip;
  slim_int next_record;
  slim_bool ret;

  SLIM_ASSERT(cursor != slim_nil);
  pRecordCursor = (STCentralRecordCursor *)wm_handle_lock(cursor);
  hUnzip = pRecordCursor->unzip;
  pUnzip = (STUnzip *)wm_handle_lock(hUnzip);
  if (pRecordCursor->current_record == -1) {
    next_record = 0;
  } else {
    next_record = pRecordCursor->current_record + 1;
  }
  if (next_record >= pUnzip->record_count) {
    ret = slim_false;
    goto bailout;
  }
  pRecordCursor->current_record = next_record;
  ret = slim_true;

bailout:
  wm_handle_unlock(hUnzip);
  wm_handle_unlock(cursor);
  return ret;
}

/* **************************************************************** */
/* package_get_central_record_info                                      */
/*                                                                  */
/* ReturnValue:                                                     */
/*   slim_true if successfully read                                   */
/*   slim_false if I/O error                                          */
/* **************************************************************** */
slim_bool
package_get_central_record_info(slim_handle cursor, STZipCentralRecordInfo *out_info)
{
  STCentralRecordCursor *pRecordCursor;
  STUnzip *pUnzip;
  STCentralRecord *pRecords, *pRecord;
  slim_int len;
  slim_bool ret;
  slim_char *filename;

  pRecordCursor = (STCentralRecordCursor *)wm_handle_lock(cursor);
  pUnzip   =(STUnzip *)wm_handle_lock(pRecordCursor->unzip);
  pRecords =(STCentralRecord *)wm_handle_lock(pUnzip->central_records);

  SLIM_ASSERT(0 <= pRecordCursor->current_record && pRecordCursor->current_record < pUnzip->record_count);

  pRecord = &pRecords[pRecordCursor->current_record];

  len = pRecord->filename_length;
  if (out_info->name != slim_nil) {
    len = WM_MIN(len, out_info->max_name_len);
    filename = (slim_char *)wm_handle_lock(pRecord->filename);
    slim_memcpy(out_info->name, filename, len);
    wm_handle_unlock(pRecord->filename);
  }
  out_info->name_len = len;
  ret = slim_true;

  wm_handle_unlock(pUnzip->central_records);
  wm_handle_unlock(pRecordCursor->unzip);
  wm_handle_unlock(cursor);
  return ret;
}

/* **************************************************************** */
/* package_open_unzip_stream_from_central_record                        */
/*                                                                  */
/* ReturnValue:                                                     */
/*   the unzip input stream handle (slim_nil if error)                */
/* **************************************************************** */
slim_handle
package_open_unzip_stream_from_central_record(slim_handle cursor)
{
  STCentralRecordCursor *pRecordCursor;
  STUnzip         *pUnzip;
  STCentralRecord *pRecords, *pRecord;
  STZipResource   *pResource;
  slim_int           start_offset;
  slim_handle         hUnzipStream;

  pRecordCursor = (STCentralRecordCursor *)wm_handle_lock(cursor);
  pUnzip   =(STUnzip *)wm_handle_lock(pRecordCursor->unzip);
  pRecords =(STCentralRecord *)wm_handle_lock(pUnzip->central_records);
  pResource=(STZipResource *)wm_handle_lock(pUnzip->zipResource);

  SLIM_ASSERT(0 <= pRecordCursor->current_record && pRecordCursor->current_record < pUnzip->record_count);

  pRecord = &pRecords[pRecordCursor->current_record];

  start_offset = get_file_data_offset(pResource, pRecord);
  if(start_offset < 0) {
    hUnzipStream = slim_nil;
    goto bailout;
  }
  hUnzipStream = init_stream(pUnzip->zipResource, pRecord, start_offset);

bailout:
  wm_handle_unlock(pUnzip->zipResource);
  wm_handle_unlock(pUnzip->central_records);
  wm_handle_unlock(pRecordCursor->unzip);
  wm_handle_unlock(cursor);
  return hUnzipStream;
}

/* **************************************************************** */
/* package_central_record_cursor_advance                                */
/* **************************************************************** */
void
package_central_record_cursor_free(slim_handle cursor)
{
  wm_handle_free(cursor);
}


/* **************************************************************** */
/* packge_check_file_exists                                         */
/*                                                                  */
/* It must be passed canonical path. (Cannot use ".." and ".")      */
/* **************************************************************** */
slim_bool
packge_check_file_exists(slim_handle unzip, slim_char *in_name, slim_int in_len)
{
  STUnzip         *pUnzip;
  STCentralRecord *pRecords, *pRecord=slim_nil;
  STZipResource   *pResource;
  slim_int        i, exists;
  slim_char       *name_buf;
  exists = slim_false;

  SLIM_ASSERT(in_name != slim_nil);
  SLIM_ASSERT(in_len > 0);
  if (in_len <= 0) {
	  return slim_false;
  }

  pUnzip    = (STUnzip *)wm_handle_lock(unzip);
  pRecords  = (STCentralRecord *)wm_handle_lock(pUnzip->central_records);
  pResource = (STZipResource *)wm_handle_lock(pUnzip->zipResource);

  for(i = 0; i < pUnzip->record_count; i++){
    pRecord = &pRecords[i];

    if(in_len == pRecord->filename_length){
      name_buf = (slim_char *)wm_handle_lock(pRecord->filename);
      if(slim_memcmp(in_name, name_buf, in_len)==0){
        exists = slim_true;
        wm_handle_unlock(pRecord->filename);
	    break;
      }
      wm_handle_unlock(pRecord->filename);
    }
  }

  wm_handle_unlock(pUnzip->zipResource);
  wm_handle_unlock(pUnzip->central_records);
  wm_handle_unlock(unzip);
  return exists;
}

STCentralRecord *
package_lock_central_record(slim_handle cursor)
{
  STCentralRecordCursor *pRecordCursor;
  STUnzip *pUnzip;
  STCentralRecord *pRecords, *pRecord;

  pRecordCursor = (STCentralRecordCursor *)wm_handle_lock(cursor);
  pUnzip   =(STUnzip *)wm_handle_lock(pRecordCursor->unzip);
  pRecords =(STCentralRecord *)wm_handle_lock(pUnzip->central_records);
  SLIM_ASSERT(0 <= pRecordCursor->current_record && pRecordCursor->current_record < pUnzip->record_count);
  pRecord = &pRecords[pRecordCursor->current_record];
  wm_handle_unlock(pRecordCursor->unzip);
  wm_handle_unlock(cursor);

  return pRecord;
}

void
package_unlock_central_record(slim_handle cursor)
{
  STCentralRecordCursor *pRecordCursor;
  STUnzip *pUnzip;

  pRecordCursor = (STCentralRecordCursor *)wm_handle_lock(cursor);
  pUnzip   =(STUnzip *)wm_handle_lock(pRecordCursor->unzip);
  wm_handle_unlock(pUnzip->central_records);
  wm_handle_unlock(pRecordCursor->unzip);
  wm_handle_unlock(cursor);
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#if defined(JV_DEBUG) && defined(JV_USE_UNIT_TEST) 
#include "test/test_jvunzip.c"
#endif /* JV_USE_UNIT_TEST */

/*
  Local Variables:
  mode: c
  tab-width: 8
  c-basic-offset: 2
  indent-tabs-mode: nil
  End:
*/

