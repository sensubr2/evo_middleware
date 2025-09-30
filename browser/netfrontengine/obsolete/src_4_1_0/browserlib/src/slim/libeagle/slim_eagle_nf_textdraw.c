/*
	slim_eagle_nf_textdraw.c
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/libeagle.h>

#ifdef SLIM_CONFIG_USE_EAGLE

static TEAGLETextDrawFont 
NFTextDraw_FindFontProc(TEAGLETextDraw* self, TEAGLETextDrawContext in_ctx, slim_char* in_family,
						TFontStyle* in_style, slim_int in_charset, slim_int *out_actual_font_size)
{
#ifdef SLIM_CONFIG_USE_PLATE
	TBrowserPane* pane;
	TBrowserWindow* window;
	TFontDatabase *db;
	TFontDatabaseFont* db_font;
	slim_int sz;
	pane   = (TBrowserPane*)in_ctx;

	window  = TBrowserPane_BrowserWindow(pane);
	db = TBrowserPane_AWSFontDatabase(pane);
	sz = TFontDatabase_GetActualFontSize(db, pane, in_style->fFontSize);
	db_font = TFontDatabase_FindFont(db, in_family, in_style, sz, in_charset);
	SLIM_ASSERT(db_font != slim_nil);
	*out_actual_font_size = sz;
	return (TEAGLETextDrawFont)TBrowserPane_AWSFindFont(pane, db_font, sz, in_family, in_style, in_charset);
#else
	TBrowserPane* pane;
	TBrowserWindow* window;
	TFontDatabaseFont* db_font;
	slim_int sz;
	pane   = (TBrowserPane*)in_ctx;

	window  = TBrowserPane_BrowserWindow(pane);
	sz = TFontDatabase_GetActualFontSize(window->fAWSInterface->fFontDatabase, pane, in_style->fFontSize);
	db_font = TFontDatabase_FindFont(window->fAWSInterface->fFontDatabase, in_family, in_style, sz, in_charset);
	SLIM_ASSERT(db_font != slim_nil);
	*out_actual_font_size = sz;
	return (TEAGLETextDrawFont)TBrowserPane_AWSFindFont(pane, db_font, sz, in_family, in_style, in_charset);
#endif
}

static void 
NFTextDraw_ForgetFontProc(TEAGLETextDraw* self, TEAGLETextDrawContext in_ctx, TEAGLETextDrawFont in_font)
{
	TBrowserPane* pane;
	pane = (TBrowserPane*)in_ctx;

	TBrowserPane_AWSForgetFont(pane, (TAWSFont)in_font);
}

static void
NFTextDraw_GetFontMetricsProc(TEAGLETextDraw* self, TEAGLETextDrawContext in_ctx, TEAGLETextDrawFont in_font,
							  slim_int in_actual_font_size, TFontMetrics *out_metrics)
{
	TFontMetricsInfo info;
	TBrowserPane* pane;
	pane = (TBrowserPane*)in_ctx;

	TBrowserPane_AWSGetFontMetricsInfo(pane, (TAWSFont)in_font, &info);

	out_metrics->fAscent  = info.fAscent;
	out_metrics->fDescent = info.fDescent;
	if (info.fHeight >= 0)
		out_metrics->fHeight  = info.fHeight;
	else
		out_metrics->fHeight  = in_actual_font_size;
	/* EAGLE does not use these */
	out_metrics->fMinWidth = out_metrics->fMaxWidth = 0; 
}

static slim_int
NFTextDraw_GetTextWidthProc(TEAGLETextDraw* self, TEAGLETextDrawContext in_ctx, TEAGLETextDrawFont in_font, slim_char* in_s, slim_int in_len, slim_int in_charset)
{
	TBrowserPane* pane;
	pane = (TBrowserPane*)in_ctx;

	return TBrowserPane_AWSGetCharsWidth(pane, (TAWSFont)in_font, in_s, in_len, in_charset);
}

SLIM_API slim_bool
TNFTextDraw_Initialize(TNFTextDraw* in_draw)
{
	slim_memset(in_draw, 0, sizeof(TNFTextDraw));
	in_draw->fBase.fFindFontProc = NFTextDraw_FindFontProc;
	in_draw->fBase.fForgetFontProc = NFTextDraw_ForgetFontProc;
	in_draw->fBase.fGetTextWidthProc = NFTextDraw_GetTextWidthProc;
	in_draw->fBase.fGetFontMetricsProc = NFTextDraw_GetFontMetricsProc;
	in_draw->fBase.fDrawTextToPixelMapProc = slim_nil;

	return slim_true;
}

SLIM_API void
TNFTextDraw_Finalize(TNFTextDraw* in_draw)
{

}

SLIM_API void
TNFTextDraw_SetDrawTextToPixelMapProc(TNFTextDraw* self, EAGLETextDraw_DrawTextToPixelMapProc in_proc)
{
	SLIM_ASSERT(in_proc);
	self->fBase.fDrawTextToPixelMapProc = in_proc;
}

#endif /* SLIM_CONFIG_USE_EAGLE */
