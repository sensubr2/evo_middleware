/*
	focushdl.h
	Copyright(c) 2004-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef SUP_FOCUSHDL_H
#define SUP_FOCUSHDL_H

SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_NF_BRFOCUS_TYPE_SUP = SLIM_NF_BRFOCUS_TYPE_CUSTOM
};

typedef void (*TSupFocusHandler_GetPaneRectProc)(TAWSPane in_pane, 
												 TRect *out_rect);

struct TSupFocusHandler_ {
	TFocusHandler fBase;
	TSupFocusHandler_GetPaneRectProc fGetPaneRectProc;
	/* TODO: Try to cache */
};
typedef struct TSupFocusHandler_ TSupFocusHandler;

void TSupFocusHandler_Initialize(TSupFocusHandler *self, TBrowser *in_browser);
void TSupFocusHandler_Finalize(TSupFocusHandler *self);
/* Use Sup Handler */
slim_bool TSupFocusHandler_SearchNext_4WayGuaidance(TFocusHandler *in_self, TBrowserWindow *in_window, slim_int in_dir);

/* API */
#define TSupFocusHandler_SetHandlerFlag(self, in_flag) \
	TFocusHandler_SetHandlerFlag(&(self)->fBase, (in_flag))
#define TSupFocusHandler_HandlerFlag(self) \
	TFocusHandler_HandlerFlag(&(self)->fBase)
#define TSupFocusHandler_SetUseAltList(self, in_alt) \
	TFocusHandler_SetUseAltList(&(self)->fBase, (in_alt))
#define TSupFocusHandler_UseAltList(self) \
	TFocusHandler_UseAltList(&(self)->fBase)
#define TSupFocusHandler_SetCyclic(self, in_cyclic) \
	TFocusHandler_SetCyclic(&(self)->fBase, (in_cyclic))
#define TSupFocusHandler_Cyclic(self) \
	TFocusHandler_Cyclic(&(self)->fBase)
#define TSupFocusHandler_SetAutoClear(self, in_clear) \
	TFocusHandler_SetAutoClear(&(self)->fBase, (in_clear))
#define TSupFocusHandler_AutoClear(self) \
	TFocusHandler_AutoClear(&(self)->fBase)
#define TSupFocusHandler_SetEnterControl(self, in_clear) \
	TFocusHandler_SetEnterControl(&(self)->fBase, (in_clear))
#define TSupFocusHandler_EnterControl(self) \
	TFocusHandler_EnterControl(&(self)->fBase)
#define TSupFocusHandler_SetNoHScroll(self, in_noh) \
	TFocusHandler_SetNoHScroll(&(self)->fBase, (in_noh))
#define TSupFocusHandler_NoHScroll(self) \
	TFocusHandler_NoHScroll(&(self)->fBase)


#define TSupFocusHandler_SetXBasicScrollAmount(self, in_value, in_unit)	\
	TFocusHandler_SetXBasicScrollAmount(&(self)->fBase, (in_value), (in_unit))
#define TSupFocusHandler_SetYBasicScrollAmount(self, in_value, in_unit) \
	TFocusHandler_SetYBasicScrollAmount(&(self)->fBase, (in_value), (in_unit))

#define TSupFocusHandler_SetGetPaneProc(self, proc) \
	((self)->fGetPaneRectProc = (proc))

#define TBrowser_Sup_WindowMoveFocus(browser, bw, hdl, dir) \
	TBrowser_WindowMoveFocus((browser), (bw), &(hdl)->fBase, (dir), slim_nil)

SLIM_END_C_LINKAGE
#endif
