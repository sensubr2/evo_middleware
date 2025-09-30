/*
	wave_compo_window.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/wavepws.h>
#include <slim/nf/browser/brwfocus.h>

#ifndef	WAVE_COMPO_WINDOW_H
#define	WAVE_COMPO_WINDOW_H

#define	WAVE_WINDOWCOMPO_FLAG_NEEDRENOVATE		0x001
#define	WAVE_WINDOWCOMPO_FLAG_VIEWMODE_DESKTOP	0x002

typedef struct TWindowCompoContext_	TWindowCompoContext;
typedef struct TWindowCompoAuxData_ TWindowCompoAuxData;

struct TWindowCompoAuxData_ {
	TBrowser *fBrowser;
	TBrowserWindow *fBrowserWindow;
	TRect fFocusedPaneRect;
	slim_int fMagNumer;
	slim_int fMagDenom;
	slim_int fFlag;
	TFocusHandler *fHandler;
	TFocusHandler *fDefaultFocusHandler;
	TFocusHandler fScrollHandler;
	WindowCompo_FileControlBrowseProc fFileControlBrowseProc;
	slim_opaque fFileControlBrowseArg;
	WindowCompo_FileControlAbortProc fFileControlAbortProc;
	slim_opaque fFileControlAbortArg;
	WindowCompo_FileControlQueryDisplayNameProc fFileControlQueryDisplayNameProc;
	slim_opaque fFileControlQueryDisplayNameArg;

	WindowCompo_KeyProc fHandleKeyPressProc;
	WindowCompo_KeyProc fHandleKeyReleaseProc;
	slim_opaque fHandleKeyArg;

#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
	TUIEventHandler *fUIEventHandler;
#endif
	TWnd fRootPane;

	TWnd fNextWindow;
	TWnd fPrevWindow;

	slim_int fRefreshCount;
	slim_int fVirtualWidth;	/* Width of VirtualDesktop */
	slim_int fVirtualHeight;/* Height of VirtualDesktop */

	TWavePWSContext *fPWSContext;
	slim_int fControlCount;
	TWnd fFocusLayer;

	TWnd fFrameTop;
	TWnd fFrameBottom;
	TWnd fFrameRight;
	TWnd fFrameLeft;

	slim_opaque fAppData;
	void (*fDeleteAppDataProc)(slim_opaque in_data);
};

struct TWindowCompoContext_ {
	TWndClass fWindowCompoClass;
	TWndClassHandle fWindowCompoClassHandle;
};

#define TWindowCompo_LockAuxData(self, ctx)		((TWindowCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fWindowCompoClass)))
#define TWindowCompo_UnlockAuxData(self, ctx)	(TWnd_UnlockAuxData((self)))
#define TWindowCompo_LocateAuxData(self, ctx)	((TWindowCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fWindowCompoClass)))
#define TWindowCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))
#define TWindowCompo_ClassContext(self)	(TWindowCompoContext*)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_WINDOW)

#endif	/* WAVE_COMPO_WINDOW_H */
