/*
	wave_compo_splitter.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/waveaws.h>

#ifdef SLIM_CONFIG_USE_PLATE
#error If you use PLATE, you mustn't compile this file.
#endif

typedef struct TSplitterCompoContext_ TSplitterCompoContext;

struct TSplitterCompoContext_ {
	TWndClass fSplitterCompoClass;
	TWndClassHandle fSplitterCompoClassHandle;
};

#define	TSplitterCompo_ClassContext(self)	(TSplitterCompoContext*)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_SPLITTER)

SLIM_PRIVATE slim_bool
TSplitterCompo_HandleInitialize(TWnd self, slim_opaque in_arg, TEvent *in_event)
{
	return slim_true;
}

SLIM_PRIVATE slim_bool
TSplitterCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	return slim_true;
}


SLIM_PRIVATE slim_bool
TSplitterCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TSplitterCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TSplitterCompo_HandleFinalize);
	default:
		{
			TSplitterCompoContext *ctx;
			ctx = TSplitterCompo_ClassContext(self);
			return WAVE_BASE_WBP(self, &ctx->fSplitterCompoClass, in_event);
		}
	}
}

TWndClass *
TWave_SplitterCompo_RegisterClass(TWave *in_wave)
{
	TSplitterCompoContext *ctx;
	SLIM_ENTER(TWave_splitterCompo_RegisterClass);

	ctx = slim_memory_zeroalloc(sizeof(TSplitterCompoContext));
	if (ctx){
		ctx->fSplitterCompoClass.fClassStyle = slim_nil;
		ctx->fSplitterCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fSplitterCompoClass, -1, 0,
																 TSplitterCompo_WndBehaviorProc);
		if (ctx->fSplitterCompoClassHandle != -1){
			TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_SPLITTER, (slim_opaque)ctx);
			TWave_WndClass_SetClassName(in_wave, ctx->fSplitterCompoClassHandle, SLIM_T("splitter"));
			return &ctx->fSplitterCompoClass;
		}
		slim_memory_free(ctx);
	}
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_SPLITTER, (slim_opaque)slim_nil);
	return slim_nil;
}

void
TWave_SplitterCompo_UnregisterClass(TWave *in_wave)
{
	TSplitterCompoContext *ctx;
	ctx = (TSplitterCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_SPLITTER);
	if (ctx){
		slim_memory_free(ctx);
		TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_SPLITTER, slim_nil);
	}
}

TWndClassHandle
TWave_SplitterCompo_ClassHandle(TWave *in_wave)
{
	TSplitterCompoContext *ctx;
	ctx = (TSplitterCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_SPLITTER);

	SLIM_ASSERT(ctx);

	return ctx->fSplitterCompoClassHandle;
}


TWnd
TWave_SplitterCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds)
{
	TSplitterCompoContext *ctx;
	TWnd splitter;

	ctx = (TSplitterCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_SPLITTER);
	if (in_parent == TWnd_DesktopWnd(in_parent))
		splitter = TWave_Wnd_New(in_wave, in_parent, &ctx->fSplitterCompoClass, slim_nil, 0,
			WAVE_WNDFLAG_CLIPSIBLINGS | WAVE_WNDFLAG_CLIPCHILDREN | WAVE_WNDFLAG_VISIBLE, in_bounds, slim_nil);
	else
		splitter = TWave_Wnd_New(in_wave, in_parent, &ctx->fSplitterCompoClass, slim_nil, 0, WAVE_WNDFLAG_CHILD |
			WAVE_WNDFLAG_CLIPSIBLINGS | WAVE_WNDFLAG_CLIPCHILDREN , in_bounds, slim_nil);
	if (!splitter)
		return slim_nil;
	return splitter;
}
