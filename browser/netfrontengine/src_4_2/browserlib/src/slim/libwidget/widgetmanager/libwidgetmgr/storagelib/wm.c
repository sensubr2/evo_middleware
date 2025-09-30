/*
 * WM.c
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
#include <slim/widget/widgetmanager/libwidgetmgr/wm.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

WM_PROTECTED slim_int
wmutil_ErrorConvertFromAMSFS(slim_int error_code)
{
	switch (error_code) {
	/* SLIM_WM_E_FILEIO */
	case SLIM_FS_E_OPEN:
		/* FALLTHROUGH */
	case SLIM_FS_E_DELETE:
		/* FALLTHROUGH */
	case SLIM_FS_E_READ:
		/* FALLTHROUGH */
	case SLIM_FS_E_WRITE:
		/* FALLTHROUGH */
	case SLIM_FS_E_SEEK:
		return SLIM_WM_E_FILEIO;
	
	/* SLIM_WM_E_ILLEGAL_STATE */
	case SLIM_FS_E_ILLEGAL_STATE:
		return SLIM_WM_E_ILLEGAL_STATE;
	
	/* SLIM_WM_E_EXIST */
	case SLIM_FS_E_EXIST:
		return SLIM_WM_E_EXIST;
	
	/* SLIM_WM_E_TOOMANY */
	case SLIM_FS_E_TOOMANY:
		return SLIM_WM_E_TOOMANY;
	/* etc... */
	default:
		SLIM_ASSERT(SLIM_E_enum_tail < error_code && error_code < SLIM_E_OK);
		return error_code;
	}
}

WM_PROTECTED void
wmutil_serialized_data(slim_byte *out_buf, slim_int *inout_offset, slim_int in_data)
{
	SLIM_ASSERT(out_buf != slim_nil);
	SLIM_ASSERT(inout_offset != slim_nil);
	
	WM_UTIL_WRITE_INT32(out_buf, *inout_offset, in_data);
	*inout_offset += WM_UTIL_32BIT_DATA_SIZE;
}

WM_PROTECTED void
wmutil_serialized_buffer(slim_byte *out_buf, slim_int *inout_offset, slim_byte *in_data, slim_int in_data_size)
{
	SLIM_ASSERT(out_buf != slim_nil);
	SLIM_ASSERT(inout_offset != slim_nil);
	SLIM_ASSERT(in_data != slim_nil);
	SLIM_ASSERT(in_data_size >= 0);
	
	if (in_data_size > 0) {
		slim_memcpy(out_buf + (*inout_offset), in_data, in_data_size);
		*inout_offset += in_data_size;
	}
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */
