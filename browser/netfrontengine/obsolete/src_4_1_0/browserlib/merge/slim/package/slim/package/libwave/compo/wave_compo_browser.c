/*
	wave_compo_browser.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/waveaws.h>

#ifdef SLIM_CONFIG_USE_PLATE
#error If you use PLATE, you mustn't compile this file.
#endif

typedef struct TBrowserCompoAuxData_	TBrowserCompoAuxData;
typedef struct TBrowserCompoContext_	TBrowserCompoContext;

/* variables */
struct TBrowserCompoAuxData_ {
	TWnd	fWindow;
	TWnd	fLastWindow;
	slim_int fLength;
	slim_int fActiveNth;
	TBrowser *fBrowser;
	slim_opaque fAppData;
	void (*fDeleteAppDataProc)(slim_opaque in_data);
};

struct TBrowserCompoContext_ {
	TWndClass fBrowserCompoClass;
	TWndClassHandle fBrowserCompoClassHandle;
};

/* functions */
#define TBrowserCompo_LockAuxData(self, ctx)		((TBrowserCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fBrowserCompoClass)))
#define TBrowserCompo_UnlockAuxData(self, ctx)	(TWnd_UnlockAuxData((self)))
#define TBrowserCompo_LocateAuxData(self, ctx)	((TBrowserCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fBrowserCompoClass)))
#define TBrowserCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))
#define	TBrowserCompo_ClassContext(self)	(TBrowserCompoContext*)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BROWSER)

/* function */
SLIM_PRIVATE slim_bool
TBrowserCompo_HandleInitialize(TWnd self, slim_opaque in_arg, TEvent *in_event)
{
	TBrowserCompoAuxData *auxdata;
	TBrowserCompoContext *ctx;

	ctx = TBrowserCompo_ClassContext(self);
	auxdata = TBrowserCompo_LocateAuxData(self, ctx);
	auxdata->fBrowser = slim_nil;
	auxdata->fLength = 0;
	auxdata->fWindow = slim_nil;
	auxdata->fLastWindow = slim_nil;
	auxdata->fActiveNth = -1;
	auxdata->fAppData = slim_nil;
	auxdata->fDeleteAppDataProc = slim_nil;
	TBrowserCompo_UnlocateAuxData(self, ctx);

	return slim_true;
}

SLIM_PRIVATE slim_bool
TBrowserCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TBrowserCompoAuxData *auxdata;
	TBrowserCompoContext *ctx;

	ctx = TBrowserCompo_ClassContext(self);
	auxdata = TBrowserCompo_LockAuxData(self, ctx);
	if (auxdata->fAppData && auxdata->fDeleteAppDataProc) {
		(*auxdata->fDeleteAppDataProc)(auxdata->fAppData);
		auxdata->fAppData = slim_nil;
	}
	TBrowserCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TBrowserCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	return slim_true;
}

SLIM_PRIVATE slim_bool
TBrowserCompo_HandleReshape(TWnd self, TRect *in_oldframe, TRect *in_newframe, TEvent *in_event)
{
	TBrowserCompoAuxData *auxdata;
	TBrowserCompoContext *ctx;
	TWnd wnd;

	ctx = TBrowserCompo_ClassContext(self);
	auxdata = TBrowserCompo_LocateAuxData(self, ctx);
	wnd = auxdata->fWindow;
	TBrowserCompo_UnlocateAuxData(self, ctx);

	while (wnd) {
		TWnd_Resize(wnd, in_newframe->fWidth, in_newframe->fHeight);
		wnd = TWindowCompo_NextWindow(wnd);
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TBrowserCompo_HandleGotFocus(TWnd self, TWnd in_lost, TEvent *in_event)
{
	TWnd active, pane, ctrl;

	if (self == in_event->fTarget){
		/* got focus browser compo */
		TBrowserCompo_Active(self, &active);
		if (active){
			pane = TWindowCompo_FocusedPane(active);
			if (pane){
				ctrl = TPaneCompo_FocusedControl(pane);
				if (ctrl){
					if (TAWSXXXCompo_WaveInputType(ctrl) == WAVE_AWS_PAGEINPUT_FILE){
						if (!TWnd_IsEnabled((TWnd)TWnd_UserData(ctrl))){
							TWnd_SetFocus(ctrl);
						}else{
							TWnd_SetFocus((TWnd)TWnd_UserData(ctrl));	/* set focus to file control's button. */
						}
					}else{
						TWnd_SetFocus(ctrl);
					}
				}else{
					TWnd_SetFocus(pane);
				}
			}
		}
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TBrowserCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TBrowserCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TBrowserCompo_HandleFinalize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TBrowserCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_RESHAPE, in_event, TBrowserCompo_HandleReshape);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_GOTFOCUS, in_event, TBrowserCompo_HandleGotFocus);
	default:
		{
			TBrowserCompoContext *ctx;
			ctx = TBrowserCompo_ClassContext(self);
			return WAVE_BASE_WBP(self, &ctx->fBrowserCompoClass, in_event);
		}
	}
}

/*		*/
/*	API	*/
/*		*/
TWndClass*
TWave_BrowserCompo_RegisterClass(TWave *in_wave)
{
	TBrowserCompoContext *ctx;

	ctx = slim_memory_zeroalloc(sizeof(TBrowserCompoContext));
	if (ctx){
		ctx->fBrowserCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fBrowserCompoClass, -1, sizeof(TBrowserCompoAuxData), TBrowserCompo_WndBehaviorProc);
		if (ctx->fBrowserCompoClassHandle != -1){
			TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_BROWSER, (slim_opaque)ctx);
			TWave_WndClass_SetClassName(in_wave, ctx->fBrowserCompoClassHandle, SLIM_T("BrowserCompo"));
			return &ctx->fBrowserCompoClass;
		}
		slim_memory_free(ctx);
	}
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_BROWSER, (slim_opaque)slim_nil);
	return slim_nil;
}

void
TWave_BrowserCompo_UnregisterClass(TWave *in_wave)
{
	TBrowserCompoContext *ctx;

	ctx = (TBrowserCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_BROWSER);
	if (ctx){
		slim_memory_free(ctx);
		TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_BROWSER, slim_nil);
	}
}

TWndClassHandle
TWave_BrowserCompo_ClassHandle(TWave *in_wave)
{
	TBrowserCompoContext *ctx;
	ctx = (TBrowserCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_BROWSER);

	SLIM_ASSERT(ctx);

	return ctx->fBrowserCompoClassHandle;
}

TWnd
TWave_BrowserCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds, TBrowser *in_browser)
{
	TBrowserCompoAuxData *auxdata;
	TBrowserCompoContext *ctx;
	slim_int flag;
	TWnd wnd;

	SLIM_ASSERT(in_parent != slim_nil);

	ctx = (TBrowserCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_BROWSER);
	
	flag = WAVE_WNDFLAG_CLIPSIBLINGS | WAVE_WNDFLAG_CLIPCHILDREN;
	if (TWnd_DesktopWnd(in_parent) != in_parent){
		flag |= WAVE_WNDFLAG_CHILD;
	}

	wnd = TWave_Wnd_New(in_wave, in_parent, &ctx->fBrowserCompoClass, slim_nil, 0, flag, in_bounds, slim_nil);

	if (wnd){
		auxdata = TBrowserCompo_LocateAuxData(wnd, ctx);
		auxdata->fBrowser = in_browser;
		TBrowserCompo_UnlocateAuxData(wnd, ctx);
	}

	return wnd;
}

TBrowser *
TBrowserCompo_Browser(TWnd self)
{
	TBrowserCompoAuxData *auxdata;
	TBrowserCompoContext *ctx;
	TBrowser *browser;
	
	ctx = TBrowserCompo_ClassContext(self);
	auxdata = TBrowserCompo_LocateAuxData(self, ctx);
	browser = auxdata->fBrowser;
	TBrowserCompo_UnlocateAuxData(self, ctx);
	return browser;
}

slim_int 
TBrowserCompo_Length(TWnd self)
{
	TBrowserCompoAuxData *auxdata;
	TBrowserCompoContext *ctx;
	slim_int len;
	
	ctx = TBrowserCompo_ClassContext(self);
	auxdata = TBrowserCompo_LocateAuxData(self, ctx);
	len = auxdata->fLength;
	TBrowserCompo_UnlocateAuxData(self, ctx);
	return len;
}


/*
	Returns the pix of n-th item.
	The first is 0-th.
	If in_n < 0 then return the pix of (-n - 1)-th item from the tail.
		List: A  B  C  D  E
		 n    0  1  2  3  4
		     -5 -4 -3 -2 -1
*/
TWnd 
TBrowserCompo_Nth(TWnd self, slim_int in_n)
{
	TBrowserCompoAuxData *auxdata;
	TBrowserCompoContext *ctx;
	slim_int len;
	TWnd wnd, last;
	
	ctx = TBrowserCompo_ClassContext(self);
	auxdata = TBrowserCompo_LocateAuxData(self, ctx);
	len = auxdata->fLength;
	wnd = auxdata->fWindow;
	last = auxdata->fLastWindow;
	TBrowserCompo_UnlocateAuxData(self, ctx);

	if (in_n >= 0){
		if (in_n >= len)
			return slim_nil;
		if (in_n <= len / 2){
			while (in_n-- > 0)
				wnd = TWindowCompo_NextWindow(wnd);
		}else{
			wnd = last;
			in_n = len - in_n - 1;
			while (in_n-- > 0)
				wnd = TWindowCompo_PrevWindow(wnd);
		}
	}else{
		in_n = -in_n;
		if (in_n > len)
			return slim_nil;
		if (in_n <= len / 2){
			wnd = last;
			while (in_n-- > 0)
				wnd = TWindowCompo_PrevWindow(wnd);
		}else{
			in_n = len - in_n - 1;
			while (in_n-- > 0)
				wnd = TWindowCompo_NextWindow(wnd);
		}
	}
	return wnd;
}

/*
	in_nth:
	== -1    : append
	== 0 - n  : insert before n

	in_inherit:
	== slim_nil : no inherit setting. use browser pref setting.
	!= slim_nil : inherit in_inherit's window setting.

	in_is_viewer:
	== slim_false : create new window as TBrowserWindow
	!= slim_false : create new window as TViewerWindow
	
	in_activate:
	== slim_false : not activate TBrowserCompo
	!= slim_false : activate TBrowserCompo
*/
TWnd
TBrowserCompo_NewWindowNthX(TWnd self, slim_int in_nth, TWnd in_inherit, slim_bool in_is_viewer, slim_bool in_activate)
{
	TBrowserCompoAuxData *auxdata;
	TBrowserCompoContext *ctx;
	TBrowserWindow *inherit, *bw;
	TBrowser *browser;
	slim_int len;
	TWave *wave;
	TRect r;
	TWnd wnd, root_pane, chain, pane;

	SLIM_ASSERT(in_inherit == slim_nil || TWnd_IsInstanceOf(in_inherit, TWave_WindowCompo_ClassHandle(TWnd_Wave(self))));

	ctx = TBrowserCompo_ClassContext(self);
	auxdata = TBrowserCompo_LocateAuxData(self, ctx);
	browser = auxdata->fBrowser;
	len = auxdata->fLength;
	TBrowserCompo_UnlocateAuxData(self, ctx);

	if (in_nth < -1 || in_nth >= len) {
		return slim_nil;
	}

	wave = TWnd_Wave(self);
	TWnd_ContentRect(self, &r);
	wnd = TWave_WindowCompo_NewWithInherit(wave, self, &r, browser, in_inherit);
	if (!wnd) {
		return slim_nil;
	}

	TWindowCompo_SetBrowser(wnd, browser);

	TRect_Offset0(&r);
	root_pane = TWave_PaneCompo_New(wave, wnd, &r);
	if (!root_pane) {
		goto error_exit_pane;
	}
	TPaneCompo_SetWindowCompo(root_pane, wnd);
	TWindowCompo_SetPaneFocus(wnd, root_pane);
	/* Initialize VirtualGeometry Size */
	TPaneCompo_SetVirtualGeometry(root_pane, r.fWidth, r.fHeight);

	if (in_is_viewer) {
		bw = (TBrowserWindow *)TBrowser_NewViewerWindow(browser, (TAWSWindow)wnd, (TAWSSplitter)wnd, (TAWSPane)root_pane);
	} else {
		if (in_inherit) {
			inherit = TWindowCompo_BrowserWindow(in_inherit);
		} else {
			inherit = slim_nil;
		}
		bw = TBrowser_WindowNewWithInherit(browser, (TAWSWindow)wnd, (TAWSSplitter)wnd, (TAWSPane)root_pane, inherit);
	}
	if (bw == slim_nil) {
		goto error_exit_window;
	}
	TWindowCompo_SetBrowserWindow(wnd, bw);

	TBrowser_PaneResize(browser, TPaneCompo_BrowserPane(root_pane));
	
	if (in_nth == -1) {
		in_nth = len;
		auxdata = TBrowserCompo_LocateAuxData(self, ctx);
		/* chain last */
		TWindowCompo_SetPrevWindow(wnd, auxdata->fLastWindow);
		if (auxdata->fLastWindow){
			TWindowCompo_SetNextWindow(auxdata->fLastWindow, wnd);
		}
		auxdata->fLastWindow = wnd;
		if (!auxdata->fWindow){
			auxdata->fWindow = wnd;
		}
		auxdata->fLength++;
		TBrowserCompo_UnlocateAuxData(self, ctx);
	} else {
		chain = TBrowserCompo_Nth(self, in_nth);
		if (chain){
			/* chain before nth */
			TWindowCompo_SetNextWindow(wnd, chain);
			TWindowCompo_SetPrevWindow(wnd, TWindowCompo_PrevWindow(chain));
			TWindowCompo_SetPrevWindow(chain, wnd);
			auxdata = TBrowserCompo_LocateAuxData(self, ctx);
			if (auxdata->fWindow == chain) {
				auxdata->fWindow = wnd;
			}
			auxdata->fLength++;
			TBrowserCompo_UnlocateAuxData(self, ctx);
		}
	}

	if (in_activate) {
		TWnd_Show(self);
	} else {
		TWnd_ShowNoActivate(self);
	}
	TWnd_Show(root_pane);
	TBrowserCompo_ActivateNth(self, in_nth);

	pane = TWindowCompo_FocusedPane(wnd);
	if (TWnd_IsShowing(pane)) {
		TWnd_SetFocus(pane);
	}
	return wnd;
error_exit_window:
	TWnd_Delete(root_pane);
error_exit_pane:
	TWnd_Delete(wnd);
	return slim_nil;
}

slim_int
TBrowserCompo_WindowPos(TWnd self, TWnd in_wnd)
{
	TBrowserCompoAuxData *auxdata;
	TBrowserCompoContext *ctx;
	slim_int index;
	TWnd wnd;

	ctx = TBrowserCompo_ClassContext(self);
	auxdata = TBrowserCompo_LocateAuxData(self, ctx);
	wnd = auxdata->fWindow;
	index = 0;
	while (wnd && wnd != in_wnd){
		wnd = TWindowCompo_NextWindow(wnd);
		index++;
	}
	TBrowserCompo_UnlocateAuxData(self, ctx);
	if (wnd){
		return index;
	}
	return -1;
}

slim_bool
TBrowserCompo_WindowDelete(TWnd self, TWnd in_wnd)
{
	TBrowserCompoAuxData *auxdata;
	TBrowserCompoContext *ctx;
	slim_int active, n, len;
	TWnd wnd;

	n = TBrowserCompo_WindowPos(self, in_wnd);
	if (n == -1){
		return slim_false;
	}

	ctx = TBrowserCompo_ClassContext(self);
	auxdata = TBrowserCompo_LocateAuxData(self, ctx);
	len = auxdata->fLength;
	active = auxdata->fActiveNth;
	TBrowserCompo_UnlocateAuxData(self, ctx);
	
	auxdata = TBrowserCompo_LocateAuxData(self, ctx);
	auxdata->fLength--;
	if (auxdata->fWindow == in_wnd){
		auxdata->fWindow = TWindowCompo_NextWindow(in_wnd);
		if (auxdata->fWindow){
			TWindowCompo_SetPrevWindow(auxdata->fWindow, slim_nil);
		}
	}else{
		wnd = TWindowCompo_NextWindow(in_wnd);
		if (wnd){
			TWindowCompo_SetPrevWindow(wnd, TWindowCompo_PrevWindow(in_wnd));
		}
	}
	if (auxdata->fLastWindow == in_wnd){
		auxdata->fLastWindow = TWindowCompo_PrevWindow(in_wnd);
		if (auxdata->fLastWindow){
			TWindowCompo_SetNextWindow(auxdata->fLastWindow, slim_nil);
		}
	}else{
		wnd = TWindowCompo_PrevWindow(in_wnd);
		if (wnd){
			TWindowCompo_SetNextWindow(wnd, TWindowCompo_NextWindow(in_wnd));
		}
	}
	TBrowserCompo_UnlocateAuxData(self, ctx);

	if (active == n){
		if (active == len - 1){
			TBrowserCompo_ActivateNth(self, n - 1);
		}else{
			TBrowserCompo_ActivateNth(self, n);
		}
	}else if (n < active){
		auxdata = TBrowserCompo_LocateAuxData(self, ctx);
		auxdata->fActiveNth = active - 1;
		TBrowserCompo_UnlocateAuxData(self, ctx);
	}


	TWindowCompo_Delete(in_wnd);

	return slim_true;
}

slim_bool
TBrowserCompo_DeleteNth(TWnd self, slim_int in_nth)
{
	TWnd wnd;

	if (in_nth < 0 || in_nth >= TBrowserCompo_Length(self)){
		return slim_false;
	}

	wnd = TBrowserCompo_Nth(self, in_nth);
	if (!wnd){
		return slim_false;
	}
	return TBrowserCompo_WindowDelete(self, wnd);
}

slim_bool
TBrowserCompo_ActivateNth(TWnd self, slim_int in_nth)
{
	TBrowserCompoAuxData *auxdata;
	TBrowserCompoContext *ctx;
	slim_int active;
	TWnd wnd;

	if (in_nth < 0 || in_nth >= TBrowserCompo_Length(self)){
		return slim_false;
	}

	ctx = TBrowserCompo_ClassContext(self);
	wnd = TBrowserCompo_Nth(self, in_nth);
	if (!wnd){
		return slim_false;
	}

	auxdata = TBrowserCompo_LocateAuxData(self, ctx);
	active = auxdata->fActiveNth;
	auxdata->fActiveNth = in_nth;
	TBrowserCompo_UnlocateAuxData(self, ctx);
	TWnd_Show(wnd);

	if (active >= 0 && active != in_nth){
		wnd = TBrowserCompo_Nth(self, active);
		if (wnd){
			TWnd_Hide(wnd);
		}
	}

	return slim_true;
}

slim_int
TBrowserCompo_Active(TWnd self, TWnd *out_active)
{
	TBrowserCompoAuxData *auxdata;
	TBrowserCompoContext *ctx;
	slim_int n;
	TWnd wnd;

	ctx = TBrowserCompo_ClassContext(self);
	auxdata = TBrowserCompo_LocateAuxData(self, ctx);
	n = auxdata->fActiveNth;
	TBrowserCompo_UnlocateAuxData(self, ctx);
	
	if (n == -1){
		wnd = slim_nil;
	}else{
		wnd = TBrowserCompo_Nth(self, n);
	}
	if (out_active){
		*out_active = wnd;
	}
	return n;
}

void
TBrowserCompo_Delete(TWnd self)
{
	TBrowserCompoAuxData *auxdata;
	TBrowserCompoContext *ctx;
	TWnd wnd, next;

	ctx = TBrowserCompo_ClassContext(self);
	auxdata = TBrowserCompo_LocateAuxData(self, ctx);
	wnd = auxdata->fWindow;
	auxdata->fWindow = slim_nil;
	auxdata->fLastWindow = slim_nil;
	auxdata->fActiveNth = -1;
	auxdata->fLength = 0;
	TBrowserCompo_UnlocateAuxData(self, ctx);

	while (wnd){
		next = TWindowCompo_NextWindow(wnd);
		TWindowCompo_Delete(wnd);
		wnd = next;
	}
	TWnd_Delete(self);
}

slim_opaque
TBrowserCompo_AppData(TWnd self)
{
	TBrowserCompoContext *ctx;
	slim_opaque data;

	ctx = TBrowserCompo_ClassContext(self);
	data = TBrowserCompo_LocateAuxData(self, ctx)->fAppData;
	TBrowserCompo_UnlocateAuxData(self, ctx);

	return data;
}

void
TBrowserCompo_SetAppData(TWnd self, slim_opaque in_data, void (*in_delete_proc)(slim_opaque in_data))
{
	TBrowserCompoContext *ctx;
	TBrowserCompoAuxData *auxdata;

	ctx = TBrowserCompo_ClassContext(self);
	auxdata = TBrowserCompo_LocateAuxData(self, ctx);
	auxdata->fAppData = in_data;
	auxdata->fDeleteAppDataProc = in_delete_proc;
	TBrowserCompo_UnlocateAuxData(self, ctx);
}
