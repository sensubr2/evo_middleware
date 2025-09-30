/*
 * wmpackage.c
 * Copyright (C) 2002-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access CO., LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/libcore.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_packageunzip_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_package_p.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

/* static */
static slim_int wmpackage_STZipResource_read(STZipResource *self, slim_int in_offset, slim_int in_len, slim_byte *out_buf);
static const slim_byte* wmpackage_STZipResource_locate(STZipResource *self);
static void wmpackage_STZipResource_unlocate(STZipResource *self);
static slim_int wmpackage_STZipResource_size(STZipResource *self);
static void wmpackage_STZipResource_close(STZipResource *self);
static slim_int wmpackage_extract_stream(slim_handle unzip_stream_h, TWMPackage *xout);
static slim_bool wmutil_ss_postfix_ss(slim_char *in_s, slim_int in_slen, slim_char *in_t, slim_int in_tlen);


const slim_char *const g_wm_manifest_string = SLIM_T("META-INF/MANIFEST.MF");

#define EXTENSION_CLASS SLIM_T(".class")
#define EXTENSION_CLASS_LEN 6

typedef struct STZipResourceEx_{
	struct STZipResource_tag zip;
	slim_vhandle package_h;
	slim_int     package_len;
} STZipResourceEx;

static slim_int
wmpackage_ConvertErrorCodeFromSTUnzip(slim_int in_code)
{
	switch (in_code) {
	case WMPACKAGE_ERROR_IO:
		return SLIM_WM_E_FILEIO;
	case MPACKAGE_ERROR_PACKAGEFORMAT:
		return SLIM_WM_E_INVALID_PACKAGE;
	case MPACKAGE_ERROR_OUTOFMEMORY:
		return SLIM_E_NOMEM;
	case WMPACKAGE_ERROR_NOTFOUND:
		return SLIM_E_NOTFOUND;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
}

static slim_int
wmpackage_STZipResource_read(STZipResource *self, 
                          slim_int in_offset, slim_int in_len, slim_byte *out_buf)
{
	slim_byte *package;
	slim_int  len = 0;
	STZipResourceEx *pResouce;
	
	pResouce = (STZipResourceEx*)self;
	if (pResouce->package_len <= in_offset) {
		return 0; /* EOF */
	}
	package = (slim_byte *)wm_vhandle_locate(pResouce->package_h);
	len = SLIM_MIN(in_len, pResouce->package_len - in_offset);
	slim_memcpy(out_buf, package + in_offset, len);
	wm_vhandle_unlocate(pResouce->package_h);

	return len;
}

static const slim_byte*
wmpackage_STZipResource_locate(STZipResource *self)
{
	STZipResourceEx *pResouce = (STZipResourceEx*)self;
	return (const slim_byte*)wm_vhandle_locate(pResouce->package_h);
}

static void
wmpackage_STZipResource_unlocate(STZipResource *self)
{
	STZipResourceEx *pResouce = (STZipResourceEx*)self;
	wm_vhandle_unlocate(pResouce->package_h);
}

static slim_int
wmpackage_STZipResource_size(STZipResource *self)
{
	STZipResourceEx *pResouce;
	
	pResouce = (STZipResourceEx*)self;
	return pResouce->package_len;
}

static void
wmpackage_STZipResource_close(STZipResource *self)
{
}

slim_handle
wmpackage_open(slim_vhandle package_h, slim_int package_len, slim_int *out_status)
{
	slim_handle resource_h, handle;
	STZipResourceEx *resource;
	slim_int status;

	resource_h = wm_handle_alloc(sizeof(STZipResourceEx));
	if (!resource_h) {
		*out_status = SLIM_E_NOMEM;
		return slim_nil;
	}
	resource = (STZipResourceEx *)wm_handle_locate(resource_h);
	resource->package_h   =  package_h;
	resource->package_len =  package_len;
	resource->zip.read  = wmpackage_STZipResource_read;
	resource->zip.size  = wmpackage_STZipResource_size;
	resource->zip.close = wmpackage_STZipResource_close;
	resource->zip.stzr_locate = wmpackage_STZipResource_locate;
	resource->zip.stzr_unlocate = wmpackage_STZipResource_unlocate;
	wm_handle_unlocate(resource_h);

	handle = package_open_unzip(resource_h, &status);

	if (handle == slim_nil) {
		*out_status = wmpackage_ConvertErrorCodeFromSTUnzip(status);
		/* When package_open_unzip() fails, resource_h has been liberated. */
		return slim_nil;
	}

	return handle;
}

void
wmpackage_close(slim_handle unzip_h)
{
	SLIM_ASSERT(unzip_h != slim_nil);

	package_close_unzip(unzip_h);
}

static slim_int
wmpackage_extract_stream(slim_handle unzip_stream_h, TWMPackage *xout)
{
	slim_int      offset = 0;
	slim_int      read_size = 0;
	slim_int      result = SLIM_E_OK;
	slim_byte     *data;

	SLIM_ASSERT(unzip_stream_h != slim_nil);
	SLIM_ASSERT(xout != slim_nil);

	xout->data_len = package_get_output_rest_bytes_of_unzip_stream(unzip_stream_h);
	if (xout->data_len < 0) {
		package_close_unzip_stream(unzip_stream_h);
		return SLIM_WM_E_INVALID_PACKAGE;
	} else if (xout->data_len == 0) {
		xout->data_h = slim_nil;
		package_close_unzip_stream(unzip_stream_h);
		return SLIM_E_OK;
	}

	xout->data_h = wm_handle_alloc(xout->data_len);
	if (!xout->data_h) {
		package_close_unzip_stream(unzip_stream_h);
		return SLIM_E_NOMEM;
	}

	data = (slim_byte *)wm_handle_lock(xout->data_h);
	while (offset < xout->data_len) {
		read_size = package_read_unzip_stream(unzip_stream_h, data + offset, xout->data_len - offset);
		if (read_size < 0) {
			result = SLIM_WM_E_INVALID_PACKAGE;
			break;
		}
		offset += read_size;
	}
	wm_handle_unlock(xout->data_h);

	if (result != SLIM_E_OK) {
		wm_handle_free(xout->data_h);
		xout->data_h = slim_nil;
	}

	package_close_unzip_stream(unzip_stream_h);

	return result;
}

slim_int
wmpackage_extract(slim_handle unzip_h, slim_char *in_name, slim_int in_name_len, TWMPackage *xout)
{
	slim_handle   unzip_stream_h;
	slim_int status;

	SLIM_ASSERT(xout != slim_nil);
	SLIM_ASSERT(unzip_h != slim_nil);
	SLIM_ASSERT(in_name != slim_nil);
	SLIM_ASSERT(in_name_len >= 0);

	slim_memset(xout, 0, sizeof(TWMPackage));

	unzip_stream_h = package_open_unzip_stream_with_error(unzip_h, in_name, in_name_len, &status);

	if (unzip_stream_h == slim_nil) {
		status = wmpackage_ConvertErrorCodeFromSTUnzip(status);
		goto error;
	}

	return wmpackage_extract_stream(unzip_stream_h, xout);

error:
	return status;
}

slim_int
wmpackage_extract_nocase(slim_handle unzip_h, slim_char *in_name, slim_int in_name_len, TWMPackage *xout)
{
	slim_handle   unzip_stream_h;
	slim_int status;

	SLIM_ASSERT(xout != slim_nil);
	SLIM_ASSERT(unzip_h != slim_nil);
	SLIM_ASSERT(in_name != slim_nil);
	SLIM_ASSERT(in_name_len >= 0);

	slim_memset(xout, 0, sizeof(TWMPackage));

	unzip_stream_h = package_open_unzip_stream_nocase_with_error(unzip_h, in_name, in_name_len, &status);

	if (unzip_stream_h == slim_nil) {
		status = wmpackage_ConvertErrorCodeFromSTUnzip(status);
		goto error;
	}

	return wmpackage_extract_stream(unzip_stream_h, xout);

error:
	return status;
}

void
wmpackage_dispose(TWMPackage *self){

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(self->data_h != slim_nil);

	wm_handle_free( self->data_h );
	self->data_h = slim_nil;
	self->data_len =0;
}

/**
 * Checks file exists in root directory.
  *
 * It must be passed canonical path. (Cannot use ".." and ".")
 */
slim_int
wmpackage_check_file_exists(slim_handle unzip_h, slim_char *in_name, slim_int in_name_len)
{
	slim_int result;

	SLIM_ASSERT(unzip_h != slim_nil);
	SLIM_ASSERT(in_name != slim_nil);
	SLIM_ASSERT(in_name_len > 0);
	if (in_name_len <= 0) {
		return SLIM_E_INVAL;
	}

	result = packge_check_file_exists(unzip_h, in_name, in_name_len);

	if (result) {
		return SLIM_E_OK;
	} else {
		return SLIM_E_NOTFOUND;
	}
}

slim_int
wmpackage_foreach_record(slim_handle unzip_h, wmpackage_record_proc in_proc, slim_opaque in_proc_arg)
{
	slim_handle cursor_h;
	slim_int result;

	SLIM_ASSERT(unzip_h != slim_nil);
	SLIM_ASSERT(in_proc != slim_nil);
	
	cursor_h = package_get_central_record_cursor(unzip_h);
	if (cursor_h == slim_nil) {
		return SLIM_E_NOMEM;
	}
	result = wmpackage_central_record_cursor_foreach(cursor_h, in_proc, in_proc_arg);
	package_central_record_cursor_free(cursor_h);

	return result;
}

/* Advance cursor until .class file is found */
slim_int
wmpackage_central_record_cursor_advance_classfile(slim_handle cursor_h)
{
	STZipCentralRecordInfo info;

	for (;;) {
		if (! package_central_record_cursor_advance(cursor_h)) {
			return SLIM_E_NOTFOUND;
		}
		info.name = slim_nil;
		info.max_name_len = 0;
		if (! package_get_central_record_info(cursor_h, &info)) {
			return SLIM_WM_E_ILLEGAL_STATE;
		}
		info.name = wm_memory_alloc(info.name_len);
		if (info.name == slim_nil) {
			return SLIM_E_NOMEM;
		}
		info.max_name_len = info.name_len;
		if (! package_get_central_record_info(cursor_h, &info)) {
			wm_memory_free(info.name);
			return SLIM_WM_E_ILLEGAL_STATE;
		}
		if (wmutil_ss_postfix_ss(info.name, info.name_len, EXTENSION_CLASS, EXTENSION_CLASS_LEN)) {
			wm_memory_free(info.name);
			break;
		}
		wm_memory_free(info.name);
	}

	return SLIM_E_OK;
}

/* Advance cursor until specified class file is found */
slim_int
wmpackage_central_record_cursor_advance_classname(slim_handle cursor_h,
											   slim_byte *in_name, slim_int in_name_len)
{
	STZipCentralRecordInfo info;
	slim_byte *buf, *p, *q;
	slim_int ret;
	slim_int i;

	buf = wm_memory_alloc(in_name_len + EXTENSION_CLASS_LEN);
	if (buf == slim_nil) {
		return SLIM_E_NOMEM;
	}

	for (;;) {
		if (! package_central_record_cursor_advance(cursor_h)) {
			ret = SLIM_E_NOTFOUND;
			goto bailout;
		}
		info.name = slim_nil;
		info.max_name_len = 0;
		if (! package_get_central_record_info(cursor_h, &info)) {
			ret = SLIM_WM_E_ILLEGAL_STATE;
			goto bailout;
		}
		if (info.name_len != in_name_len + EXTENSION_CLASS_LEN) {
			continue;
		}
		info.name = buf;
		info.max_name_len = info.name_len;
		if (! package_get_central_record_info(cursor_h, &info)) {
			ret = SLIM_WM_E_ILLEGAL_STATE;
			goto bailout;
		}
		if (! wmutil_ss_postfix_ss(info.name, info.name_len, EXTENSION_CLASS, EXTENSION_CLASS_LEN)) {
			continue;
		}

		/* Test if in_name.replace('.','/').equals(buf) */
		/* TODO: use package_get_canonical_path() ? */
		p = in_name;
		q = buf;
		for (i = 0; i < in_name_len; i++, p++, q++) {
			if ((*p != *q && ! (*p == '.' && *q == '/')) || *q == '.') {
				continue;
			}
		}
		break;
	}
	ret = SLIM_E_OK;

bailout:
	wm_memory_free(buf);
	return ret;
}

slim_int
wmpackage_central_record_cursor_foreach(slim_handle cursor_h, wmpackage_record_proc in_proc, slim_opaque in_proc_arg)
{
	STCentralRecord *record;
	slim_int result;
	
	while (package_central_record_cursor_advance(cursor_h)) {
		record = package_lock_central_record(cursor_h);
		result = (*in_proc)(in_proc_arg, record);
		package_unlock_central_record(cursor_h);
		if (result != SLIM_POLL_CONTINUE)
			return result;
	}
	
	return SLIM_E_OK;
}

slim_bool
wmpackage_extract_from_central_record(slim_handle cursor_h, TWMPackage *xout)
{
	slim_handle   unzip_stream_h;

	SLIM_ASSERT(cursor_h != slim_nil);
	SLIM_ASSERT(xout != slim_nil);

	slim_memset(xout, 0, sizeof(TWMPackage));
	xout->data_h = slim_nil;
	xout->data_len = 0;

	unzip_stream_h = package_open_unzip_stream_from_central_record(cursor_h);
	if (!unzip_stream_h) {
		return slim_false;
	}

	return wmpackage_extract_stream(unzip_stream_h, xout);
}

slim_int
wmutil_get_canonical_path(slim_char *in_path, slim_int in_path_len, slim_char *in_buf, slim_int in_buf_len)
{
	return package_get_canonical_path(in_path, in_path_len, in_buf, in_buf_len);
}

static slim_bool
wmutil_ss_postfix_ss(slim_char *in_s, slim_int in_slen,
                      slim_char *in_t, slim_int in_tlen)
{
	slim_char *s_end, *t_end;

	SLIM_ASSERT(in_s != slim_nil);
	SLIM_ASSERT(in_t != slim_nil);

	if (in_slen < in_tlen) {
		return slim_false;
	}
	s_end = in_s + in_slen;
	t_end = in_t + in_tlen;
	while (in_tlen-- > 0){
		if (*--s_end != *--t_end) {
			return slim_false;
		}
	}
	return slim_true;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

/*
Local Variables:
mode: c
tab-width: 4
c-basic-offset: 4
indent-tabs-mode: t
End:
*/
