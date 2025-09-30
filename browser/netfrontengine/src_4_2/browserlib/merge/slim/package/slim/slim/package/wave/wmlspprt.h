/*
   wmlspprt.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef WMLSPPRT_H
#define WMLSPPRT_H

SLIM_BEGIN_C_LINKAGE

/*	MACRO	*/
#define TWMLSupport_IsEmpty(self) (TWMLSupport_Length((self)) == 0)

/*	type	*/
typedef struct iTWMLSupport_ iTWMLSupport;
typedef iTWMLSupport ** TWMLSupport;

#ifdef SLIM_CONFIG_USE_WML
/*		*/
/*	API	*/
/*		*/
TWMLSupport WMLSupport_New(TAWSPane in_pane);
void TWMLSupport_Delete(TWMLSupport self);
TAWSPane TWMLSupport_Pane(TWMLSupport self);
slim_bool TWMLSupport_DoButtonAdd(TWMLSupport self, TAWSPane in_pane, slim_char *in_label, slim_int in_len, slim_int in_charset, slim_int in_type, slim_bool in_optional, slim_pix in_target);
slim_int TWMLSupport_CharSet(TWMLSupport self);
slim_int TWMLSupport_Length(TWMLSupport self);
slim_pix TWMLSupport_Nth(TWMLSupport self, slim_int in_n);
slim_pix TWMLSupport_First(TWMLSupport self);
slim_pix TWMLSupport_Next(TWMLSupport self, slim_pix current);
TString TWMLSupport_GetItem(TWMLSupport self, slim_pix in_pix, TAWSPane * out_pane, slim_int * out_type, slim_bool * out_optional, slim_pix * out_pix);

#else

#define WMLSupport_New(in_pane) (slim_nil)
#define TWMLSupport_Delete(self) ((void)0)
#define TWMLSupport_Pane(self) (slim_nil)
#define TWMLSupport_DoButtonAdd(self, in_pane, in_label, in_len, in_charset, in_type, in_optional, in_target) (slim_false)
#define TWMLSupport_CharSet(self) (SLIM_CHARSET_UNKNOWN)
#define TWMLSupport_Length(self) (0)
#define TWMLSupport_Nth(self, in_n) (slim_pix_nil)
#define TWMLSupport_First(self) (slim_pix_nil)
#define TWMLSupport_Next(self, current) (slim_pix_nil)
#define TWMLSupport_GetItem(self, in_pix, out_pane, out_type, out_optional, out_pix) (slim_nil)

#endif /* SLIM_CONFIG_USE_WML */

SLIM_END_C_LINKAGE

#endif	/* WMLSPPRT_H */
