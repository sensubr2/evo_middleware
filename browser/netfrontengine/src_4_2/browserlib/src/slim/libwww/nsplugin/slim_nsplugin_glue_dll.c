/*
	slim_nsplugin_glue_dll.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/npglue.h>

void *
AP_LockStream(NPP instance, NPStream *stream, int32 *out_len)
{
	TNSPluginNF3Funcs *funcs;

	if (NPN_GetValue(instance, NPNVNF3Funcs, &funcs) == NPERR_NO_ERROR)
		return (*funcs->fLockStreamProc)(instance, stream, out_len);
	*out_len = 0;
	return slim_nil;
}

void
AP_UnlockStream(NPP instance, NPStream *stream)
{
	TNSPluginNF3Funcs *funcs;

	if (NPN_GetValue(instance, NPNVNF3Funcs, &funcs) == NPERR_NO_ERROR)
		(*funcs->fUnlockStreamProc)(instance, stream);
}

void
AP_SetTimer(NPP instance, int32 in_hz, slim_embed_timer_proc in_proc)
{
	TNSPluginNF3Funcs *funcs;

	if (NPN_GetValue(instance, NPNVNF3Funcs, &funcs) == NPERR_NO_ERROR)
		(*funcs->fSetTimerProc)(instance, in_hz, in_proc);
}

void
AP_KillTimer(NPP instance)
{
	TNSPluginNF3Funcs *funcs;

	if (NPN_GetValue(instance, NPNVNF3Funcs, &funcs) == NPERR_NO_ERROR)
		(*funcs->fKillTimerProc)(instance);
}

static TAWSEmbedInterface *
APA_AWSEmbedInterface(NPP instance)
{
	TNSPluginNF3Funcs *funcs;

	if (NPN_GetValue(instance, NPNVNF3Funcs, &funcs) == NPERR_NO_ERROR)
		return (*funcs->fGetAWSEmbedInterfaceProc)(instance);
	return slim_nil;
}

TAWSFont
APA_FindFont(NPP instance, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset)
{
	TNSPluginNF3Funcs *funcs;
	TAWSFont font;

	if (NPN_GetValue(instance, NPNVNF3Funcs, &funcs) == NPERR_NO_ERROR) {
		SLIM_LOG_FUNCENTER(APA, FindFont, 0, ("family=%s", in_font_family));
		font = (*funcs->fFindFontProc)(instance, in_font_family, in_font_style, in_charset);
		SLIM_LOG_FUNCEXIT(("ret=%d", font));
		return font;
	}
	return slim_nil;
}

void
APA_ForgetFont(NPP instance, TAWSFont in_font)
{
	TAWSEmbedInterface *embed_if;

	embed_if = APA_AWSEmbedInterface(instance);
	SLIM_LOG_FUNCENTER(APA, ForgetFont, in_font, (""));
	(*embed_if->fForgetFontProc)(in_font);
	SLIM_LOG_FUNCEXIT((""));
}

void
APA_DrawText(NPP instance, TAWSEmbedWindow in_pane, TAWSDrawContext in_dc, TAWSFont in_font,
	slim_char *in_s, slim_int in_len, slim_int in_charset, 
	slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height,
	TColor in_color)
{
	TAWSEmbedInterface *embed_if;
	TDrawTextInfo text_info;
#ifndef SLIM_ENABLE_DRAWSPACE
	if (in_color == SLIM_COLOR_TRANSPARENT)
		return;
	if (in_len == 0)
		return;
	if (in_len == 1) {
		if (slim_isnongraph((slim_int)*in_s))
			return;
	}
#endif
	embed_if = APA_AWSEmbedInterface(instance);
	SLIM_LOG_FUNCENTER(APA, DrawText, 0, ("len=%d", in_len));
	TDrawTextInfo_Initialize(&text_info, in_charset, in_x, in_y, in_width, in_height,
		SLIM_AWS_TEXT_DIRECTION_LTR | SLIM_AWS_TEXT_BIDI_NORMAL, 
		0, 0, in_font, in_color);
	(*embed_if->fDrawTextProc)(in_pane, in_dc, in_s, in_len, &text_info);
	SLIM_LOG_FUNCEXIT((""));
}

void
APA_FillRect(NPP instance, TAWSEmbedWindow in_pane, TAWSDrawContext in_dc, TRect *in_r, TColor in_color)
{
	TAWSEmbedInterface *embed_if;

	embed_if = APA_AWSEmbedInterface(instance);
	SLIM_LOG_FUNCENTER(APA, FillRect, 0, (""));
	(*embed_if->fFillRectProc)(in_pane, in_dc, in_r, in_color);
	SLIM_LOG_FUNCEXIT((""));
}

void
APA_BitBlt(NPP instance, TAWSEmbedWindow in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap,
	TRect *in_r, slim_int in_src_x, slim_int in_src_y)
{
	TAWSEmbedInterface *embed_if;

	embed_if = APA_AWSEmbedInterface(instance);
	SLIM_LOG_FUNCENTER(APA, BitBlt, 0, (""));
	(*embed_if->fBitBltProc)(in_pane, in_dc, in_pixmap, in_r, in_src_x, in_src_y);
	SLIM_LOG_FUNCEXIT((""));
}

void
APA_InvalRect(NPP instance, TAWSEmbedWindow in_pane, TRect *in_r)
{
	TAWSEmbedInterface *embed_if;

	embed_if = APA_AWSEmbedInterface(instance);
	SLIM_LOG_FUNCENTER(APA, InvalRect, 0, (""));
	(*embed_if->fInvalRectProc)(in_pane, in_r);
	SLIM_LOG_FUNCEXIT((""));
}

void
APA_UpdateWindow(NPP instance, TAWSEmbedWindow in_pane)
{
	TAWSEmbedInterface *embed_if;

	embed_if = APA_AWSEmbedInterface(instance);
	SLIM_LOG_FUNCENTER(APA, UpdateWindow, 0, (""));
	(*embed_if->fUpdateWindowProc)(in_pane);
	SLIM_LOG_FUNCEXIT((""));
}
