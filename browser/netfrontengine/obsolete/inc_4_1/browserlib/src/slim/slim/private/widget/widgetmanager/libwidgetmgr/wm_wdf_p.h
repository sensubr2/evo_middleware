/*
 * wm_wdf_p.h
 * Copyright (C) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined WMWDF_P_H
#define WMWDF_P_H

/* PROTECTED API */
WM_PROTECTED slim_bool TWMWdf_Initialize(TWMWdf *self);
WM_PROTECTED void TWMWdf_Finalize(TWMWdf *self);
WM_PROTECTED slim_int TWMWdf_Get(TWMWdf *self, slim_int in_tag, slim_int in_index, slim_char **out_buf);
WM_PROTECTED slim_int WMWdf_ParseWDF(TWMWdf *in_wdf);
WM_PROTECTED slim_int WMWdf_ParseManifest(TWMWdf *in_wdf);
WM_PROTECTED slim_bool wmutil_ss_iprefix_ss(slim_char *in_s, slim_int in_slen, slim_char *in_t, slim_int in_tlen);

#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
WM_PROTECTED slim_bool TWMWdf_SetAttributeSS(TWMWdf *self, slim_int in_tag, slim_int in_index, slim_char *in_attribute, slim_int in_attri_len);
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */

#endif /* !WMWDF_P_H */
