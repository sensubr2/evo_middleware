/*
	wave.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef SLIM_WAVE_H
#define SLIM_WAVE_H

#ifndef SLIM_BASE_H
#include <slim/basis/base.h>
#endif
#ifndef SLIM_MEMORY_H
#include <slim/basis/memory.h>
#endif
#ifndef SLIM_COLL_H
#include <slim/basis/coll.h>
#endif
#ifndef SLIM_GUIBASE_H
#include <slim/basis/guibase.h>
#endif
#ifndef SLIM_CODEC_H
#include <slim/codec/codec.h>
#endif

SLIM_BEGIN_C_LINKAGE

#if defined(WAVE_CONFIG_USE_RTL) && !defined(SLIM_CONFIG_USE_BIDI)
#error SLIM_CONFIG_USE_BIDI must be defined to enable WAVE_CONFIG_USE_RTL.
#endif

struct TWave_;
typedef slim_opaque TWaveContext;

#ifdef SLIM_CONFIG_DEBUG
struct TWave_ *GetWave(void);
TWaveContext GetWaveContext(void);
#endif

/*                    */
/* object identifiers */
/*                    */

typedef slim_object TWnd;

/*       */
/* event */
/*       */

#define WAVE_MOUSEMOVE_DEFAULT_RATE 20	/* millseconds */

/* event structure */
struct TEvent_ {
	slim_int fID;	/* type */
	TWnd fTarget;
	slim_int fX;
	slim_int fY;
	slim_int fKeyCode;
	slim_int fKeyChar;
	slim_int fModifiers;
	slim_opaque fArg;
};
typedef struct TEvent_ TEvent;

/* window timer  procedure function type */
typedef void (*WndTimerProc)(TWnd in_wnd, slim_opaque in_arg);

struct TWndTimer_ {
	TWnd fWnd;
	slim_int fHz; /* cycle */
	WndTimerProc fTimerProc;
	slim_opaque fArg;
	slim_bool fDefunct;
	slim_int fStart;
};
typedef struct TWndTimer_ TWndTimer;

typedef TListVisit	TWndTimerVisit;


/* event command procedure function type */
typedef void (*EventCommandProc)(struct TWave_ *in_wave, TEvent *in_event, slim_opaque in_arg);
struct EventCommandProcList_ {
	struct EventCommandProcList_ *fNext;
	EventCommandProc fEventCommandProc;
	slim_opaque	fArg;
};
typedef struct EventCommandProcList_ EventCommandProcList;

/* event API prototype */
void TWave_Event_Initialize(struct TWave_ *in_wave);
void TWave_Event_Finalize(struct TWave_ *in_wave);
void TWave_Event_Suspend(struct TWave_ *in_wave);
#define TWave_Event_IsSuspending(in_wave) ((in_wave)->fSuspending)
void TWave_Event_Resume(struct TWave_ *in_wave);
slim_int TWave_Event_CanSleepTimer(struct TWave_ *in_wave, slim_int in_timeout);
slim_bool TWave_Event_GetNextEvent(struct TWave_ *in_wave, TEvent *out_event, slim_int in_timeout);
void TWave_Event_DeliverEvent(struct TWave_ *in_wave, TEvent *in_event);
slim_bool TWave_Event_PeekNextEvent(struct TWave_ *in_wave, TEvent *out_event);
slim_int TWave_Event_ProcessEvent(struct TWave_ *in_wave, TEvent *inout_event);
slim_bool TWave_Event_AppendEvent(struct TWave_ *in_wave, TEvent *in_event);
void TWave_Event_SetMouseMoveRate(struct TWave_ *in_wave, slim_int in_rate);
void TWave_Event_SetForcePeriodicMouseMove(struct TWave_ *in_wave, slim_bool in_set);
void TWave_Event_SetMainMouseButton(struct TWave_ *in_wave, slim_int in_button);
slim_bool TWave_Event_AddEventCommandProc(struct TWave_ *in_wave, EventCommandProc in_proc, slim_opaque in_arg);
slim_opaque TWave_Event_RemoveEventCommandProc(struct TWave_ *in_wave, EventCommandProc in_proc);
void TWave_Event_GetMousePos(struct TWave_ *in_wave, slim_int *out_x, slim_int *out_y);
slim_bool TWave_Event_FlushPaintEventX(struct TWave_ *in_wave, slim_bool in_force);
#define TWave_Event_FlushPaintEvent(wave)	TWave_Event_FlushPaintEventX((wave), slim_false)
#define TWave_Event_PurgePaintEvent(wave)	TWave_Event_FlushPaintEventX((wave), slim_true)
slim_bool TWave_Event_SetTimer(struct TWave_ *in_wave, TWnd in_wnd, slim_int in_hz, WndTimerProc in_proc, slim_opaque in_arg);
slim_opaque TWave_Event_KillTimer(struct TWave_ *in_wave, TWnd in_wnd, WndTimerProc in_proc);
#define TWave_Event_IsMainMouseButton(w,x) ((x)->fArg == (slim_opaque)(w)->fMainMouseButton)
#define TWave_EventFilterProc(in_wave) (in_wave)->fEventFilterProc
#define TWave_SetEventFilterProc(in_wave, proc) (in_wave)->fEventFilterProc = (proc)
#define TWave_SetModalProgressProc(in_wave, proc, arg)	((in_wave)->fModalProgressProc = (proc), (in_wave)->fModalProgressArg = (arg))
#define TWave_ModalProgressProc(in_wave)	(in_wave)->fModalProgressProc


/*                     */
/* event handler macro */
/*                     */

#define WAVE_CLASS_WBP(self, event)	(*TWnd_ClassBehaviorProc((self)))((self), (event))
#define	WAVE_OVERRIDED_WBP(wave, wndclass, self, event) (*(TWave_WndClass_OverridedClass((wave), (wndclass))->fBehaviorProc))((self), (event))
#define WAVE_BASE_WBP(self, cp, event)	(*TWnd_BaseBehaviorProc((self), (cp)))((self), (event))

#define WAVE_HANDLE_EVENT(self, id, event, proc) \
	case id: return SLIM_PASTE(HANDLE_, id)((self), (event), (proc))

/* slim_bool xxx_HandleInitialize(TWnd self, slim_opaque in_auxarg, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_INITIALIZE(self, event, proc) \
	(proc)((self), (event)->fArg, (event))
/* slim_bool xxx_HandleFinalize(TWnd self, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_FINALIZE(self, event, proc) \
	(proc)((self), (event))
/* slim_bool xxx_HandleCalcContentRect(TWnd self, TRect *in_frame, TRect *out_content, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_CALCCONTENTRECT(self, event, proc) \
	(proc)((self), &(((TRect *)((event)->fArg))[0]), &(((TRect *)((event)->fArg))[1]), (event))
/* slim_bool xxx_HandleActivate(TWnd self, TWnd in_wnd, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_ACTIVATE(self, event, proc) \
	(proc)((self), (TWnd)((event)->fArg), (event))
/* slim_bool xxx_HandleDeactivate(TWnd self, TWnd in_wnd, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_DEACTIVATE(self, event, proc) \
	(proc)((self), (TWnd)((event)->fArg), (event))
/* slim_bool xxx_HandleFrameActivate(TWnd self, TWnd in_wnd, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_FRAMEACTIVATE(self, event, proc) \
	(proc)((self), (TWnd)((event)->fArg), (event))
/* slim_bool xxx_HandleFrameDeactivate(TWnd self, TWnd in_wnd, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_FRAMEDEACTIVATE(self, event, proc) \
	(proc)((self), (TWnd)((event)->fArg), (event))
/* slim_bool xxx_HandlePaint(TWnd self, TGraphics in_g, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_PAINT(self, event, proc) \
	(proc)((self), (TGraphics *)((event)->fArg), (event))
/* slim_bool xxx_HandleFramePaint(TWnd self, TGraphics in_g, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_FRAMEPAINT(self, event, proc) \
	(proc)((self), (TGraphics *)((event)->fArg), (event))
/* slim_bool xxx_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_KEYPRESS(self, event, proc) \
	(proc)((self), (event)->fKeyCode, (event)->fKeyChar, (event)->fModifiers, (event))
/* slim_bool xxx_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_KEYRELEASE(self, event, proc) \
	(proc)((self), (event)->fKeyCode, (event)->fKeyChar, (event)->fModifiers, (event))
/* slim_bool xxx_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_MOUSEDOWN(self, event, proc) \
	(proc)((self), (event)->fX, (event)->fY, (event))
/* slim_bool xxx_HandleFrameMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_FRAMEMOUSEDOWN(self, event, proc) \
	(proc)((self), (event)->fX, (event)->fY, (event))
/* slim_bool xxx_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_MOUSEUP(self, event, proc) \
	(proc)((self), (event)->fX, (event)->fY, (event))
/* slim_bool xxx_HandleFrameMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_FRAMEMOUSEUP(self, event, proc) \
	(proc)((self), (event)->fX, (event)->fY, (event))
/* slim_bool xxx_HandleMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_MOUSEMOVE(self, event, proc) \
	(proc)((self), (event)->fX, (event)->fY, (event))
/* slim_bool xxx_HandleFrameMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_FRAMEMOUSEMOVE(self, event, proc) \
	(proc)((self), (event)->fX, (event)->fY, (event))
/* slim_bool xxx_HandleMouseWheel(TWnd self, slim_int in_x, slim_int in_y, slim_int in_delta, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_MOUSEWHEEL(self, event, proc) \
	(proc)((self), (event)->fX, (event)->fY, (event)->fKeyCode, (event))
/* slim_bool xxx_HandleFrameMouseWheel(TWnd self, slim_int in_x, slim_int in_y, slim_int in_delta, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_FRAMEMOUSEWHEEL(self, event, proc) \
	(proc)((self), (event)->fX, (event)->fY, (event)->fKeyCode, (event))
/* slim_bool xxx_HandleMouseEnter(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_MOUSEENTER(self, event, proc) \
	(proc)((self), (event)->fX, (event)->fY, (event))
/* slim_bool xxx_HandleMouseExit(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_MOUSEEXIT(self, event, proc) \
	(proc)((self), (event)->fX, (event)->fY, (event))
/* slim_bool xxx_HandleBeginDialog(TWnd self, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_BEGINDIALOG(self, event, proc) \
	(proc)((self), (event))
/* slim_bool xxx_HandleEndDialog(TWnd self, slim_opaque in_result, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_ENDDIALOG(self, event, proc) \
	(proc)((self), (event)->fArg, (event))
/* slim_bool xxx_HandleAction(TWnd self, slim_int in_action, slim_int in_compotype, slim_opaque in_arg,TEvent *in_event) */
#define HANDLE_SLIM_EVENT_ACTION(self, event, proc) \
	(proc)((self), (event)->fKeyCode, (event)->fKeyChar, (event)->fArg, (event))
/* slim_bool xxx_HandleGotFocus(TWnd self, TWnd in_lost, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_GOTFOCUS(self, event, proc) \
	(proc)((self), (TWnd)((event)->fArg), (event))
/* slim_bool xxx_HandleLostFocus(TWnd self, TWnd in_got, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_LOSTFOCUS(self, event, proc) \
	(proc)((self), (TWnd)((event)->fArg), (event))

/* slim_bool xxx_HandleCalcScrollRects(TWnd self, TRect out_rects[], TRect *inout_contents, slim_int *out_result, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_CALCSCROLLRECTS(self, event, proc) \
	(proc)((self), (event)->fKeyCode, (TRect *)(event)->fArg, (TRect *)(event)->fKeyChar, (slim_int *)(event)->fModifiers, (event))
/* slim_bool xxx_HandleScrollPaint(TWnd self, TGraphics *in_g, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_SCROLLPAINT(self, event, proc) \
	(proc)((self), (TGraphics *)((event)->fArg), (event))
/* slim_bool xxx_HandleScrollLineUp(TWnd self, slim_bool in_horizontal, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_SCROLLLINEUP(self, event, proc) \
	(proc)((self), (slim_bool)((event)->fKeyCode), (event))
/* slim_bool xxx_HandleScrollLineDown(TWnd self, slim_bool in_horizontal, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_SCROLLLINEDOWN(self, event, proc) \
	(proc)((self), (slim_bool)((event)->fKeyCode), (event))
/* slim_bool xxx_HandleScrollPageUp(TWnd self, slim_bool in_horizontal, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_SCROLLPAGEUP(self, event, proc) \
	(proc)((self), (slim_bool)((event)->fKeyCode), (event))
/* slim_bool xxx_HandleScrollPageDown(TWnd self, slim_bool in_horizontal, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_SCROLLPAGEDOWN(self, event, proc) \
	(proc)((self), (slim_bool)((event)->fKeyCode), (event))
/* slim_bool xxx_HandleScrollAbsolute(TWnd self, slim_bool in_horizontal, slim_int in_pos, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_SCROLLABSOLUTE(self, event, proc) \
	(proc)((self), (slim_bool)((event)->fKeyCode), (slim_int)((event)->fArg), (event))
/* slim_bool xxx_HandleShow(TWnd self, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_SHOW(self, event, proc) \
	(proc)((self), (event))
/* slim_bool xxx_HandleHide(TWnd self, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_HIDE(self, event, proc) \
	(proc)((self), (event))
/* slim_bool xxx_HandleEnable(TWnd self, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_ENABLE(self, event, proc) \
	(proc)((self), (event))
/* slim_bool xxx_HandleDisable(TWnd self, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_DISABLE(self, event, proc) \
	(proc)((self), (event))
/* slim_bool xxx_HandleReshape(TWnd self, TRect *in_oldbound, TRect *in_newbound, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_RESHAPE(self, event, proc) \
	(proc)((self), &(((TRect *)((event)->fArg))[0]), &(((TRect *)((event)->fArg))[1]), (event))
/* slim_bool xxx_HandleSkinChanged(TWnd self, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_SKIN_CHANGED(self, event, proc) \
	(proc)((self), (event))
/* slim_bool xxx_HandleUpdateGuidance(TWnd self, TEvent *in_event) */
#define HANDLE_SLIM_EVENT_UPDATEGUIDANCE(self, event, proc) \
	(proc)((self), (event))

/*              */
/* window class */
/*              */

#ifndef WAVE_CONFIG_MAX_WNDCLASS
#define WAVE_CONFIG_MAX_WNDCLASS	48
#endif

/* window behavior procedure function type */
typedef slim_bool (*WndBehaviorProc)(TWnd in_wnd, TEvent *in_event);

/* window class structure */
typedef slim_int TWndClassHandle;
struct TWndClass_ {
	TWndClassHandle fMyClass;
	TWndClassHandle fBaseClass;
	slim_opaque fClassStyle;
	slim_opaque fClassMode;
	slim_int fAuxDataSize; /* total byte size from the base bottom class */
	WndBehaviorProc fBehaviorProc;
};
typedef struct TWndClass_ TWndClass;
typedef struct TWndClassHeader_ {
	slim_int fOverridedClass;
	TFixedString fClassName;
	TWndClass *fWindowClass;
} TWndClassHeader;

/* window class API prototype */
slim_bool TWave_WndClass_Initialize(struct TWave_ *in_wave);
void TWave_WndClass_Finalize(struct TWave_ *in_wave);
slim_bool TWave_WndClass_DumpDebugInfo(TWaveContext in_wave, slim_int in_type, slim_bool (*dump)(slim_int in_type, slim_opaque in_self, slim_opaque in_parent, slim_int in_size, slim_byte *in_data));
TWndClassHandle TWave_WndClass_Register(struct TWave_ *in_wave, TWndClass *out_class, TWndClassHandle in_base, slim_int in_auxsize, WndBehaviorProc in_proc);
TWndClassHandle TWave_WndClass_RegisterOverride(struct TWave_ *in_wave, TWndClass *out_class, TWndClassHandle in_base, WndBehaviorProc in_proc);
TWndClassHandle TWave_WndClass_LookupByName(struct TWave_ *in_wave, slim_char *in_class_name);
TWndClassHandle TWave_WndClass_LookupByClassPointer(struct TWave_ *in_wave, TWndClass *in_class);
TWndClass *TWave_WndClass_OverridedClass(struct TWave_ *in_wave, TWndClass *in_class);
void TWave_WndClass_SetClassName(struct TWave_ *in_wave, TWndClassHandle in_class, slim_char *in_class_name);
TWndClassHandle TWave_WndClass_BaseClass(struct TWave_ *in_wave, TWndClassHandle in_class);
#define TWave_WndClass_ClassPointer(in_wave, in_class)	(((in_wave)->fWndClasses[(slim_int)in_class]).fWindowClass)
#define TWave_WndClass_BaseClass(in_wave, in_class)	(TWave_WndClass_ClassPointer((in_wave), (in_class))->fBaseClass)
#define TWave_WndClass_ClassStyle(in_wave, in_class_handle)	((slim_opaque)(TWave_WndClass_ClassPointer((in_wave), (in_class_handle)))->fClassStyle)
#define TWave_WndClass_ClassMode(in_wave, in_class_handle)	((slim_opaque)(TWave_WndClass_ClassPointer((in_wave), (in_class_handle)))->fClassMode)
slim_bool TWave_WndClass_UnregisterClass(struct TWave_ *in_wave, TWndClass *in_class);
slim_bool TWave_WndClass_UnregisterOverride(struct TWave_ *in_wave, TWndClass *in_class);

/* generic window class */
#define WAVE_WNDCLASS_GENERIC(wave) (&(wave)->fGenericWndClass)

/*          */
/* graphics */
/*          */
struct TGraphics_;

/* Screen structure */
typedef slim_opaque TScreenContext;

/* graphics peer interface structure */
struct TWaveGraphicsPeerInterface_ {
	/* screen management */
	void (*fLockScreen)(TScreenContext in_context, slim_int in_hint);
	void (*fUnlockScreen)(TScreenContext in_context, slim_int in_hint);
	void (*fRefreshScreen)(TScreenContext in_context);
	TColor (*fReduceColor)(TScreenContext in_context, TColor in_color);
	void (*fGetPixels)(TScreenContext in_context, slim_int in_src_x, slim_int in_src_y, void *out_bitmap, slim_int in_rowbytes, TRect *in_rect);
	void (*fInvalRect)(TScreenContext in_context, TRect *in_rect);

	/* lock/unlock of screen pixel */
	void *(*fLockUnlockPixel)(TScreenContext in_context, void *in_screen_buffer, void **out_mask, void **out_palette, slim_bool in_lock);

	/* Primary Draw Routine */
	void (*fFillRect)(TScreenContext in_context, TRect *in_rect, TColor in_color);
	void (*fCopyArea)(TScreenContext in_context, TRect *in_rect, slim_int in_dx, slim_int in_dy);
	void (*fBitBlt)(TScreenContext in_context, slim_int in_src_x, slim_int in_src_y, void *in_bitmap, void *in_mask, slim_int in_bitmapwidth, slim_int in_bitmapheight, TRect *in_rect);
	void (*fDrawText)(TScreenContext in_context, slim_int in_x, slim_int in_y, slim_char *in_text, slim_int in_len, TColor in_color, slim_int in_font, TRect *in_clip);
	void (*fDrawScreenText)(TScreenContext in_context, void *bitmap, slim_int in_rowbytes, slim_int in_x, slim_int in_y, slim_char *in_text, slim_int in_len, TColor in_color, slim_int in_font, TRect *in_clip);

	/* Optional Draw Routine */
	void (*fStretchBlt)(TScreenContext in_context, TRect *in_rect, void *in_bitmap, void *in_mask, slim_int in_bitmapwidth, slim_int in_bitmapheight, TRect *in_clip);
	void (*fFrameRect)(TScreenContext in_context, TRect *in_rect, TRect *in_clip, TColor in_color, slim_int in_thick);
	void (*fDrawLine)(TScreenContext in_context, slim_int in_x1, slim_int in_y1, slim_int in_x2, slim_int in_y2, TRect *in_clip, TColor in_color);
	void (*fFramePolygon)(TScreenContext in_context, slim_int in_count, slim_int *in_points, slim_int in_rule, TRect *in_clip, TColor in_color, slim_int in_xoff, slim_int yoff);
	void (*fFillPolygon)(TScreenContext in_context, slim_int in_count, slim_int *in_points, TRect *in_clip, TColor in_color, slim_int in_xoff, slim_int in_yoff);
	void (*fFrameArc)(TScreenContext in_context, TRect *in_r, slim_int in_angle_from, slim_int in_angle_relative, TRect *in_clip, TColor in_color);
	void (*fFillArc)(TScreenContext in_context, TRect *in_r, slim_int in_angle_from, slim_int in_angle_relative, TRect *in_clip, TColor in_color);
};
typedef struct TWaveGraphicsPeerInterface_ TWaveGraphicsPeerInterface;

struct TWaveSystemPeerInterface_ {
	/* wave event */
	slim_int (*fGetNextEvent)(TEvent *out_event, slim_int in_sleep_msec);

	/* font */
	slim_int (*fFindFont)(TScreenContext in_context, slim_char *in_fontfamily, TFontStyle *in_fontstyle, slim_int in_charset);
	void (*fGetFontInfo)(TScreenContext in_context, slim_int in_font, TFontMetrics *out_metrics);
	slim_int (*fGetTextWidth)(TScreenContext in_context, slim_char *in_text, slim_int in_len, slim_int in_font);

	/* cursor */
	void (*fGetMousePos)(TScreenContext in_context, slim_int *out_x, slim_int *out_y);
	slim_int (*fGetModifiers)(TScreenContext in_context);
	slim_opaque (*fCreateCursorShape)(TScreenContext in_context, void *in_bitmap, void *in_mask, slim_int in_width, slim_int in_height, slim_int in_hotspot_x, slim_int in_hotspot_y);
	void (*fDisposeCursorShape)(TScreenContext in_context, slim_opaque in_cursor);
	void (*fSetCursorShape)(TScreenContext in_context, slim_opaque in_cursor);
	void (*fShowCursor)(TScreenContext in_context, slim_bool in_show);
	void (*fSetCursorPos)(TScreenContext in_context, slim_int in_x, slim_int in_y);
};
typedef struct TWaveSystemPeerInterface_ TWaveSystemPeerInterface;

/* system proc */
#define WAVE_SYSTEM_PROC_GETNEXTEVENT	fGetNextEvent
#define WAVE_SYSTEM_PROC_FINDFONT		fFindFont
#define WAVE_SYSTEM_PROC_GETFONTINFO	fGetFontInfo
#define WAVE_SYSTEM_PROC_GETTEXTWIDTH	fGetTextWidth
#define WAVE_SYSTEM_PROC_GETMOUSEPOS	fGetMousePos
#define WAVE_SYSTEM_PROC_GETMODIFIERS	fGetModifiers
#define WAVE_SYSTEM_PROC_CREATECURSORSHAPE	fCreateCursorShape
#define WAVE_SYSTEM_PROC_DISPOSECURSORSHAPE	fDisposeCursorShape
#define WAVE_SYSTEM_PROC_SETCURSORSHAPE	fSetCursorShape
#define WAVE_SYSTEM_PROC_SHOWCURSOR		fShowCursor
#define WAVE_SYSTEM_PROC_SETCURSORPOS	fSetCursorPos

/* Screen */

/* Screen Proc */
#define WAVE_SCREEN_PROC_LOCK				fLockScreen
#define WAVE_SCREEN_PROC_UNLOCK				fUnlockScreen
#define WAVE_SCREEN_PROC_REFRESH			fRefreshScreen
#define WAVE_SCREEN_PROC_REDUCECOLOR		fReduceColor
#define WAVE_SCREEN_PROC_GETPIXELS			fGetPixels
#define WAVE_SCREEN_PROC_INVALRECT			fInvalRect
#define WAVE_SCREEN_PROC_LOCKUNLOCKPIXEL	fLockUnlockPixel

#define WAVE_SCREEN_PROC_FILLRECT			fFillRect
#define WAVE_SCREEN_PROC_COPYAREA			fCopyArea
#define WAVE_SCREEN_PROC_BITBLT				fBitBlt
#define WAVE_SCREEN_PROC_DRAWTEXT			fDrawText
#define WAVE_SCREEN_PROC_DRAWSCREENTEXT		fDrawScreenText

#define WAVE_SCREEN_PROC_STRETCHBLT			fStretchBlt
#define WAVE_SCREEN_PROC_FRAMERECT			fFrameRect
#define WAVE_SCREEN_PROC_DRAWLINE			fDrawLine
#define WAVE_SCREEN_PROC_FRAMEPOLYGON		fFramePolygon
#define WAVE_SCREEN_PROC_FILLPOLYGON		fFillPolygon
#define WAVE_SCREEN_PROC_FRAMEARC			fFrameArc
#define WAVE_SCREEN_PROC_FILLARC			fFillArc

enum {
	WAVE_SCREEN_ID_NULL = 0,
	WAVE_SCREEN_ID_PRIMARY,
	WAVE_SCREEN_ID_SECONDARY,
	WAVE_SCREEN_ID_PRINTER,

	WAVE_SCREEN_ID_MAX
};

#define WAVE_SCREEN_CONTEXT_PRIMARY		((TScreenContext)WAVE_SCREEN_ID_PRIMARY)
#define WAVE_SCREEN_CONTEXT_SECONDARY	((TScreenContext)WAVE_SCREEN_ID_SECONDARY)
#define WAVE_SCREEN_CONTEXT_PRINTER		((TScreenContext)WAVE_SCREEN_ID_PRINTER)

enum {
	WAVE_SCREEN_TYPE_ANON = -1,
	WAVE_SCREEN_TYPE_DIRECT = 0,
	WAVE_SCREEN_TYPE_INDIRECT,
	WAVE_SCREEN_TYPE_OFFSCREEN,
	WAVE_SCREEN_TYPE_MEMMAP,

	WAVE_SCREEN_TYPES
};

#define WAVE_SCREEN_CAPS_DIRECTSCREEN		0x00000001
#define WAVE_SCREEN_CAPS_INDIRECTSCREEN		0x00000002
#define WAVE_SCREEN_CAPS_DIRECTHAL			0x00000004
#define WAVE_SCREEN_CAPS_MEMMAP				0x00000008
#define WAVE_SCREEN_CAPS_SUPPORT_CURSOR		0x00000010
#define WAVE_SCREEN_CAPS_SYSTEM_CURSOR		0x00000020
#define WAVE_SCREEN_CAPS_STRETCHBLT			0x00000100
#define WAVE_SCREEN_CAPS_DRAWLINE			0x00000200
#define WAVE_SCREEN_CAPS_FRAMERECT			0x00000400
#define WAVE_SCREEN_CAPS_FRAMEPOLYGON		0x00000800
#define WAVE_SCREEN_CAPS_FILLPOLYGON		0x00001000
#define WAVE_SCREEN_CAPS_FRAMEARC			0x00002000
#define WAVE_SCREEN_CAPS_FILLARC			0x00004000
#define WAVE_SCREEN_CAPS_INVALRECT			0x00008000
#define WAVE_SCREEN_CAPS_LOCKUNLOCKPIXEL	0x00010000
#define WAVE_SCREEN_CAPS_MASK				0x00ffffff

#define WAVE_SCREEN_FLAG_NOALLOC			0x01000000
#define WAVE_SCREEN_FLAG_NODIRTY			0x02000000
#define WAVE_SCREEN_FLAG_MASK				0xff000000

enum {
	WAVE_SCREEN_STATE_NEW = 0,
	WAVE_SCREEN_STATE_DELETE,
	WAVE_SCREEN_STATE_OFFSCREEN_NEW,
	WAVE_SCREEN_STATE_OFFSCREEN_DELETE,
	WAVE_SCREEN_STATE_REGISTER,
	WAVE_SCREEN_STATE_UNREGISTER,
	WAVE_SCREEN_STATE_SETPROC
};

#define WAVE_SCREEN_STATEMASK_NONE				0
#define WAVE_SCREEN_STATEMASK_NEW				(1 << WAVE_SCREEN_STATE_NEW)
#define WAVE_SCREEN_STATEMASK_DELETE			(1 << WAVE_SCREEN_STATE_DELETE)
#define WAVE_SCREEN_STATEMASK_OFFSCREEN_NEW		(1 << WAVE_SCREEN_STATE_OFFSCREEN_NEW)
#define WAVE_SCREEN_STATEMASK_OFFSCREEN_DELETE	(1 << WAVE_SCREEN_STATE_OFFSCREEN_DELETE)
#define WAVE_SCREEN_STATEMASK_REGISTER			(1 << WAVE_SCREEN_STATE_REGISTER)
#define WAVE_SCREEN_STATEMASK_UNREGISTER		(1 << WAVE_SCREEN_STATE_UNREGISTER)
#define WAVE_SCREEN_STATEMASK_SETPROC			(1 << WAVE_SCREEN_STATE_SETPROC)
#define WAVE_SCREEN_STATEMASK_ALL				0xffffffff

struct TScreen_ {
	struct TWave_ *fWave;					/* wave context */
	TScreenContext fContext;
	slim_int fScreenNum;
	slim_int fType;							/* WAVE_SCREEN_TYPES */
	slim_int fFlag;							/* device caps flag */
	slim_int fPixelMapType;					/* SLIM_WWWPIXMAP_TYPES */
	slim_int fPixelMapTypeA;				/* SLIM_WWWPIXMAP_TYPES for Offscreen */
	slim_int fBytesPerPixel;
	slim_int fScanLineAlign;				/* not used */
	slim_int fRowBytes;
	slim_int fScreenRowBytes;
	void *fScreenBuffer;
	slim_int fCursorWidth;
	slim_int fCursorHeight;
	TWnd fDesktopWnd;

	TRect fGeometry;
	TRect fClipRect;
	TRegion fMaskRegion;

	slim_int fLockCount;
	TWWWPixelMap *fPixelMap;
	slim_int *fDirty;

	TWaveGraphicsPeerInterface fPeerProc;
};
typedef struct TScreen_ TScreen;

/* Screen Initialization */
void TWave_Screen_Initialize(struct TWave_ *in_wave);
void TWave_Screen_Finalize(struct TWave_ *in_wave);
void TWave_Screen_Tidy(struct TWave_ *in_wave);
void TWave_Screen_SetDefaultFontStyle(struct TWave_ *in_wave, slim_int in_charset, slim_char *in_fontfamily, TFontStyle *in_fontstyle);
#define TWave_SetScreenStateCallbackProc(in_wave, proc, mask) ((in_wave)->fScreenStateCallbackProc = (proc), (in_wave)->fScreenStateCallbackMask = (mask))
#define TWave_SetCalc3DColorProc(in_wave, proc) ((in_wave)->fCalc3DColorProc = (proc))

struct TScreen_ * TWave_Screen_GetScreen(struct TWave_ *in_wave, TScreenContext in_context);
struct TScreen_ * TWave_Screen_GetPrimaryScreen(struct TWave_ *in_wave);
TWnd TWave_Screen_DesktopWnd(struct TWave_ *in_wave, TScreenContext in_context);

TScreen *TWave_Screen_New(struct TWave_ *in_wave, TScreenContext in_id, slim_int in_flag, slim_int in_pixmaptype, slim_int in_pixmaptype_a);
void TScreen_Delete(TScreen *in_screen);
slim_bool TScreen_SetType(TScreen *in_screen, slim_int in_type);
slim_bool TScreen_SetClipRect(TScreen *self, TRect *in_clip, slim_bool in_inval);
slim_bool TScreen_Register(TScreen *in_screen);
slim_bool TScreen_Unregister(TScreen *in_screen);
TScreen *TScreen_Offscreen_New(TScreen *self, slim_int in_flag, TRect *in_rect);
void TScreen_Offscreen_Delete(TScreen *self);
void TScreen_Refresh(TScreen *self);
void TScreen_Lock(TScreen *self, slim_int in_hint);
void TScreen_Unlock(TScreen *self, slim_int in_hint);
#define TScreen_IsLock(self)	((self)->fLockCount != 0)
void TScreen_CreateGraphics(TScreen *self, struct TGraphics_ *out_g);
void TScreen_DisposeGraphics(TScreen *self, struct TGraphics_ *out_g);
slim_bool TScreen_CursorCaps(TScreen *self, slim_int *out_width, slim_int *out_height, slim_bool *out_sw);
slim_bool TScreen_MaskRect(TScreen *self, TRect *in_r);
slim_bool TScreen_UnmaskRect(TScreen *self, TRect *in_r);
slim_bool TScreen_MaskRegion(TScreen *self, TRegion in_rgn);
slim_bool TScreen_UnmaskRegion(TScreen *self, TRegion in_rgn);

#define TScreen_Wave(self)	((self)->fWave)
#define TScreen_GraphicsPeer(self)	(&(self)->fPeerProc)
#define TScreen_Context(self)	((self)->fContext)
#define TScreen_ScreenProc(self, name)	((self)->fPeerProc.name)
#define TScreen_SetScreenProc(self, name, proc)	((self)->fPeerProc.name = (proc))
#define TScreen_Geometry(self, rect)	(TRect_SetRect((rect), &(self)->fGeometry))
#define TScreen_ClipRect(self, rect)	(TRect_SetRect((rect), &(self)->fClipRect))
#define TScreen_Flag(self)	((self)->fFlag)
#define TScreen_PixelMap(self)		((self)->fPixelMap)
#define TScreen_PixelMapType(self)	((self)->fPixelMapType)
#define TScreen_PixelMapTypeA(self)	((self)->fPixelMapTypeA)
#define TScreen_BytesPerPixel(self)	((self)->fBytesPerPixel)
#define TScreen_ScanLineAlign(self)	((self)->fScanLineAlign)
#define TScreen_Type(self)	((self)->fType)
#define TScreen_DesktopWnd(self)	((self)->fDesktopWnd)
#define TScreen_SetDesktopWnd(self, wnd)	((self)->fDesktopWnd = (wnd))
#define TScreen_SetFont(self, font)	(TWnd_SetFont((self)->fDesktopWnd, font))
#define TScreen_Font(self)	(TWnd_Font((self)->fDesktopWnd))
#define TScreen_CursorWidth(self)	((self)->fCursorWidth)
#define TScreen_CursorHeight(self)	((self)->fCursorHeight)

/* graphics structure */
struct TGraphics_ {
	struct TScreen_ *fScreen;
	TFont fFont;
	slim_int fCharset;
	TColor fColor;
	slim_int fXOrigin;		/* desktop coord */
	slim_int fYOrigin;		/* ditto */
	TRegion fVisibleRegion;	/* ditto */
	TRect fClipRect;		/* local coord */

	/* pen procedure */
	TColor (*fPenProc)(slim_opaque, slim_int, slim_int, slim_int);
	slim_opaque fPenContext;

	/* font metrics cache */
	TFontMetrics fFontMetrics;
};
typedef struct TGraphics_ TGraphics;

enum {
	WAVE_LOCK_SCREEN_PAINT,
	WAVE_LOCK_SCREEN_UPDATE,
	WAVE_LOCK_SCREEN_PROGRESS
};

/* graphics API prototype */
#define TGraphics_Initialize(self) ((self)->fPenProc = slim_nil)
#define TGraphics_SetColor(self, color) ((self)->fColor = (color))
#define TGraphics_Color(self) ((self)->fColor)
#define TGraphics_SetFont(self, font) ((self)->fFontMetrics.fHeight = -1, (self)->fFont = (font))
#define TGraphics_Font(self) ((self)->fFont)
#define TGraphics_SetCharset(self, charset) ((self)->fFontMetrics.fHeight = -1, (self)->fCharset = (charset))
#define TGraphics_Charset(self) ((self)->fCharset)
#define TGraphics_SetClipRect(self, rect) (TRect_SetRect(&(self)->fClipRect, (rect)))
#define TGraphics_ClipRect(self, rect) (TRect_SetRect((rect), &(self)->fClipRect))
#define TGraphics_SetPenProc(self, proc, context) ((self)->fPenProc = (proc), (self)->fPenContext = (context))
#define TGraphics_PenProc(self) ((self)->fPenProc)
#define	TGraphics_PenColor(self, cnt, x, y) ((self)->fPenProc ? (*(self)->fPenProc)((self)->fPenContext, cnt, x, y) : (self)->fColor)
#define	TGraphics_SetOffset(self, x, y) ((self)->fXOrigin += (x), (self)->fYOrigin += (y), TRect_Offset(&(self)->fClipRect, (x), (y)))

slim_bool TGraphics_IsRectVisible(TGraphics *self, TRect *in_r);
slim_bool TGraphics_VisibleRect(TGraphics *self, TRect *out_r);

#define TGraphics_Screen(self) (self->fScreen)
#define TGraphics_ScreenContext(self) TScreen_Context((self)->fScreen)
#define TGraphics_ScreenProc(self, name) TScreen_ScreenProc((self)->fScreen, name)
#define TGraphics_ScreenType(self) TScreen_Type((self)->fScreen)
#define TGraphics_ScreenClipRect(self, rect)	TScreen_ClipRect((self)->fScreen, (rect))
#define TGraphics_GraphicsPeer(self) TScreen_GraphicsPeer((self)->fScreen)
#define TGraphics_Wave(self) (self->fScreen->fWave)

#define TGraphics_IsDirectScreen(self)	(TGraphics_ScreenType(self) == WAVE_SCREEN_TYPE_DIRECT)

/* graphics operation */
void TGraphics_Lock(TGraphics *self, slim_int in_hint);
void TGraphics_Unlock(TGraphics *self, slim_int in_hint);
void TGraphics_Refresh(TGraphics *self);

void TGraphics_BitBlt(TGraphics *self, TRect *in_dst, TWWWPixelMap *in_pixmap, TRect *in_src);
void TGraphics_CopyArea(TGraphics *self, TRect *in_r, slim_int in_dx, slim_int in_dy);

TFont TGraphics_FindFont(TGraphics *self, slim_char *in_font_family, TFontStyle *in_style, slim_int in_charset);
void TGraphics_FontMetrics(TGraphics *self, TFont in_font, TFontMetrics *out_met);
slim_int TGraphics_CharsWidth(TGraphics *self, TFont in_font, slim_char *in_chars, slim_int in_offset, slim_int in_len);
void TGraphics_DrawChars(TGraphics *self, slim_char *in_chars, slim_int in_offset, slim_int in_len, slim_int in_x, slim_int in_y);

void TGraphics_DrawLine(TGraphics *self, slim_int in_x1, slim_int in_y1, slim_int in_x2, slim_int in_y2);
void TGraphics_DrawVHLine(TGraphics *self, slim_int in_x1, slim_int in_y1, slim_int in_x2, slim_int in_y2, slim_int *inout_cnt);
void TGraphics_FrameRect(TGraphics *self, TRect *in_r, slim_int in_thick);
void TGraphics_FrameRectEdges(TGraphics *self, TRect *in_r, slim_int in_edges[SLIM_EDGES]);
void TGraphics_FillRect(TGraphics *self, TRect *in_r);
void TGraphics_Frame3DRect(TGraphics *self, TRect *in_r, slim_bool in_raise, slim_int in_thick);
void TGraphics_Fill3DRect(TGraphics *self, TRect *in_r, slim_bool in_raise, slim_int in_thick);
void TGraphics_FrameRoundRect(TGraphics *self, TRect *in_r, TRect *in_round);
void TGraphics_FillRoundRect(TGraphics *self, TRect *in_r, TRect *in_round);
void TGraphics_FramePolygon(TGraphics *self, slim_int in_count, slim_int *in_points, slim_int in_rule);
void TGraphics_FillPolygon(TGraphics *self, slim_int in_count, slim_int *in_points);
void TGraphics_FrameArc(TGraphics *self, TRect *in_r, slim_int in_angle_from, slim_int in_angle_relative);
void TGraphics_FillArc(TGraphics *self, TRect *in_r, slim_int in_angle_from, slim_int in_angle_relative);
void TGraphics_GetPixels(TGraphics *self, TWWWPixelMap *out_pixmap, TRect *in_dest, TRect *in_src);
#ifdef USE_EXT_RESIZE
void TGraphics_StretchBlt(TGraphics *self,TRect *in_src_rect,TRect *in_dst, TWWWPixelMap *in_pixmap, TRect *in_src);
#else /* USE_EXT_RESIZE */
void TGraphics_StretchBlt(TGraphics *self, TRect *in_dst, TWWWPixelMap *in_pixmap, TRect *in_src);
#endif /* USE_EXT_RESIZE */
void TGraphics_Frame3DArc(TGraphics *self, TRect *in_r, slim_int in_angle_from, slim_int in_angle_relative, slim_bool in_raise);

/* Graphics */
slim_int TWave_Graphics_Initialize(struct TWave_ *in_wave, slim_int in_charset, slim_char *in_fontfamily, TFontStyle *in_fontstyle);
slim_int TWave_Graphics_Finalize(struct TWave_ *in_wave);
void TWave_Graphics_SetDefaultFontStyle(struct TWave_ *in_wave, slim_int in_charset, slim_char *in_fontfamily, TFontStyle *in_fontstyle);

/* Color related functions */
void TWave_Graphics_Calc3DColor(struct TWave_ *in_wave, TColor in_base, slim_bool in_raise, TColor *out_lt, TColor *out_rb);

/*           */
/* GUI style */
/*           */

/* GUI style structure */

/* scroll bar style */
struct TScrollBarStyle_ {
	/* window scrollbar */
	/* fScrollSize must be 0, 5 or more. fScrollKnobMinSize must be 4 or more. */
	slim_int fScrollSize;				/* width(vertical) or height(horizontal). */
	slim_int fSeparatorWidth;			/* separator width */
	slim_int fButtonBorder;				/* Button border */
	slim_int fKnobBorder;				/* Knob border */

	TColor fScrollSeparatorColor;		/* color of separator. */
	TColor fScrollShaftColor;			/* color of shaft (non-highlight) when there is knob. */
	TColor fScrollHighlightShaftColor;	/* color of shaft (highlight) when there is knob. */
	TColor fScrollNoKnobShaftColor;		/* color of shaft when there is no knob. */
	TColor fScrollKnobColor;			/* color of knob. */
	TColor fScrollButtonColor;			/* color of direction arrow button. */
	TColor fScrollArrowColor;			/* color of arrow (non-dim) on direction arrow button. */
	TColor fScrollDimArrowColor;		/* color of arrow (dim) on direction arrow button. */
	TColor fScrollCrossAreaColor;		/* color of cross area when there are vertical & horizontal scroll bar. */
	slim_int fScrollShowButton;			/* show direction arrow button. */
	slim_int fScrollKnobMinSize;		/* knob doesn't become less than this size. */
	slim_bool fScrollAutoHideKnob;		/* remove knob automatically when it becomes full knob. */
	slim_int fScrollBarAlignment;		/* scroll bar default alignment */

	/* Scrollbar Repeat */
	slim_int fScrollRepeatInitialDelay;	/* periodic scroll initial delay */
	slim_int fScrollRepeatDelay;		/* periodic scroll delay */
};
typedef struct TScrollBarStyle_ TScrollBarStyle;

struct TGUIStyle_ {
	/* compo focus colors */
	TColor fCompoFocusColor;
	TColor fCompoNonFocusColor;
	slim_int fFocusFrameThickness;
	/* desktop color */
	TColor fDesktopColor;
	/* Key Repeat */
	slim_int fKeyRepeatInitialDelay;	/* periodic key repeat initial delay */
	slim_int fKeyRepeatDelay;			/* periodic key repeat delay */
	/* scrollbar style */
	TScrollBarStyle fScroll;
};
typedef struct TGUIStyle_ TGUIStyle;

/* GUI style API prototype */
void TWave_GUIStyle_Initialize(struct TWave_ *in_wave);
#define TWave_GUIStyle_Finalize(in_wave)
#define TWave_GUIStyle_SystemStyle(in_wave) (&(in_wave)->fGUIStyle)

/*        */
/* window */
/*        */

/* window flag constant (for in_flag of Wnd_New()) */
#define WAVE_WNDFLAG_DESKTOP				0x00000001
#define WAVE_WNDFLAG_CHILD					0x00000002
#define WAVE_WNDFLAG_VISIBLE				0x00000004
#define WAVE_WNDFLAG_FLOATING				0x00000008
#define WAVE_WNDFLAG_DISABLED				0x00000010
#define WAVE_WNDFLAG_CLIPCHILDREN			0x00000020
#define WAVE_WNDFLAG_CLIPSIBLINGS			0x00000040
#define WAVE_WNDFLAG_VSCROLL				0x00000080
#define WAVE_WNDFLAG_HSCROLL				0x00000100
#define	WAVE_WNDFLAG_GROUP					0x00000200
#define	WAVE_WNDFLAG_NOVSCROLL				0x00000400
#define	WAVE_WNDFLAG_NOHSCROLL				0x00000800
#define	WAVE_WNDFLAG_DEFAULT				0x00001000
#define	WAVE_WNDFLAG_TRANSPARENT			0x00002000
#define WAVE_WNDFLAG_PEEPHOLE				0x00004000
#define WAVE_WNDFLAG_SCROLL_ALIGNMENT		0x00010000
#define WAVE_WNDFLAG_VSCROLL_ALIGNNORMAL	0x00000000	/* align right */
#define WAVE_WNDFLAG_VSCROLL_ALIGNOTHERSIDE	0x00020000	/* align left */
#define WAVE_WNDFLAG_HSCROLL_ALIGNNORMAL	0x00000000	/* align bottom */
#define WAVE_WNDFLAG_HSCROLL_ALIGNOTHERSIDE	0x00040000	/* align top */
#define WAVE_WNDFLAG_SCROLL_BOTTOMALIGN		(WAVE_WNDFLAG_SCROLL_ALIGNMENT | WAVE_WNDFLAG_HSCROLL_ALIGNNORMAL)
#define WAVE_WNDFLAG_SCROLL_TOPALIGN		(WAVE_WNDFLAG_SCROLL_ALIGNMENT | WAVE_WNDFLAG_HSCROLL_ALIGNOTHERSIDE)
#define WAVE_WNDFLAG_SCROLL_RIGHTALIGN		(WAVE_WNDFLAG_SCROLL_ALIGNMENT | WAVE_WNDFLAG_VSCROLL_ALIGNNORMAL)
#define WAVE_WNDFLAG_SCROLL_LEFTALIGN		(WAVE_WNDFLAG_SCROLL_ALIGNMENT | WAVE_WNDFLAG_VSCROLL_ALIGNOTHERSIDE)
#define WAVE_WNDFLAG_DIR_LTR				0x00000000
#define WAVE_WNDFLAG_DIR_RTL				0x00100000
#define WAVE_WNDFLAG_DIR_OVERRIDE			0x00200000
#define WAVE_WNDFLAG_DIR_REORDERED			0x00400000
#define WAVE_WNDFLAG_DIR_LTR_OVERRIDE		(WAVE_WNDFLAG_DIR_LTR | WAVE_WNDFLAG_DIR_OVERRIDE)
#define WAVE_WNDFLAG_DIR_RTL_OVERRIDE		(WAVE_WNDFLAG_DIR_RTL | WAVE_WNDFLAG_DIR_OVERRIDE)
#define WAVE_WNDFLAG_RTL_ALIGN_NORMAL		0x00000000
#define WAVE_WNDFLAG_RTL_ALIGN_RIGHT		0x00800000
#define WAVE_WNDFLAG_RTL					(WAVE_WNDFLAG_DIR_RTL | WAVE_WNDFLAG_RTL_ALIGN_RIGHT)
	/* the followings are internal states. must not use them for in_flag. */
#define WAVE_WNDFLAG_SHOWING				0x01000000
#define WAVE_WNDFLAG_MODAL					0x02000000
#define WAVE_WNDFLAG_ACTIVE_DESKTOP			0x04000000
#define WAVE_WNDFLAG_NEEDPAINT				0x08000000

/* scroll bar alignment */
#define WAVE_SCROLLBARALIGN_RIGHTBOTTOM		(WAVE_WNDFLAG_VSCROLL_ALIGNNORMAL | WAVE_WNDFLAG_HSCROLL_ALIGNNORMAL)	/* default */
#define WAVE_SCROLLBARALIGN_RIGHTTOP		(WAVE_WNDFLAG_VSCROLL_ALIGNNORMAL | WAVE_WNDFLAG_HSCROLL_ALIGNOTHERSIDE)
#define WAVE_SCROLLBARALIGN_LEFTBOTTOM		(WAVE_WNDFLAG_VSCROLL_ALIGNOTHERSIDE | WAVE_WNDFLAG_HSCROLL_ALIGNNORMAL)
#define WAVE_SCROLLBARALIGN_LEFTTOP			(WAVE_WNDFLAG_VSCROLL_ALIGNOTHERSIDE | WAVE_WNDFLAG_HSCROLL_ALIGNOTHERSIDE)

/* scroll rects array index constant (for out_r of xxx_HandleCalcScrollRects() */
enum {
	WAVE_SCROLLRECT_BAR = 0,
	WAVE_SCROLLRECT_LESSBUTTON,
	WAVE_SCROLLRECT_MOREBUTTON,
	WAVE_SCROLLRECT_SHAFT,
	WAVE_SCROLLRECT_LESSSHAFT,
	WAVE_SCROLLRECT_MORESHAFT,
	WAVE_SCROLLRECT_VIRTUALKNOB,
	WAVE_SCROLLRECT_REALKNOB,
	WAVE_SCROLLRECTS
};

/* constant for TWnd_ScrollHit() results */
#define WAVE_SCROLLHIT_NOWHERE		0x0000
#define WAVE_SCROLLHIT_LESSLINE		0x0001
#define WAVE_SCROLLHIT_LESSPAGE		0x0002
#define WAVE_SCROLLHIT_KNOB			0x0004
#define WAVE_SCROLLHIT_MOREPAGE		0x0008
#define WAVE_SCROLLHIT_MORELINE		0x0010
#define WAVE_SCROLLHIT_HORIZONTAL	0x0100
#define WAVE_SCROLLHIT_VERTICAL		0x0200

/* scroll resolution constant */
#define WAVE_SCROLL_DEFAULT_RES 1000 /* must be max of slim_short or less. */

/* scroll button type constant (for in_type of Wnd_ScrollDrawButton()) */
enum {
	WAVE_SCROLLBUTTON_UP,
	WAVE_SCROLLBUTTON_DOWN,
	WAVE_SCROLLBUTTON_LEFT,
	WAVE_SCROLLBUTTON_RIGHT,
	WAVE_SCROLLBUTTONS
};

/* scroll bar status */
struct TWndScrollState_ {
	TWnd fWnd;
	slim_bool fDragging;
	slim_bool fHorizontal;
	slim_int fStartMinPos;
	slim_int fStartMaxPos;
	slim_int fStartPoint;
	slim_int fStartLessShaftSize;
	slim_int fShaftSize;
	slim_int fVirtualKnobSize;
	slim_int fRepeating;
	TRect fRepeatingRect;
};
typedef struct TWndScrollState_ TWndScrollState;

/* border status */
struct TWndBorderState_ {
	TWnd fWnd;
	slim_bool fDragging;
	slim_int fHit;
	slim_int fStartX;
	slim_int fStartY;
	slim_int fX;
	slim_int fY;
};
typedef struct TWndBorderState_ TWndBorderState;

/* window structure */
struct iTWnd_ {
	struct TScreen_ *fScreen; /* Screen Information */
	TWnd fParent;
	TWnd fChildren;
	TWnd fNextSibling;
	TWnd fPrevSibling;
	TRect fBoundRect; /* local to parent content */
	TRect fFrameRect; /* desktop coord */
	TRect fContentRect; /* desktop coord */
	TRegion fUpdateRegion; /* desktop coord */
	slim_int fFlag;
	slim_int fID;
	TString fTitle;
	TWndClassHandle fClass;
	TWnd fFocusOwner;
	TFont fFont;
	slim_int fCharset;
	TColor fForegroundColor;
	TColor fBackgroundColor;
	slim_int fSkinID;
	WndBehaviorProc fUserBehaviorProc;
	slim_opaque fModalResult;
	slim_opaque fUserData;
	TGUIStyle *fStyle;
	slim_handle fAccelerators;
	slim_int fScrollVPosMin;
	slim_int fScrollVPosMax;
	slim_int fScrollVDenom;
	slim_int fScrollHPosMin;
	slim_int fScrollHPosMax;
	slim_int fScrollHDenom;
	slim_int fScrollHit;
	slim_short fBorderTop;
	slim_short fBorderBottom;
	slim_short fBorderLeft;
	slim_short fBorderRight;
	TColor fBorderColor;
	slim_opaque fAuxData[1]; /* actually variable length, so must be last field. */
};
typedef struct iTWnd_ iTWnd;

/* window API prototype */
slim_bool TWave_Wnd_Initialize(struct TWave_ *in_wave);
void TWave_Wnd_Finalize(struct TWave_ *in_wave);
TWnd TWave_Wnd_New(struct TWave_ *in_wave, TWnd in_parent, TWndClass *in_class, slim_char *in_title, slim_int in_titlelen, slim_int in_flag,
		TRect *in_bounds, slim_opaque in_auxarg);
slim_bool TWave_Wnd_DumpDebugInfo(TWaveContext in_wave, slim_int in_type, slim_bool (*dump)(slim_int in_type, slim_opaque in_self, slim_opaque in_parent, slim_int in_size, slim_byte *in_data));
void TWnd_Delete(TWnd self);
slim_bool TWave_DesktopWnd_Add(struct TWave_ *in_wave, TWnd self);
slim_bool TWave_DesktopWnd_Remove(struct TWave_ *in_wave, TWnd self);
void TWave_DesktopWnd_SetNeedPaint(struct TWave_ *in_wave, TWnd self, slim_bool in_flag);
slim_bool TWave_DesktopWnd_NeedPaint(struct TWave_ *in_wave, TWnd self);
TWnd TWave_DesktopWnd_FindNeedPaint(struct TWave_ *in_wave);
void TWave_SetActiveDesktopWnd(struct TWave_ *in_wave, TWnd self);
void TWnd_TransRect(TWnd self, TRect *inout_r, TWnd in_to);
void TWnd_TransPoint(TWnd self, slim_int *inout_x, slim_int *inout_y, TWnd in_to);
void TWnd_BoundRect(TWnd self, TRect *out_bounds);
void TWnd_CalcContentRect(TWnd self);
void TWnd_ContentRect(TWnd self, TRect *out_r);
void TWnd_ContentRectX(TWnd self, TRect *out_r, TWnd in_ref);
void TWnd_ContentLocX(TWnd self, slim_int *out_x, slim_int *out_y, TWnd in_ref);
void TWnd_FrameRectX(TWnd self, TRect *out_r, TWnd in_ref);
void TWnd_FrameLocX(TWnd self, slim_int *out_x, slim_int *out_y, TWnd in_ref);
TRegion TWnd_UpdateRegion(TWnd self);
slim_int TWnd_Flag(TWnd self);
void TWnd_OrFlag(TWnd self, slim_int in_flag);
void TWnd_AndFlag(TWnd self, slim_int in_flag);
slim_bool TWnd_IsVisible(TWnd self);
slim_bool TWnd_IsShowing(TWnd self);
slim_bool TWnd_IsChild(TWnd self);
slim_bool TWnd_IsFloating(TWnd self);
slim_bool TWnd_IsEnabled(TWnd self);
slim_bool TWnd_IsModal(TWnd self);
TString TWnd_Title(TWnd self);
void TWnd_ReplaceTitle(TWnd self, slim_char *in_s, slim_int in_len);
WndBehaviorProc TWnd_UserBehaviorProc(TWnd self);
WndBehaviorProc TWnd_SetUserBehaviorProc(TWnd self, WndBehaviorProc in_proc);
#define TWnd_ClassBehaviorProc(self)	(TWave_WndClass_ClassPointer(TWnd_Wave((self)), TWnd_ClassHandle((self)))->fBehaviorProc)
#define TWnd_BaseBehaviorProc(self, in_class)	(TWave_WndClass_ClassPointer(TWnd_Wave((self)), (in_class)->fBaseClass)->fBehaviorProc)
void TWnd_SetID(TWnd self, slim_int in_id);
slim_int TWnd_ID(TWnd self);
void TWnd_SetForegroundColor(TWnd self, TColor in_color);
TColor TWnd_ForegroundColor(TWnd self);
void TWnd_SetBackgroundColor(TWnd self, TColor in_color);
TColor TWnd_BackgroundColor(TWnd self);
TFont TWnd_Font(TWnd self);
void TWnd_SetFont(TWnd self, TFont in_font);
slim_int TWnd_Charset(TWnd self);
void TWnd_SetCharset(TWnd self, slim_int in_charset);
slim_int TWnd_SkinID(TWnd self);
void TWnd_SetSkinID(TWnd self, slim_int in_id);
slim_opaque TWnd_UserData(TWnd self);
void TWnd_SetUserData(TWnd self, slim_opaque in_udata);
TGUIStyle *TWnd_Style(TWnd self);
void TWnd_SetStyle(TWnd self, TGUIStyle *in_style);
void *TWnd_LockAuxData(TWnd self, TWndClass *in_class);
void TWnd_UnlockAuxData(TWnd self);
void *TWnd_LocateAuxData(TWnd self, TWndClass *in_class);
void TWnd_UnlocateAuxData(TWnd self);
void TWnd_CreateGraphics(TWnd self, TGraphics *out_g);
void TWnd_CreateTemporaryGraphics(TWnd self, TGraphics *out_g);
void TWnd_CreateFrameGraphics(TWnd self, TGraphics *out_g);
void TWnd_DisposeGraphics(TWnd self, TGraphics *in_g);
void TWnd_Disable(TWnd self);
void TWnd_Enable(TWnd self);
void TWnd_Show(TWnd self);
void TWnd_ShowNoActivate(TWnd self);
void TWnd_Hide(TWnd self);
slim_bool TWnd_Inside(TWnd self, slim_int in_x, slim_int in_y);
slim_bool TWnd_InsideContent(TWnd self, slim_int in_x, slim_int in_y);
TWnd TWnd_FindAtPosition(TWnd self, slim_int in_x, slim_int in_y);
TWnd TWnd_FindNeedPaint(TWnd self);
void TWnd_InvalRectX(TWnd self, TRect *in_r);
void TWnd_InvalRect(TWnd self, TRect *in_r);
void TWnd_InvalContentRect(TWnd self);
void TWnd_InvalFrameRect(TWnd self);
void TWnd_ValidateRect(TWnd self, TRect *in_r);
void TWnd_Update(TWnd self);
void TWnd_UpdateX(TWnd self);
void TWnd_Move(TWnd self, slim_int in_x, slim_int in_y);
void TWnd_Offset(TWnd self, slim_int in_dx, slim_int in_dy);
void TWnd_Resize(TWnd self, slim_int in_width, slim_int in_height);
void TWnd_Reshape(TWnd self, TRect *in_r);
void TWnd_AddChild(TWnd self, TWnd in_child, slim_int in_pos);
void TWnd_RemoveChild(TWnd self, TWnd in_child);
void TWnd_Activate(TWnd self);
void TWnd_SetFocus(TWnd self);
slim_bool TWnd_SendEvent(TWnd self, TEvent *in_event);
slim_bool TWnd_SendSysEvent(TWnd self, TEvent *in_event);
void TWnd_PostEvent(TWnd self, TEvent *in_event);
void TWnd_SetCapture(TWnd self);
void TWave_ReleaseCapture(struct TWave_ *in_wave);
void TWnd_SetFrameCapture(TWnd self);
void TWave_ReleaseFrameCapture(struct TWave_ *in_wave);
slim_opaque TWnd_DoModal(TWnd self);
slim_bool TWnd_BeginDialog(TWnd self);
void TWave_CancelModalState(struct TWave_ *in_wave, slim_bool in_state, slim_opaque in_result);
void TWnd_EndDialog(TWnd self, slim_opaque in_result);
slim_opaque TWnd_ModalResult(TWnd self);
TWnd TWnd_ParentFrame(TWnd self);
TWnd TWnd_Parent(TWnd self);
TWnd TWnd_FirstChild(TWnd self);
TWnd TWnd_LastChild(TWnd self);
TWnd TWnd_NextSibling(TWnd self);
TWnd TWnd_PrevSibling(TWnd self);
TWnd TWave_FirstDesktopWnd(struct TWave_ *in_wave);
TWnd TWave_NextDesktopWnd(struct TWave_ *in_wave, TWnd self);
void TWave_SetActiveDesktopWnd(struct TWave_ *in_wave, TWnd self);
#define TWave_ActiveDesktopWnd(wave)		((wave)->fActiveDesktopWnd)
#define TWave_ActiveWnd(wave)		((wave)->fActiveWnd)
#define TWave_FocusWnd(wave)		((wave)->fFocusWnd)
#define TWave_CaptureWnd(wave)		((wave)->fCaptureWnd)
#define TWave_FrameCaptureWnd(wave)	((wave)->fFrameCaptureWnd)
#define TWave_IsFrameCapture(wave)	((wave)->fFrameCapture)
slim_bool TWnd_Scroll(TWnd self, slim_int in_dx, slim_int in_dy, TGraphics *in_g);
void TWnd_SetScreen(TWnd self, TScreen *in_screen);

slim_bool TWnd_ScrollBarRects(TWnd self, slim_bool in_horizontal, slim_bool in_content, TRect *out_r);
void TWnd_ScrollDraw(TWnd self, TGraphics *in_g);
void TWnd_ScrollPos(TWnd self, slim_bool in_horizontal, slim_int *out_min, slim_int *out_max);
void TWnd_ScrollPosWithDenom(TWnd self, slim_bool in_horizontal, slim_int *out_min, slim_int *out_max, slim_int *out_denom);
void TWnd_ScrollSetPos(TWnd self, slim_bool in_horizontal, slim_int in_min, slim_int in_max);
void TWnd_ScrollSetPosWithDenom(TWnd self, slim_bool in_horizontal, slim_int in_min, slim_int in_max, slim_int in_denom);
slim_int TWnd_ScrollHit(TWnd self);
void TWnd_ScrollShow(TWnd self, slim_int in_which, slim_bool in_show);
slim_bool TWnd_ScrollIsKnobDragging(TWnd self);
void TWnd_ScrollCancelMode(TWnd self);
slim_bool TWnd_ScrollFrameMouseDown(TWnd self, slim_int in_x, slim_int in_y);
slim_bool TWnd_ScrollFrameMouseMove(TWnd self, slim_int in_x, slim_int in_y);
slim_bool TWnd_ScrollMouseWheel(TWnd self, slim_int in_x, slim_int in_y, slim_int in_delta);
slim_bool TWnd_ScrollFrameMouseUp(TWnd self, slim_int in_x, slim_int in_y);
slim_int Wnd_ScrollRatioX(slim_int in_to, slim_int in_target, slim_int in_from, slim_bool in_roundup);
#define Wnd_ScrollRatio(in_to, in_target, in_from)	Wnd_ScrollRatioX((in_to), (in_target), (in_from), slim_true)
#define TWnd_ScrollHRes(self) (WAVE_SCROLL_DEFAULT_RES)
#define TWnd_ScrollVRes(self) (WAVE_SCROLL_DEFAULT_RES)

void TWnd_BorderSetTBLR(TWnd self, slim_int in_top, slim_int in_bottom, slim_int in_left, slim_int in_right);
void TWnd_BorderSetColor(TWnd self, TColor in_color);
slim_bool TWnd_BorderFrameMouseDown(TWnd self, slim_int in_x, slim_int in_y);
slim_bool TWnd_BorderFrameMouseMove(TWnd self, slim_int in_x, slim_int in_y);
slim_bool TWnd_BorderFrameMouseUp(TWnd self, slim_int in_x, slim_int in_y);
void TWnd_BorderDraw(TWnd self, TGraphics *in_g);

TWndClassHandle TWnd_ClassHandleX(TWnd self);
#ifdef SLIM_BUILDING_LIBRARIES
#define TWnd_ClassHandle(self)	((TWndClassHandle)slim_handle_peek_int((self),SLIM_OFFSETOF(iTWnd,fClass)))
#else
#define TWnd_ClassHandle(self)	(TWnd_ClassHandleX((self)))
#endif
#define TWnd_IsInstanceOf(self, in_class)	(TWnd_ClassHandle((self)) == (in_class))
TWnd TWnd_SubClassWindow(TWnd self, TWndClassHandle in_class);

TScreen *TWnd_ScreenX(TWnd self);
#ifdef SLIM_BUILDING_LIBRARIES
#define TWnd_Screen(self) ((TScreen *)slim_handle_peek_handle((self),SLIM_OFFSETOF(iTWnd,fScreen)))
#else
#define TWnd_Screen(self) (TWnd_ScreenX((self)))
#endif
#define TWnd_Wave(self)	(TWnd_Screen(self)->fWave)
#define TWnd_DesktopWnd(self)	(TWnd_Screen(self)->fDesktopWnd)
#define TWnd_SetTimer(self, in_hz, in_proc, in_arg) TWave_Event_SetTimer(TWnd_Wave((self)), (self), (in_hz), (in_proc), (in_arg))
#define TWnd_KillTimer(self, in_proc) TWave_Event_KillTimer(TWnd_Wave((self)), (self), (in_proc))

#define TWave_SystemProc(self, name)	((self)->fPeerProc.name)
#define TWave_SetSystemProc(self, name, proc)	((self)->fPeerProc.name = (proc))

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
void TWave_Wnd_UpdateGuidance(struct TWave_ *in_wave);
#endif

/*        */
/* cursor */
/*        */
typedef TSpecList TCursorShapeList;
typedef TListVisit TCursorShapeVisit;

struct TCursorState_ {
	slim_int fMode;
	slim_int fFlag;
	slim_int fWidth;
	slim_int fHeight;

	slim_int fShowCount;
	slim_int fCurrentShape;
	slim_int fX;
	slim_int fY;
};
typedef struct TCursorState_ TCursorState;

enum {
	WAVE_CURSOR_MODE_NONE,			/* Don't display cursor */
	WAVE_CURSOR_MODE_WAVE,			/* Display cursor by wave */
	WAVE_CURSOR_MODE_SYSTEM,		/* Display cursor by peer support */

	WAVE_CURSOR_MODES
};

struct TCursorShape_ {
	slim_int fShape;
	slim_int fHotspotX;
	slim_int fHotspotY;
	TWWWPixelMap *fPixelMap;
	slim_opaque fData;
};
typedef struct TCursorShape_ TCursorShape;

slim_bool TWave_Cursor_Initialize(struct TWave_ *in_wave);
void TWave_Cursor_Finalize(struct TWave_ *in_wave);
void TWave_Cursor_SetMode(struct TWave_ *in_wave, slim_int in_mode, slim_int in_flag, slim_int in_width, slim_int in_height);
void TWave_Cursor_SetPos(struct TWave_ *in_wave, slim_int in_x, slim_int in_y);
void TWave_Cursor_Show(struct TWave_ *in_wave, slim_bool in_show);
void TWave_Cursor_DrawCursor(struct TWave_ *in_wave);
void TWave_Cursor_DrawBackground(struct TWave_ *in_wave);
#define TWave_Cursor_IsShowing(in_wave)	((in_wave)->fCursorState.fShowCount > 0)
#define TWave_Cursor_Mode(in_wave)	((in_wave)->fCursorState.fMode)
slim_bool TWave_Cursor_RegisterShape(struct TWave_ *in_wave, slim_int in_shape, slim_int in_hotspot_x, slim_int in_hotspot_y, slim_int in_flag, TWWWPixelMap *in_pixmap);
slim_bool TWave_Cursor_UnregisterShape(struct TWave_ *in_wave, slim_int in_shape);
slim_bool TWave_Cursor_SetShape(struct TWave_ *in_wave, slim_int in_shape);

/*                */
/* desktop window */
/*                */

/* desktop window update guindance procedure function type */
typedef slim_bool (*DesktopWndUpdateGuindanceProc)(TWnd in_desktop, TEvent *in_event, slim_opaque in_arg);

/* desktop API prototype */
TWndClass *TWave_DesktopWnd_RegisterClass(struct TWave_ *in_wave);
void TWave_DesktopWnd_UnregisterClass(struct TWave_ *in_wave);
TWnd TWave_DesktopWnd_New(struct TWave_ *in_wave, struct TScreen_ *in_screen);
void TWave_DesktopWnd_SetUpdateGuindanceProc(struct TWave_ *in_wave, DesktopWndUpdateGuindanceProc in_proc, slim_opaque in_arg);
void TWave_DesktopWnd_UpdateGuindanceProc(struct TWave_ *in_wave, DesktopWndUpdateGuindanceProc *out_proc, slim_opaque *out_arg);

/*       */
/* compo */
/*       */

/* dialog compo */

struct TDialogCompoStyle_ {
	slim_int fBorder;
	slim_int fTitleBorder;
	slim_int fTextMargin[SLIM_EDGES];

	TColor fBackgroundColor;
	TColor fTitleBackgroundColor[2];
	TColor fTitleTextColor[2];
};
typedef struct TDialogCompoStyle_ TDialogCompoStyle;

TWndClass *TWave_DialogCompo_RegisterClass(struct TWave_ *in_wave);
void TWave_DialogCompo_UnregisterClass(struct TWave_ *in_wave);
TDialogCompoStyle *TWave_DialogCompo_ClassStyle(struct TWave_ *in_wave);
TDialogCompoStyle *TWave_DialogCompo_ClassDefaultStyle(struct TWave_ *in_wave);
TWndClassHandle TWave_DialogCompo_ClassHandle(struct TWave_ *in_wave);
TWnd TWave_DialogCompo_New(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen);
TWnd TWave_DialogCompo_NewWithFlag(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen, slim_int in_wndflag_mask, slim_int in_wndflag);
TDialogCompoStyle *TDialogCompo_Style(TWnd self);
TDialogCompoStyle *TDialogCompo_SetStyle(TWnd self, TDialogCompoStyle *in_style);
struct TDialogTemplate_ *TDialogCompo_AttachTemplate(TWnd self, struct TDialogTemplate_ *in_tmpl);
struct TDialogTemplate_ *TDialogCompo_DetachTemplate(TWnd self);
TWnd TWave_DialogCompo_LoadTemplate(struct TWave_ *in_wave, TWnd in_parent, struct TDialogTemplate_ *in_tmpl);
TWnd TWave_DialogCompo_LoadTemplateWithFlag(struct TWave_ *in_wave, TWnd in_parent, struct TDialogTemplate_ *in_tmpl, slim_int in_wndflag_mask, slim_int in_wndflag);
void TWave_DialogCompo_MinSize(struct TWave_ *in_wave, TGUIStyle *in_wndstyle, TDialogCompoStyle *in_style, slim_int *out_width, slim_int *out_height, slim_int *out_title);
void TDialogCompo_AdjustContentRect(TWnd self, TRect *in_r);

/* button compo */

enum {
	WAVE_BUTTONCOMPO_TYPE_PUSH = 0,
	WAVE_BUTTONCOMPO_TYPE_CHECKBOX,
	WAVE_BUTTONCOMPO_TYPE_RADIO,
	WAVE_BUTTONCOMPO_TYPES
};

struct TButtonCompoStyle_ {
	/* common */
	slim_int fMargin[SLIM_EDGES];
	slim_int fBorder;
	slim_int fTextMargin[SLIM_EDGES];

	TColor fSurfaceColor[3];
	TColor fTextColor[2];
	TColor fDisabledTextColor[2];
	union {
		struct { /* push */
			slim_int fDummy;
		} fPush;
		struct { /* checkbox */
			TColor fCheckColor;
		} fCheckbox;
		struct { /* radio */
			slim_int fPadding;
			TColor fCheckColor;
		} fRadio;
	} fStyle;
};
typedef struct TButtonCompoStyle_ TButtonCompoStyle;

enum {
	WAVE_BUTTONCOMPO_STATE_HIGHLIGHT = 0x0001,
	WAVE_BUTTONCOMPO_STATE_FOCUSED = 0x0002,
	WAVE_BUTTONCOMPO_STATE_CHECKED = 0x0004,

	WAVE_BUTTONCOMPO_STATES
};

TWndClass *TWave_ButtonCompo_RegisterClass(struct TWave_ *in_wave);
void TWave_ButtonCompo_UnregisterClass(struct TWave_ *in_wave);
TButtonCompoStyle *TWave_ButtonCompo_ClassStyle(struct TWave_ *in_wave, slim_int in_type);
TButtonCompoStyle *TWave_ButtonCompo_ClassDefaultStyle(struct TWave_ *in_wave, slim_int in_type);
void TWave_ButtonCompo_MinSize(struct TWave_ *in_wave, TGUIStyle *in_guistyle, TButtonCompoStyle *in_style, slim_int in_type, TRect *out_rect, TRect *out_trect);
TWndClassHandle TWave_ButtonCompo_ClassHandle(struct TWave_ *in_wave, slim_int in_type);
TWnd TWave_ButtonCompo_New(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen, slim_int in_type);
TWnd TWave_ButtonCompo_NewWithFlag(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen, slim_int in_type, slim_int in_wndflag_mask, slim_int in_wndflag);
#define TWave_ButtonCompo_NewPush(in_wave, in_parent, bounds, title, titlelen) \
	(TWave_ButtonCompo_New((in_wave), (in_parent), (bounds), (title), (titlelen), WAVE_BUTTONCOMPO_TYPE_PUSH))
#define TWave_ButtonCompo_NewPushWithFlag(in_wave, in_parent, bounds, title, titlelen, in_wndflag_mask,  in_wndflag) \
	(TWave_ButtonCompo_NewWithFlag((in_wave), (in_parent), (bounds), (title), (titlelen), WAVE_BUTTONCOMPO_TYPE_PUSH, (in_wndflag_mask), (in_wndflag)))
#define TWave_ButtonCompo_NewCheckbox(in_wave, in_parent, bounds, title, titlelen) \
	(TWave_ButtonCompo_New((in_wave), (in_parent), (bounds), (title), (titlelen), WAVE_BUTTONCOMPO_TYPE_CHECKBOX))
#define TWave_ButtonCompo_NewCheckboxWithFlag(in_wave, in_parent, bounds, title, titlelen, in_wndflag_mask,  in_wndflag) \
	(TWave_ButtonCompo_NewWithFlag((in_wave), (in_parent), (bounds), (title), (titlelen), WAVE_BUTTONCOMPO_TYPE_CHECKBOX, (in_wndflag_mask), (in_wndflag)))
#define TWave_ButtonCompo_NewRadio(in_wave, in_parent, bounds, title, titlelen) \
	(TWave_ButtonCompo_New((in_wave), (in_parent), (bounds), (title), (titlelen), WAVE_BUTTONCOMPO_TYPE_RADIO))
#define TWave_ButtonCompo_NewRadioWithFlag(in_wave, in_parent, bounds, title, titlelen, in_wndflag_mask,  in_wndflag) \
	(TWave_ButtonCompo_NewWithFlag((in_wave), (in_parent), (bounds), (title), (titlelen), WAVE_BUTTONCOMPO_TYPE_RADIO, (in_wndflag_mask), (in_wndflag)))
TButtonCompoStyle *TButtonCompo_Style(TWnd self);
TButtonCompoStyle *TButtonCompo_SetStyle(TWnd self, TButtonCompoStyle *in_style);
slim_bool TButtonCompo_IsChecked(TWnd self);
void TButtonCompo_SetChecked(TWnd self, slim_bool in_checked);
slim_bool TButtonCompo_ReverseChecked(TWnd self);
slim_int TButtonCompo_State(TWnd self);
slim_int TButtonCompo_Type(TWnd self);

/* list compo */

/* constant for argument of Action Event */
enum {
	WAVE_LISTCOMPO_ACTION_ENTER = 0,
	WAVE_LISTCOMPO_ACTION_EXIT_OK,
	WAVE_LISTCOMPO_ACTION_EXIT_CANCEL,
	WAVE_LISTCOMPO_ACTION_EXIT_FOCUS,
	WAVE_LISTCOMPO_ACTION_EXIT_DISABLE,
	WAVE_LISTCOMPO_ACTION_SELCHANGED,
	WAVE_LISTCOMPO_ACTIONS
};

struct TListCompoStyle_ {
	slim_int fMargin[SLIM_EDGES];
	slim_int fTextMargin[SLIM_EDGES];

	TColor fItemBackgroundColor[8];
	TColor fItemTextColor[8];
};
typedef struct TListCompoStyle_ TListCompoStyle;

#define WAVE_LISTCOMPO_MODE_NONE				0x000
#define	WAVE_LISTCOMPO_MODE_DISABLE_LRKEY		0x001
#define WAVE_LISTCOMPO_MODE_DISABLE_DRAWEMPTY	0x002
#define WAVE_LISTCOMPO_MODE_TRUNCATE_TEXT		0x004

struct TListCompoMode_ {
	slim_int fPageScrollPolicy;
	slim_bool fOnceExitInMultiple;	/* The behavior when there is no key which is equivalent to ESC.(e.g.Jog) */
	slim_bool fCyclicScroll;
	slim_bool fDisableScrollBar;
	slim_bool fEnableTextFolding;
#ifdef WAVE_CONFIG_USE_MARQUEE
	slim_bool fEnableMarquee;
	slim_int fMaxMarqueeCount;
	slim_int fMarqueeFirstDelay;
	slim_int fMarqueeDelay;
#endif
	slim_int fShortCutModifiers;
	slim_int fFlag;
	slim_int fMinLines;
	slim_int fMaxLines;
};
typedef struct TListCompoMode_ TListCompoMode;

/* state flag */
#define WAVE_LISTCOMPO_FOCUSED		0x0001 /* for fStateFlag */
#define WAVE_LISTCOMPO_SELECTING	0x0002
#define WAVE_LISTCOMPO_MULTIPLE	0x0004

/* Item Flags */
#define WAVE_LISTCOMPO_ITEM_SELECTED	0x01
#define	WAVE_LISTCOMPO_ITEM_DISABLED	0x02
#define	WAVE_LISTCOMPO_ITEM_SEPARATOR	0x04
#define	WAVE_LISTCOMPO_ITEM_IMAGE_RIGHT	0x08
#define WAVE_LISTCOMPO_ITEM_IMAGE_TOP	0x10
#define WAVE_LISTCOMPO_ITEM_IMAGE_BOTTOM	0x20
#define WAVE_LISTCOMPO_ITEM_IMAGE_CENTER (WAVE_LISTCOMPO_ITEM_IMAGE_TOP | WAVE_LISTCOMPO_ITEM_IMAGE_BOTTOM)
#define WAVE_LISTCOMPO_ITEM_RTL			0x0100
#define	WAVE_LISTCOMPO_ITEM_FOLDED_ITEM	0x8000
#define WAVE_LISTCOMPO_ITEM_INDENT_MASK	0xffff0000
#define	WAVE_LISTCOMPO_ITEM_INDENT(flag) (((flag) & WAVE_LISTCOMPO_ITEM_INDENT_MASK) >> 16)
#define	WAVE_LISTCOMPO_ITEM_SETINDENT(flag,v) (((flag) & 0xffff) | ((v) << 16))

/* constant for fPageScrollPolicy */
enum {
	WAVE_LISTCOMPO_PAGESCROLL_FULL0 = 1,	/* one page - one line */
	WAVE_LISTCOMPO_PAGESCROLL_FULL1 = 2,	/* just one page */
	WAVE_LISTCOMPO_PAGESCROLL_HALF = 4,		/* 1/2 page */

	WAVE_LISTCOMPO_PAGESCROLL_SAVE_CARET_OFFSET = 0x1000000	/* keep caret offset in page after page scroll. */
};

TWndClass *TWave_ListCompo_RegisterClass(struct TWave_ *in_wave);
void TWave_ListCompo_UnregisterClass(struct TWave_ *in_wave);
TListCompoStyle *TWave_ListCompo_ClassStyle(struct TWave_ *in_wave);
TListCompoStyle *TWave_ListCompo_ClassDefaultStyle(struct TWave_ *in_wave);
TListCompoMode *TWave_ListCompo_ClassMode(struct TWave_ *in_wave);
void TWave_ListCompo_MinSize(struct TWave_ *in_wave, TGUIStyle *in_wndstyle, TListCompoStyle *in_compostyle, TListCompoMode *in_compomode, slim_int *out_width, slim_int *out_height,
		slim_int *out_rowheight);
TWndClassHandle TWave_ListCompo_ClassHandle(struct TWave_ *in_wave);
TWnd TWave_ListCompo_New(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds);
TWnd TWave_ListCompo_NewWithFlag(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_wndflag_mask, slim_int in_wndflag);
TListCompoStyle *TListCompo_Style(TWnd self);
TListCompoStyle *TListCompo_SetStyle(TWnd self, TListCompoStyle *in_style);
TListCompoMode *TListCompo_Mode(TWnd self);
TListCompoMode *TListCompo_SetMode(TWnd self, TListCompoMode *in_mode);
slim_int TListCompo_Items(TWnd self);
slim_bool TListCompo_AddItem(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_index);
slim_bool TListCompo_AddItemWithFlag(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_index, slim_int in_flag);
#define TListCompo_PrependItem(self, s, len) (TListCompo_AddItem((self), (s), (len), 0))
#define TListCompo_PrependItemWithFlag(self, s, len, flag) (TListCompo_AddItemWithFlag((self), (s), (len), 0, flag))
#define TListCompo_AppendItem(self, s, len) (TListCompo_AddItem((self), (s), (len), -1))
#define TListCompo_AppendItemWithFlag(self, s, len, flag) (TListCompo_AddItemWithFlag((self), (s), (len), -1, flag))
void TListCompo_DeleteItem(TWnd self, slim_int in_index);
slim_bool TListCompo_ReplaceItemText(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_index);
TString TListCompo_ItemText(TWnd self, slim_int in_index);
slim_int TListCompo_TopIndex(TWnd self);
void TListCompo_SetTopIndex(TWnd self, slim_int in_index);
void TListCompo_SetCaretIndex(TWnd self, slim_int in_index);
slim_int TListCompo_CurrentSelectedItemIndex(TWnd self);
void TListCompo_SetCurrentSelectedItem(TWnd self, slim_int in_index);
slim_bool TListCompo_IsSelectedItem(TWnd self, slim_int in_index);
void TListCompo_SetItemSelected(TWnd self, slim_bool in_selected, slim_int in_index);
void TListCompo_SetSelecting(TWnd self, slim_bool in_selecting);
slim_bool TListCompo_IsSelecting(TWnd self);
void TListCompo_SetMultiple(TWnd self, slim_bool in_multiple);
slim_bool TListCompo_IsMultiple(TWnd self);
void TListCompo_SetImageSize(TWnd self, slim_int in_width, slim_int in_height);
void TListCompo_ImageSize(TWnd self, slim_int *out_width, slim_int *out_height);
slim_int TListCompo_ItemIndexByPosition(TWnd self, slim_int in_x, slim_int in_y);
void TListCompo_SetItemFlag(TWnd self, slim_int in_index, slim_int in_flag);
slim_int TListCompo_ItemFlag(TWnd self, slim_int in_index);
#define TListCompo_SetItemIndent(self, idx, indent) TListCompo_SetItemFlag(self, idx, WAVE_LISTCOMPO_ITEM_SETINDENT(TListCompo_ItemFlag(self, idx), indent))
#define TListCompo_ItemIndent(self, idx) WAVE_LISTCOMPO_ITEM_INDENT(TListCompo_ItemFlag(self, idx))
void TListCompo_SetItemImage(TWnd self, slim_int in_index, TWWWPixelMap *in_image);
TWWWPixelMap *TListCompo_ItemImage(TWnd self, slim_int in_index);
#define	TListCompo_IsItemEnabled(self, idx) ((TListCompo_ItemFlag((self), (idx)) & WAVE_LISTCOMPO_ITEM_DISABLED) ? slim_false : slim_true)
#define	TListCompo_EnableItem(self, idx, flag) (TListCompo_SetItemFlag((self), (idx), ((TListCompo_ItemFlag((self), (idx)) & ~WAVE_LISTCOMPO_ITEM_DISABLED) | ((flag) ? 0 : WAVE_LISTCOMPO_ITEM_DISABLED))))
void TListCompo_SetItemData(TWnd self, slim_int in_index, slim_opaque in_data);
slim_opaque TListCompo_ItemData(TWnd self, slim_int in_index);
slim_int TListCompo_ItemHeight(TWnd self);
slim_int TListCompo_MaxRows(TWnd self);
slim_int TListCompo_State(TWnd self);
slim_int TListCompo_Rows(TWnd self);
#ifdef WAVE_CONFIG_USE_MARQUEE
slim_bool TListCompo_StartMarquee(TWnd self, slim_int in_init_delay, slim_int in_delay);
slim_bool TListCompo_EndMarquee(TWnd self);
slim_bool TListCompo_MarqueeInfo(TWnd self, slim_int *out_index, slim_int *out_offset);
slim_int TListCompo_NeedMarquee(TWnd self);
void TListCompo_AdjustScrollPos(TWnd self);
#endif
slim_int TListCompo_ItemHeightByIndex(TWnd self, slim_int in_index);
slim_bool TListCompo_ItemRect(TWnd self, slim_int in_index, TRect *out_r);
TString TListCompo_LineInfo(TWnd self, slim_int in_index, slim_int in_line, slim_offlen *out_offlen);
slim_int TListCompo_CaretIndex(TWnd self);
void TListCompo_SetTopRow(TWnd self, slim_int in_row);
slim_int TListCompo_TopRow(TWnd self);
/* choice compo */

/* constant for argument of Action Event */
enum {
	WAVE_CHOICECOMPO_ACTION_ENTER = 0,
	WAVE_CHOICECOMPO_ACTION_EXIT_OK,
	WAVE_CHOICECOMPO_ACTION_EXIT_CANCEL,
	WAVE_CHOICECOMPO_ACTION_EXIT_FOCUS,
	WAVE_CHOICECOMPO_ACTION_EXIT_DISABLE,
	WAVE_CHOICECOMPO_ACTION_SELCHANGED,
	WAVE_CHOICECOMPO_ACTIONS
};

#define WAVE_CHOICECOMPO_HIGHLIGHT	0x0001 /* for fStateFlag */
#define WAVE_CHOICECOMPO_FOCUSED	0x0002
#define WAVE_CHOICECOMPO_ENTERDROP	0x0004

struct TChoiceCompoStyle_ {
	TListCompoStyle fDropDownListStyle;
	slim_int fMargin[SLIM_EDGES];
	slim_int fTextMargin[SLIM_EDGES];

	TColor fSurfaceColor[3];
	TColor fTextColor[3];
	slim_int fButtonWidth;
	slim_int fMaxDisplayedItems; /* must not be less than 1. */
};
typedef struct TChoiceCompoStyle_ TChoiceCompoStyle;

struct TChoiceCompoMode_ {
	TListCompoMode fDropDownListMode;
	slim_bool fDisableScrollBar;
	slim_int fDropDownMode;
};
typedef struct TChoiceCompoMode_ TChoiceCompoMode;

TWndClass *TWave_ChoiceCompo_RegisterClass(struct TWave_ *in_wave);
void TWave_ChoiceCompo_UnregisterClass(struct TWave_ *in_wave);
TChoiceCompoStyle *TWave_ChoiceCompo_ClassStyle(struct TWave_ *in_wave);
TChoiceCompoStyle *TWave_ChoiceCompo_ClassDefaultStyle(struct TWave_ *in_wave);
TChoiceCompoMode *TWave_ChoiceCompo_ClassMode(struct TWave_ *in_wave);
void TWave_ChoiceCompo_MinSize(struct TWave_ *in_wave, TGUIStyle *in_wndstyle, TChoiceCompoStyle *in_compostyle, TChoiceCompoMode *in_compomode, slim_int *out_width, slim_int *out_height);
TWndClassHandle TWave_ChoiceCompo_ClassHandle(struct TWave_ *in_wave);
TWnd TWave_ChoiceCompo_New(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds);
TWnd TWave_ChoiceCompo_NewWithFlag(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_wndflag_mask, slim_int in_wndflag);
TChoiceCompoStyle *TChoiceCompo_Style(TWnd self);
TChoiceCompoStyle *TChoiceCompo_SetStyle(TWnd self, TChoiceCompoStyle *in_style);
TChoiceCompoMode *TChoiceCompo_Mode(TWnd self);
TChoiceCompoMode *TChoiceCompo_SetMode(TWnd self, TChoiceCompoMode *in_mode);
slim_int TChoiceCompo_Items(TWnd self);
slim_bool TChoiceCompo_AddItem(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_index);
slim_bool TChoiceCompo_AddItemWithFlag(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_index, slim_int in_flag);
#define TChoiceCompo_PrependItem(self, s, len) (TChoiceCompo_AddItem((self), (s), (len), 0))
#define TChoiceCompo_PrependItemWithFlag(self, s, len, flag) (TChoiceCompo_AddItemWithFlag((self), (s), (len), 0, flag))
#define TChoiceCompo_AppendItem(self, s, len) (TChoiceCompo_AddItem((self), (s), (len), -1))
#define TChoiceCompo_AppendItemWithFlag(self, s, len, flag) (TChoiceCompo_AddItemWithFlag((self), (s), (len), -1, flag))
void TChoiceCompo_DeleteItem(TWnd self, slim_int in_index);
slim_bool TChoiceCompo_ReplaceItemText(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_index);
TString TChoiceCompo_ItemText(TWnd self, slim_int in_index);
slim_int TChoiceCompo_CurrentSelectedItemIndex(TWnd self);
void TChoiceCompo_SetCurrentSelectedItem(TWnd self, slim_int in_index);
slim_bool TChoiceCompo_IsSelectedItem(TWnd self, slim_int in_index);
void TChoiceCompo_SetItemSelected(TWnd self, slim_bool in_selected, slim_int in_index);
void TChoiceCompo_SetMultiple(TWnd self, slim_bool in_multiple);
void TChoiceCompo_EnableItem(TWnd self, slim_int in_index, slim_bool in_enable);
slim_bool TChoiceCompo_IsItemEnabled(TWnd self, slim_int in_index);
slim_bool TChoiceCompo_IsMultiple(TWnd self);
slim_int TChoiceCompo_State(TWnd self);
void TChoiceCompo_DropDownBoundRect(TWnd self, TRect *out_r);
slim_bool TChoiceCompo_SetDropDownBoundRect(TWnd self, TRect *in_r);
TWnd TChoiceCompo_DropDownList(TWnd self);
void TChoiceCompo_EnterDropDown(TWnd self);
#define TChoiceCompo_IsEnterDropDown(self)	(TChoiceCompo_State((self)) & WAVE_CHOICECOMPO_ENTERDROP)

/* label compo */

enum {
	WAVE_LABELCOMPO_HALIGN_LEFT = 0,
	WAVE_LABELCOMPO_HALIGN_CENTER,
	WAVE_LABELCOMPO_HALIGN_RIGHT,
	WAVE_LABELCOMPO_HALIGNS
};
enum {
	WAVE_LABELCOMPO_VALIGN_TOP = 0,
	WAVE_LABELCOMPO_VALIGN_MIDDLE,
	WAVE_LABELCOMPO_VALIGN_BOTTOM,
	WAVE_LABELCOMPO_VALIGNS
};

struct TLabelCompoStyle_ {
	slim_int fMargin[SLIM_EDGES];
	slim_int fTextMargin[SLIM_EDGES];

	TColor fTextColor;
};
typedef struct TLabelCompoStyle_ TLabelCompoStyle;

struct TLabelCompoMode_ {
	slim_int fHAlign;
	slim_int fVAlign;
};
typedef struct TLabelCompoMode_ TLabelCompoMode;

TWndClass *TWave_LabelCompo_RegisterClass(struct TWave_ *in_wave);
void TWave_LabelCompo_UnregisterClass(struct TWave_ *in_wave);
TLabelCompoStyle *TWave_LabelCompo_ClassStyle(struct TWave_ *in_wave);
TLabelCompoStyle *TWave_LabelCompo_ClassDefaultStyle(struct TWave_ *in_wave);
TLabelCompoMode *TWave_LabelCompo_ClassMode(struct TWave_ *in_wave);
TWndClassHandle TWave_LabelCompo_ClassHandle(struct TWave_ *in_wave);
TWnd TWave_LabelCompo_New(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen);
TWnd TWave_LabelCompo_NewWithFlag(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen, slim_int in_wndflag_mask, slim_int in_wndflag);
TLabelCompoStyle *TLabelCompo_Style(TWnd self);
TLabelCompoStyle *TLabelCompo_SetStyle(TWnd self, TLabelCompoStyle *in_style);
TLabelCompoMode *TLabelCompo_Mode(TWnd self);
TLabelCompoMode *TLabelCompo_SetMode(TWnd self, TLabelCompoMode *in_mode);

/* static compo */

enum {
	WAVE_STATICCOMPO_TYPE_FILLRECT,
	WAVE_STATICCOMPO_TYPE_FRAMERECT,
	WAVE_STATICCOMPO_TYPE_FRAME3DRECT,
	WAVE_STATICCOMPO_TYPE_ETCHEDRECT,
	WAVE_STATICCOMPO_TYPE_BITMAP,
	WAVE_STATICCOMPO_TYPE_BITMAP_HANDLE,

	WAVE_STATICCOMOP_TYPES
};

struct TStaticCompoStyle_ {
	TColor fForegroundColor;
};
typedef struct TStaticCompoStyle_ TStaticCompoStyle;

TWndClass *TWave_StaticCompo_RegisterClass(struct TWave_ *in_wave);
void TWave_StaticCompo_UnregisterClass(struct TWave_ *in_wave);
TStaticCompoStyle *TWave_StaticCompo_ClassStyle(struct TWave_ *in_wave);
TStaticCompoStyle *TWave_StaticCompo_ClassDefaultStyle(struct TWave_ *in_wave);
TWndClassHandle TWave_StaticCompo_ClassHandle(struct TWave_ *in_wave);
TWnd TWave_StaticCompo_New(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_type, slim_opaque in_param);
TWnd TWave_StaticCompo_NewWithFlag(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_type, slim_opaque in_param, slim_int in_wndflag_mask, slim_int in_wndflag);
slim_opaque TStaticCompo_Param(TWnd self, slim_int *out_type);
void TStaticCompo_SetParam(TWnd self, slim_int in_type, slim_opaque in_param);
TStaticCompoStyle *TStaticCompo_Style(TWnd self);
TStaticCompoStyle *TStaticCompo_SetStyle(TWnd self, TStaticCompoStyle *in_style);

/* progress compo */

struct TProgressCompoStyle_ {
	slim_int fMargin[SLIM_EDGES];

	TColor fBarColor[2];
	TColor fTextColor[2];
};
typedef struct TProgressCompoStyle_ TProgressCompoStyle;

TWndClass *TWave_ProgressCompo_RegisterClass(struct TWave_ *in_wave);
void TWave_ProgressCompo_UnregisterClass(struct TWave_ *in_wave);
TProgressCompoStyle *TWave_ProgressCompo_ClassStyle(struct TWave_ *in_wave);
TProgressCompoStyle *TWave_ProgressCompo_ClassDefaultStyle(struct TWave_ *in_wave);
TWndClassHandle TWave_ProgressCompo_ClassHandle(struct TWave_ *in_wave);
TWnd TWave_ProgressCompo_New(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen);
TWnd TWave_ProgressCompo_NewWithFlag(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen, slim_int in_wndflag_mask, slim_int in_wndflag);
TProgressCompoStyle *TProgressCompo_Style(TWnd self);
TProgressCompoStyle *TProgressCompo_SetStyle(TWnd self, TProgressCompoStyle *in_style);
void TProgressCompo_SetRange(TWnd self, slim_int in_min, slim_int in_max);
void TProgressCompo_SetPos(TWnd self, slim_int in_pos);
void TProgressCompo_RangePos(TWnd self, slim_int *out_min, slim_int *out_max, slim_int *out_pos);

/* textbox compo */

#define WAVE_TEXTBOXCOMPO_TYPE_AREA SLIM_TEXTBOX_TYPE_AREA
#define WAVE_TEXTBOXCOMPO_TYPE_FIELD SLIM_TEXTBOX_TYPE_FIELD

#define WAVE_TEXT_ATTRIBUTE_DEFAULT		SLIM_TEXTBOX_ATTR_DEFAULT
#define WAVE_TEXT_ATTRIBUTE_ANON		SLIM_TEXTBOX_ATTR_ANON
#define WAVE_TEXT_ATTRIBUTE_STYLE_MASK	SLIM_TEXTBOX_ATTR_STYLE_MASK
#define WAVE_TEXT_ATTRIBUTE_COLOR_MASK	SLIM_TEXTBOX_ATTR_COLOR_MASK
#define WAVE_TEXT_ATTRIBUTE_NOMASK		SLIM_TEXTBOX_ATTR_NOMASK
#define WAVE_TEXT_ATTRIBUTE_ALLMASK		SLIM_TEXTBOX_ATTR_ANON

#define WAVE_TEXT_ATTRIBUTE_NONE		SLIM_TEXTBOX_ATTR_STYLE_NONE
#define WAVE_TEXT_ATTRIBUTE_UNDERLINE	SLIM_TEXTBOX_ATTR_STYLE_UNDERLINE
#define WAVE_TEXT_ATTRIBUTE_STRIKEOUT	SLIM_TEXTBOX_ATTR_STYLE_STRIKEOUT
#define WAVE_TEXT_ATTRIBUTE_BOLD		SLIM_TEXTBOX_ATTR_STYLE_BOLD
#define WAVE_TEXT_ATTRIBUTE_ITALIC		SLIM_TEXTBOX_ATTR_STYLE_ITALIC

#define WAVE_TEXT_ATTRIBUTE(color, style)	SLIM_TEXTBOX_ATTR(color, style)
#define	WAVE_TEXT_ATTRIBUTE_ATTR(a)			SLIM_TEXTBOX_ATTR_STYLE(a)
#define	WAVE_TEXT_ATTRIBUTE_COLOR(a)		SLIM_TEXTBOX_ATTR_COLOR(a)

/* constant for argument of Action Event */
enum {
	WAVE_TEXTBOXCOMPO_ACTION_ENTER = 0,
	WAVE_TEXTBOXCOMPO_ACTION_EXIT,

	WAVE_TEXTBOXCOMPO_ACTIONS
};

/* constant for flag of WAVE_TEXTBOXCOMPO_ACTION_EXIT */
enum {
	WAVE_TEXTBOXCOMPO_EXITFLAG_CANCEL = 0,
	WAVE_TEXTBOXCOMPO_EXITFLAG_OK = 1,

	WAVE_TEXTBOXCOMPO_EXITFLAGS
};

/* Textbox Format Restriction */
enum {
	WAVE_TEXTBOXCOMPO_FORMAT_NONE,
	WAVE_TEXTBOXCOMPO_FORMAT_INTEGER,
	WAVE_TEXTBOXCOMPO_FORMAT_STRING,

	WAVE_TEXTBOXCOMPO_FORMAT_EXTENDED = 0x10000000
};

#define WAVE_TEXTBOXCOMPO_DIRECTION_LEFT	SLIM_TEXTBOX_DIRECTION_LEFT
#define WAVE_TEXTBOXCOMPO_DIRECTION_RIGHT	SLIM_TEXTBOX_DIRECTION_RIGHT

struct TTextBoxCompoStyle_ {
	slim_int fMargin[SLIM_EDGES];
	slim_int fBorder;
	slim_int fTextMargin[SLIM_EDGES];
	slim_int fLineSkip;

	TColor fBorderColor;
	TColor fCaretColor;
	TColor fFocusedCaretColor;

	TColor fBackgroundColor;
	TColor fReverseBackgroundColor;
	TColor fFocusedBackgroundColor;
	TColor fFocusedReverseBackgroundColor;

	TColor fTextColor;
	TColor fReverseTextColor;
	TColor fFocusedTextColor;
	TColor fFocusedReverseTextColor;
};
typedef struct TTextBoxCompoStyle_ TTextBoxCompoStyle;

typedef slim_bool (*TextBoxIMEStartProc)(TWnd self, slim_opaque in_arg);
typedef void (*TextBoxIMEAbortProc)(TWnd self, slim_opaque in_arg);

struct TTextBoxCompoMode_ {
	slim_int fEchoChar;
	slim_bool (*fKeyboardProc)(TWnd self);
	slim_bool fNoHideVScrollBar;
	TextBoxIMEStartProc fIMEStartProc;
	TextBoxIMEAbortProc fIMEAbortProc;
	slim_opaque fIMEArg;
};
typedef struct TTextBoxCompoMode_ TTextBoxCompoMode;

TWndClass *TWave_TextBoxCompo_RegisterClass(struct TWave_ *in_wave);
void TWave_TextBoxCompo_UnregisterClass(struct TWave_ *in_wave);
TTextBoxCompoStyle *TWave_TextBoxCompo_ClassStyle(struct TWave_ *in_wave);
TTextBoxCompoStyle *TWave_TextBoxCompo_ClassDefaultStyle(struct TWave_ *in_wave);
TTextBoxCompoMode *TWave_TextBoxCompo_ClassMode(struct TWave_ *in_wave);
TWndClassHandle TWave_TextBoxCompo_ClassHandle(struct TWave_ *in_wave);
TWnd TWave_TextBoxCompo_New(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_type);
TWnd TWave_TextBoxCompo_NewWithFlag(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_type, slim_int in_wndflag_mask, slim_int in_wndflag);
#define TWave_TextBoxCompo_NewArea(in_wave, in_parent, in_bounds) TWave_TextBoxCompo_New((in_wave), (in_parent), (in_bounds), WAVE_TEXTBOXCOMPO_TYPE_AREA)
#define TWave_TextBoxCompo_NewAreaWithFlag(in_wave, in_parent, in_bounds, in_wndflag_mask,  in_wndflag) \
	TWave_TextBoxCompo_NewWithFlag((in_wave), (in_parent), (in_bounds), WAVE_TEXTBOXCOMPO_TYPE_AREA, (in_wndflag_mask), (in_wndflag))
#define TWave_TextBoxCompo_NewField(in_wave, in_parent, in_bounds) TWave_TextBoxCompo_New((in_wave), (in_parent), (in_bounds), WAVE_TEXTBOXCOMPO_TYPE_FIELD)
#define TWave_TextBoxCompo_NewFieldWithFlag(in_wave, in_parent, in_bounds, in_wndflag_mask,  in_wndflag) \
	TWave_TextBoxCompo_NewWithFlag((in_wave), (in_parent), (in_bounds), WAVE_TEXTBOXCOMPO_TYPE_FIELD, (in_wndflag_mask), (in_wndflag))
TTextBoxCompoStyle *TTextBoxCompo_Style(TWnd self);
TTextBoxCompoStyle *TTextBoxCompo_SetStyle(TWnd self, TTextBoxCompoStyle *in_style);
TTextBoxCompoMode *TTextBoxCompo_Mode(TWnd self);
TTextBoxCompoMode *TTextBoxCompo_SetMode(TWnd self, TTextBoxCompoMode *in_mode);
void TWave_TextBoxCompo_SetKeyboardProc(struct TWave_ *in_wave, slim_bool (*in_callback)(TWnd self));
void TWave_TextBoxCompo_SetIMEProc(struct TWave_ *in_wave, TextBoxIMEStartProc in_start_proc, TextBoxIMEAbortProc in_abort_proc, slim_opaque in_ime_arg);
void TWave_TextBoxCompo_MinSize(struct TWave_ *in_wave, TGUIStyle *in_wndstyle, TTextBoxCompoStyle *in_style, slim_int *out_width, slim_int *out_height, slim_int *out_line_height, slim_int *out_line_skip);

void TTextBoxCompo_SetRect(TWnd self, TRect *in_rect);
void TTextBoxCompo_SetSS(TWnd self, slim_char *in_s, slim_int in_len);
void TTextBoxCompo_SetCS(TWnd self, slim_char *in_s);
void TTextBoxCompo_SetTS(TWnd self, TString in_s);
void TTextBoxCompo_SetFS(TWnd self, TFixedString in_s);
TString TTextBoxCompo_TString(TWnd self);
TString TTextBoxCompo_TStringSubstr(TWnd self, slim_int in_pos, slim_int in_len);
slim_int TTextBoxCompo_Length(TWnd self);

void TTextBoxCompo_SetLimitLength(TWnd self, slim_int in_len);
slim_int TTextBoxCompo_LimitLength(TWnd self);
void TTextBoxCompo_SetLimitLines(TWnd self, slim_int in_lines);
slim_int TTextBoxCompo_LimitLines(TWnd self);
void TTextBoxCompo_SetReadOnly(TWnd self, slim_bool in_flag);
slim_bool TTextBoxCompo_IsReadOnly(TWnd self);
void TTextBoxCompo_InvalAll(TWnd self);
void TTextBoxCompo_PasswordStyle(TWnd self, slim_bool in_flag);
slim_bool TTextBoxCompo_IsPasswordStyle(TWnd self);
slim_int TTextBoxCompo_Type(TWnd self);
slim_bool TTextBoxCompo_IsEditing(TWnd self);
slim_bool TTextBoxCompo_EnterEdit(TWnd self, slim_bool in_enter, slim_int in_flag);
void TTextBoxCompo_AbortIME(TWnd self);
slim_bool TTextBoxCompo_InsertTS(TWnd self, TString in_str);
slim_bool TTextBoxCompo_InsertSS(TWnd self, slim_char *in_str, slim_int in_len);
slim_bool TTextBoxCompo_ReplaceTS(TWnd self, slim_int in_pos, slim_int in_len, TString in_str);
slim_bool TTextBoxCompo_ReplaceSS(TWnd self, slim_int in_pos, slim_int in_len, slim_char *in_str, slim_int in_strlen);
slim_bool TTextBoxCompo_SetSelectedRange(TWnd self, slim_int in_start, slim_int in_len, slim_int in_caret_dir);
slim_bool TTextBoxCompo_SelectedRange(TWnd self, slim_int *out_start, slim_int *out_len, slim_int *out_caret_dir);

slim_bool TTextBoxCompo_Attribute(TWnd self, TColor *out_color, slim_int *out_attr);
slim_bool TTextBoxCompo_SetAttribute(TWnd self, TColor in_color, slim_int in_attr);
slim_bool TTextBoxCompo_TextAttribute(TWnd self, slim_int in_pos, TColor *out_color, slim_int *out_attr, slim_int *out_start, slim_int *out_len);
slim_bool TTextBoxCompo_SetTextAttribute(TWnd self, slim_int in_start, slim_int in_length, TColor in_color, slim_int in_attr);
slim_bool TTextBoxCompo_SelectableRange(TWnd self, slim_int *out_start, slim_int *out_len);
slim_bool TTextBoxCompo_SetSelectableRange(TWnd self, slim_int in_start, slim_int in_len);
slim_bool TTextBoxCompo_FormatRestriction(TWnd self, slim_int *out_restriction_type, slim_opaque *out_arg);
slim_bool TTextBoxCompo_SetFormatRestriction(TWnd self, slim_int in_restriction_type, slim_opaque in_arg);
slim_bool TTextBoxCompo_SetIgnoreLF(TWnd self, slim_bool in_flag);
slim_bool TTextBoxCompo_IsIgnoreLF(TWnd self);
slim_bool TTextBoxCompo_SetAlwaysShowCaret(TWnd self, slim_bool in_flag);
slim_bool TTextBoxCompo_IsAlwaysShowCaret(TWnd self);
slim_bool TTextBoxCompo_IsNoLoseEditing(TWnd self);
slim_bool TTextBoxCompo_SetNoLoseEditing(TWnd self, slim_bool in_nolose);
void      TTextBoxCompo_SetAutoCropString(TWnd self, slim_bool in_enable);
slim_bool TTextBoxCompo_IsAutoCropString(TWnd self);

/* TabWindow compo */

struct TTabCompoStyle_ {
	TColor fFrameColor;
	TColor fTabBackgroundColor;
	TColor fTabColor[3];			/* 0: normal  1: active  2: focus */
	TColor fCaptionColor[3];		/* 0: normal  1: active  2: focus */
	TColor fTabBorderColor;

	slim_int fMargin[4];			/* left/top/right/bottom */
	slim_int fTabMargin[5];			/* left/top/right/bottom/inter-tab */
	slim_int fTabChildMargin[4];	/* left/top/right/bottom */
	slim_int fTabBorder;

	slim_int fFirstTabOffset;
	slim_int fMinTabWidth;
	slim_int fMaxTabWidth;
};
typedef struct TTabCompoStyle_ TTabCompoStyle;

/* TabCompo Event Extensions */
enum {
	/* for TTabCompo */
	TABCOMPO_EVENT_LAYOUT = SLIM_EVENTBASE_EXTEND,
	/* for TTabChildCompo */
	TABCOMPO_EVENT_PAGE_ACTIVATE,
	TABCOMPO_EVENT_PAGE_DEACTIVATE
};
/* slim_bool xxx_HandleLayout(TWnd self, slim_int in_flag, TEvent *in_event) */
#define HANDLE_TABCOMPO_EVENT_LAYOUT(self, event, proc) \
	(proc)((self), (slim_int)(event)->fArg, (event))
/* slim_bool xxx_HandlePageActivate(TWnd self, TEvent *in_event) */
#define HANDLE_TABCOMPO_EVENT_PAGE_ACTIVATE(self, event, proc) \
	(proc)((self), (event))
/* slim_bool xxx_HandlePageDeactivate(TWnd self, TEvent *in_event) */
#define HANDLE_TABCOMPO_EVENT_PAGE_DEACTIVATE(self, event, proc) \
	(proc)((self), (event))

/* TTabCompo_Layout() flags */
enum {
	WAVE_TABCOMPO_FLAG_BOTTOM_TAB = 1,	/* tab pos: 0->top, 1->bottom */
	WAVE_TABCOMPO_FLAG_RIGHT_TAB = 2,		/* tab pos: 0->left, 1->right */

	WAVE_TABCOMPO_FLAG_AUTOHIDE_TAB = 4,

	TABCOMPO_FLAGS
};

TWndClass *TWave_TabCompo_RegisterClass(struct TWave_ *in_wave);
void TWave_TabCompo_UnregisterClass(struct TWave_ *in_wave);
TTabCompoStyle *TWave_TabCompo_ClassStyle(struct TWave_ *in_wave);
TTabCompoStyle *TWave_TabCompo_ClassDefaultStyle(struct TWave_ *in_wave);
TTabCompoStyle *TTabCompo_Style(TWnd self);
TTabCompoStyle *TTabCompo_SetStyle(TWnd self, TTabCompoStyle *in_style);
TWndClassHandle TWave_TabCompo_ClassHandle(struct TWave_ *in_wave);
TWndClassHandle TWave_TabChildCompo_ClassHandle(struct TWave_ *in_wave);
TWnd TWave_TabCompo_New(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bouonds);
TWnd TWave_TabCompo_NewWithFlag(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_wndflag_mask, slim_int in_wndflag);
slim_bool TTabCompo_IsTabShowing(TWnd self);
slim_int TTabCompo_TabChild_NewNth(TWnd self, TWnd *out_wnd, slim_int in_n);
#define TTabCompo_TabChild_New(self, wnd) TTabCompo_TabChild_NewNth((self), (wnd), -1)
slim_bool TTabCompo_TabChild_Replace(TWnd self, slim_int in_index, TWnd in_wnd);
slim_bool TTabCompo_TabChild_Delete(TWnd self, TWnd in_child);
slim_bool TTabCompo_TabChild_DeleteNth(TWnd self, slim_int in_n);
TWnd TTabCompo_TabChild_Nth(TWnd self, slim_int in_n);
slim_bool TTabCompo_TabChild_ActivateNth(TWnd self, slim_int in_no);
slim_int TTabCompo_TabChild_Active(TWnd self, TWnd *out_child);
slim_int TTabCompo_TabChildren(TWnd self);
slim_bool TTabCompo_Layout(TWnd self, slim_int in_flag);
slim_int TTabCompo_LayoutFlag(TWnd self);

/* menu compo */
/* constant for argument of Action Event */
enum {
	WAVE_MENUCOMPO_SUB_ENTER = 100,
	WAVE_MENUCOMPO_SUB_EXIT_OK,
	WAVE_MENUCOMPO_SUB_EXIT_CANCEL,
	WAVE_MENUCOMPO_SUB_EXIT_FOCUS,
	WAVE_MENUCOMPO_SUB_EXIT_DISABLE,
	WAVE_MENUCOMPO_ACTIONS
};

enum {
	WAVE_MENUCOMPO_FLAG_LAYOUT_AUTOMATICALIGN = 1,
	WAVE_MENUCOMPO_FLAG_LAYOUT_RIGHTALIGN = 2,
	WAVE_MENUCOMPO_FLAG_LAYOUT_BOTTOMALIGN = 4,

	WAVE_MENUCOMPO_FLAG_NOAUTOSCROLL = 0x00010000,
	WAVE_MENUCOMPO_FLAG_NOCANCELLATION = 0x00020000,
	WAVE_MENUCOMPO_FLAG_PERSISTENT = 0x00040000,

	WAVE_MENUCOMPO_FLAGS
};

enum {
	WAVE_MENUCOMPO_SCROLLBAR_STYLE_GENERIC,
	WAVE_MENUCOMPO_SCROLLBAR_STYLE_WINDOWS,

	WAVE_MENUCOMPO_SCROLLBAR_STYLES
};

struct TMenuItem_ {
	slim_int fID;
	slim_int fDisabled;
	slim_char *fCaption;
	struct TMenuTemplate_ *fSubMenu;
};
typedef struct TMenuItem_ TMenuItem;


#define MENU_STYLE_DATA_CNT			6
#define	MENU_TEMPLATE_HAVE_STYLE	1			/* have style info */
#define MENU_TEMPLATE_HAVE_TITLE	2			/* have catption info */
#define MENU_TEMPLATE_HAVE_PARENT	4			/* have parent info */		

struct TMenuTemplate_ {
  slim_int fFlag ;
  slim_int fSkinID ;
  slim_int fNumItems;
  TMenuItem *fItems;
  slim_int fStyle[MENU_STYLE_DATA_CNT];
  slim_char *fCaption;						/* reserved */
  struct TMenuTemplate_ *fParentID;						/* parent menu ID (-1 means that the menu is root menu) */
};
typedef struct TMenuTemplate_ TMenuTemplate;


struct TMenuCompoStyle_ {
	TListCompoStyle fListCompoStyle;
	TColor fFrameColor;
};
typedef struct TMenuCompoStyle_ TMenuCompoStyle;

struct TMenuCompoMode_ {
	TListCompoMode fListCompoMode;
	slim_int fScrollBarStyle;
	slim_bool fDisableCheckMark;
};
typedef struct TMenuCompoMode_ TMenuCompoMode;

TWndClass *TWave_MenuCompo_RegisterClass(struct TWave_ *in_wave);
void TWave_MenuCompo_UnregisterClass(struct TWave_ *in_wave);
TMenuCompoStyle *TWave_MenuCompo_ClassStyle(struct TWave_ *in_wave);
TMenuCompoStyle *TWave_MenuCompo_ClassDefaultStyle(struct TWave_ *in_wave);
TMenuCompoMode *TWave_MenuCompo_ClassMode(struct TWave_ *in_wave);
TWndClassHandle TWave_MenuCompo_ClassHandle(struct TWave_ *in_wave);
void TWave_MenuCompo_MinSize(struct TWave_ *in_wave, TGUIStyle *in_wndstyle, TMenuCompoStyle *in_compostyle, slim_int *out_width, slim_int *out_height, slim_int *out_itemheight);
TWnd TWave_MenuCompo_New(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds);
TWnd TWave_MenuCompo_NewWithFlag(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_wndflag_mask, slim_int in_wndflag);
TWnd TWave_MenuCompo_LoadTemplate(struct TWave_ *in_wave, TWnd in_listener, TMenuTemplate *in_templ);
TWnd TWave_MenuCompo_LoadTemplateWithFlag(struct TWave_ *in_wave, TWnd in_listener, TMenuTemplate *in_templ, slim_int in_wndflag_mask, slim_int in_wndflag);
TWWWPixelMap *TWave_MenuCompo_SubMenuImage(struct TWave_ *in_wave);
#ifdef WAVE_CONFIG_USE_RTL
TWWWPixelMap *TWave_MenuCompo_SubMenuRTLImage(struct TWave_ *in_wave);
#endif

TMenuCompoStyle *TMenuCompo_Style(TWnd self);
TMenuCompoStyle *TMenuCompo_SetStyle(TWnd self, TMenuCompoStyle *in_style);
TMenuCompoMode *TMenuCompo_Mode(TWnd self);
TMenuCompoMode *TMenuCompo_SetMode(TWnd self, TMenuCompoMode *in_mode);
void TMenuCompo_SetMinMaxWidth(TWnd self, slim_int in_minwidth, slim_int in_maxwidth);
void TMenuCompo_SetMinMaxHeight(TWnd self, slim_int in_minheight, slim_int in_maxheight);

slim_bool TMenuCompo_SeparatorNew(TWnd self, slim_int in_index);
slim_bool TMenuCompo_ItemNew(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_id, slim_int in_index);
slim_bool TMenuCompo_ItemNewWithFlag(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_id, slim_int in_index, slim_int in_flag);
void TMenuCompo_ItemDelete(TWnd self, slim_int in_id);
slim_int TMenuCompo_DoPopup(TWnd self, slim_int in_flag, slim_int in_x, slim_int in_y, TRect *in_bound);
slim_bool TMenuCompo_Layout(TWnd self, slim_int in_flag, slim_int in_x, slim_int in_y, TRect *in_bound);
void TMenuCompo_SetCurrentSelectedItemID(TWnd self, slim_int in_id);
slim_int TMenuCompo_CurrentSelectedItemID(TWnd self);

slim_int TMenuCompo_Items(TWnd self);
slim_bool TMenuCompo_ItemEnable(TWnd self, slim_int in_id);
void TMenuCompo_ItemSetEnable(TWnd self, slim_int in_id, slim_bool in_enable);
slim_bool TMenuCompo_ItemCheck(TWnd self, slim_int in_id);
void TMenuCompo_ItemSetCheck(TWnd self, slim_int in_id, slim_bool in_check);
slim_bool TMenuCompo_ItemID(TWnd self, slim_int in_index, slim_int *out_id);
slim_bool TMenuCompo_SetItemID(TWnd self, slim_int in_index, slim_int in_id);
void TMenuCompo_ItemLinkSubMenu(TWnd self, slim_int in_id, TWnd in_submenu);
void TMenuCompo_ItemUnlinkSubMenu(TWnd self, slim_int in_id);
void TMenuCompo_SetItemVisible(TWnd self, slim_int in_id);
slim_bool TMenuCompo_ReplaceItemText(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_id);
void TMenuCompo_ItemSetImage(TWnd self, slim_int in_id, TWWWPixelMap *in_pixelmap);
TWWWPixelMap* TMenuCompo_ItemImage(TWnd self, slim_int in_id);
void TMenuCompo_ItemSetIndent(TWnd self, slim_int in_id, slim_int in_indent);
slim_int TMenuCompo_ItemIndent(TWnd self, slim_int in_id);
void TMenuCompo_SetImageSize(TWnd self, slim_int in_width, slim_int in_height);

TWnd TMenuCompo_SubMenu(TWnd self, slim_int in_id);
slim_bool TMenuCompo_IsSubMenu(TWnd self, slim_int in_id);

#define TMenuCompo_SubMenuImage(self) TWave_MenuCompo_SubMenuImage(TWnd_Wave((self)))
#ifdef WAVE_CONFIG_USE_RTL
#define TMenuCompo_SubMenuRTLImage(self) TWave_MenuCompo_SubMenuRTLImage(TWnd_Wave((self)))
#endif

/* ToolBar compo */
struct TToolBarCompoStyle_ {
	slim_int fMargin[SLIM_EDGES];
	slim_int fBorder;
};
typedef struct TToolBarCompoStyle_ TToolBarCompoStyle;

struct TDialogTemplate_;
TWndClass *TWave_ToolBarCompo_RegisterClass(struct TWave_ *in_wave);
void TWave_ToolBarCompo_UnregisterClass(struct TWave_ *in_wave);
TWnd TWave_ToolBarCompo_New(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, struct TDialogTemplate_ *in_tmpl);
TWnd TWave_ToolBarCompo_NewWithFlag(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, struct TDialogTemplate_ *in_tmpl, slim_int in_wndflag_mask, slim_int in_wndflag);
slim_bool TToolBarCompo_SetTemplate(TWnd self, struct TDialogTemplate_ *in_tmpl);
struct TDialogTemplate_ * TToolBarCompo_Template(TWnd self);
slim_int TToolBarCompo_FocusItem(TWnd self);
slim_bool TToolBarCompo_SetFocusItem(TWnd self, slim_int in_focus);
slim_bool TToolBarCompo_PreserveFocus(TWnd self, slim_bool in_flag);

/* Table compo */
struct TTableCompoStyle_ {
	slim_int fMargin[SLIM_EDGES];
	slim_int fPadding[4];
	slim_int fVBorderWidth;
	slim_int fHBorderHeight;

	TColor fMarginColor;
	TColor fBorderColor;
	TColor fHeaderBackgroundColor;
	TColor fHeaderTextColor;

	TColor fItemBackgroundColor[4];
	TColor fItemTextColor[4];
};
typedef struct TTableCompoStyle_ TTableCompoStyle;

struct TTableCompoMode_ {
	slim_bool fDisableScrollBar;
	slim_bool fNoHideHScrollBar;
	slim_bool fNoHideVScrollBar;
};
typedef struct TTableCompoMode_ TTableCompoMode;

enum {
	WAVE_TABLECOMPO_FLAG_MULTISELECT = 1,
	WAVE_TABLECOMPO_FLAG_ROWSELECT = 2,
	WAVE_TABLECOMPO_FLAG_COLUMNSELECT = 4,
	WAVE_TABLECOMPO_FLAG_ROWHEADER = 8,
	WAVE_TABLECOMPO_FLAG_COLUMNHEADER = 16,

	WAVE_TABLECOMPO_FLAGS
};

enum {
	WAVE_TABLECOMPO_SFLAG_TOGGLE = 1,
	WAVE_TABLECOMPO_SFLAG_CLEARALL = 2,
	WAVE_TABLECOMPO_SFLAG_ALLROW = 4,
	WAVE_TABLECOMPO_SFLAG_ALLCOLUMN = 8,

	WAVE_TABLECOMPO_SFLAGS
};

enum {
	WAVE_TABLECOMPO_CFLAG_HA_RIGHT = 1,
	WAVE_TABLECOMPO_CFLAG_HA_CENTER = 2,
	WAVE_TABLECOMPO_CFLAG_VA_BOTTOM = 4,
	WAVE_TABLECOMPO_CFLAG_VA_CENTER = 8,

	WAVE_TABLECOMPO_CFLAG_IHA_RIGHT = 16,
	WAVE_TABLECOMPO_CFLAG_IVA_BOTTOM = 32,
	WAVE_TABLECOMPO_CFLAG_IVA_CENTER = 64,

	WAVE_TABLECOMPO_CFLAG_COLOR = 128,
	WAVE_TABLECOMPO_CFLAG_IMAGE_FOLLOWINDENT = 256,

	WAVE_TABLECOMPO_CFLAGS
};

struct TTableCompoCellInfo_ {
	slim_int fIndent;
	slim_int fFlag;
	slim_int fStringLength;
	union {
		TString fTS;
		slim_char *fSS;
	} fString;
	TWWWPixelMap *fImage;
	TColor fBackgroundColor;
	TColor fItemTextColor;
};
typedef struct TTableCompoCellInfo_ TTableCompoCellInfo;

TWndClass *TWave_TableCompo_RegisterClass(struct TWave_ *in_wave);
void TWave_TableCompo_UnregisterClass(struct TWave_ *in_wave);
TTableCompoStyle *TWave_TableCompo_ClassStyle(struct TWave_ *in_wave);
TTableCompoStyle *TWave_TableCompo_ClassDefaultStyle(struct TWave_ *in_wave);
TTableCompoMode *TWave_TableCompo_ClassMode(struct TWave_ *in_wave);
TWndClassHandle TWave_TableCompo_ClassHandle(struct TWave_ *in_wave);
void TWave_TableCompo_MinSize(struct TWave_ *in_wave, TGUIStyle *in_wndstyle, TTableCompoStyle *in_style, slim_int *out_width, slim_int *out_height, slim_int *out_itemwidth, slim_int *out_itemheight);
TWnd TWave_TableCompo_New(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_flag, slim_bool (*in_callback)(TWnd, slim_int, slim_int, TTableCompoCellInfo *));
TWnd TWave_TableCompo_NewWithFlag(struct TWave_ *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_flag, slim_bool (*in_callback)(TWnd, slim_int, slim_int, TTableCompoCellInfo *), slim_int in_wndflag_mask, slim_int in_wndflag);
TTableCompoStyle *TTableCompo_Style(TWnd self);
TTableCompoStyle *TTableCompo_SetStyle(TWnd self, TTableCompoStyle *in_style);
TTableCompoMode *TTableCompo_Mode(TWnd self);
TTableCompoMode *TTableCompo_SetMode(TWnd self, TTableCompoMode *in_mode);
slim_bool TTableCompo_Attribute(TWnd self, slim_int *out_flag, slim_bool (**out_callback)(TWnd, slim_int, slim_int, TTableCompoCellInfo *));
slim_bool TTableCompo_SetAttribute(TWnd self, slim_int in_flag, slim_bool (*in_callback)(TWnd, slim_int, slim_int, TTableCompoCellInfo *));
slim_bool TTableCompo_ColumnNew(TWnd self, slim_int in_pos, slim_int in_width, slim_int in_flag);
slim_bool TTableCompo_ColumnDelete(TWnd self, slim_int in_pos);
slim_bool TTableCompo_ColumnAttribute(TWnd self, slim_int in_index, slim_int *out_width, slim_int *out_flag);
slim_bool TTableCompo_ColumnSetAttribute(TWnd self, slim_int in_index, slim_int in_width, slim_int in_flag);
slim_int TTableCompo_Columns(TWnd self);
slim_bool TTableCompo_RowNew(TWnd self, slim_int in_index, slim_int in_height, slim_int in_flag);
slim_bool TTableCompo_RowDelete(TWnd self, slim_int in_index);
slim_bool TTableCompo_RowAttribute(TWnd self, slim_int in_index, slim_int *out_height, slim_int *out_flag);
slim_bool TTableCompo_RowSetAttribute(TWnd self, slim_int in_index, slim_int in_height, slim_int in_flag);
slim_int TTableCompo_Rows(TWnd self);
slim_bool TTableCompo_Select(TWnd self, slim_int in_col, slim_int in_row, slim_int in_flag);
slim_bool TTableCompo_IsSelected(TWnd self, slim_int in_col, slim_int in_row);
slim_bool TTableCompo_CaretPos(TWnd self, slim_int *out_col, slim_int *out_row);
slim_bool TTableCompo_SetCaretPos(TWnd self, slim_int in_col, slim_int in_row);
slim_bool TTableCompo_UpdateScrollStatus(TWnd self);

slim_bool TTableCompo_CellByPosition(TWnd self, slim_int in_x, slim_int in_y, slim_int *out_c, slim_int *out_r);
slim_bool TTableCompo_EditMode(TWnd self);
slim_bool TTableCompo_SetEditMode(TWnd self, slim_bool in_editing);
#define TTableCompo_IsSelecting(self) TTableCompo_EditMode((self))
#define TTableCompo_SetSelecting(self, editing) TTableCompo_SetEditMode((self), (editing))
slim_bool TTableCompo_EnsureVisible(TWnd self, slim_int in_col, slim_int in_row);
slim_bool TTableCompo_TotalSize(TWnd self, slim_int *out_width, slim_int *out_height);
slim_bool TTableCompo_ScrollOffset(TWnd self, slim_int *out_hoff, slim_int *out_voff);
slim_bool TTableCompo_SetScrollOffset(TWnd self, slim_int in_hoff, slim_int in_voff);


/* Dialog Template support */
enum {
  WAVE_COMPO_TYPE_FILLRECT = 0,
  WAVE_COMPO_TYPE_FRAMERECT,
  WAVE_COMPO_TYPE_FRAME3DRECT,
  WAVE_COMPO_TYPE_ETCHEDRECT,
  WAVE_COMPO_TYPE_BITMAP,
  WAVE_COMPO_TYPE_LABEL,
  WAVE_COMPO_TYPE_BUTTON,
  WAVE_COMPO_TYPE_CHECKBOX,
  WAVE_COMPO_TYPE_RADIOBUTTON,
  WAVE_COMPO_TYPE_LIST,
  WAVE_COMPO_TYPE_CHOICE,
  WAVE_COMPO_TYPE_TEXTAREA,
  WAVE_COMPO_TYPE_TEXTFIELD,
  WAVE_COMPO_TYPE_PROGRESS,
  WAVE_COMPO_TYPE_TAB,
  WAVE_COMPO_TYPE_TABLE,
  WAVE_COMPO_TYPE_TOOLBAR,
  WAVE_COMPO_TYPE_MENU,

  WAVE_COMPO_TYPES
};

struct TDialogTemplateItem_ {
  slim_int fID;
  slim_int fType;
  slim_int fFlag;
  slim_opaque fParam;
  slim_char *fTitle;
  slim_int fFont;

  TRect fRect;
  slim_int fFocusMove[4];
  slim_int fSkinID;
  slim_int fRectType;
};
typedef struct TDialogTemplateItem_ TDialogTemplateItem;

struct TDialogTemplateItemLayout_ {
  slim_int fLayoutFlag;
  slim_int fLayoutTarget[4];	/* Wnd# to target */
};
typedef struct TDialogTemplateItemLayout_ TDialogTemplateItemLayout;

struct TDialogTemplate_ {
  slim_int fNumItems;
  slim_char *fTitle;
  TRect fRect;
  TDialogTemplateItem *fItems;
  TDialogTemplateItemLayout *fItemLayoutInfo;
  slim_int fSkinID ;
};
typedef struct TDialogTemplate_ TDialogTemplate;

slim_bool TWnd_AddItems(TWnd self, TDialogTemplate *in_template);
TWnd TWnd_FindItem(TWnd self, slim_int in_id, slim_int in_recurse_count);
slim_int TWnd_MoveItemFocus(TWnd self, TDialogTemplate *in_template, slim_int in_direction);

/* Bitmap Resource Structure */
enum {
	WAVE_PIXELMAP_RESOURCE_ARGB32,
	WAVE_PIXELMAP_RESOURCE_ARGB16,
	WAVE_PIXELMAP_RESOURCE_RGB16,
	WAVE_PIXELMAP_RESOURCE_RGB16MASK,
	WAVE_PIXELMAP_RESOURCE_ARGB12,
	WAVE_PIXELMAP_RESOURCE_INDEX8,
	WAVE_PIXELMAP_RESOURCE_INDEX4,
	WAVE_PIXELMAP_RESOURCE_INDEX2,
	WAVE_PIXELMAP_RESOURCE_INDEX1,
	WAVE_PIXELMAP_RESOURCE_RGAB16,
	WAVE_PIXELMAP_RESOURCE_TYPES
};

enum {
	WAVE_PIXELMAP_RESOURCE_SPECIAL32 = 100,
	WAVE_PIXELMAP_RESOURCE_SPECIAL32MASK,
	WAVE_PIXELMAP_RESOURCE_SPECIAL16,
	WAVE_PIXELMAP_RESOURCE_SPECIAL16MASK,
	WAVE_PIXELMAP_RESOURCE_SPECIAL8,
	WAVE_PIXELMAP_RESOURCE_SPECIAL8MASK,
	WAVE_PIXELMAP_RESOURCE_SPECIALTYPES
};

#define WAVE_PIXELMAP_RESOURCE_HOST_BYTEORDER 0x484f5354

#define WAVE_PIXELMAP_RESOURCE_FLAG_TRANSPARENT	0x0001
#define WAVE_PIXELMAP_RESOURCE_FLAG_MASK		0x0002

struct TPixelMapResource_ {
	slim_int fType;
	slim_int fAlignment;
	slim_int fWidth;
	slim_int fHeight;
	slim_int fPaletteEntry;
	slim_int fByteOrder;
	slim_int fFlag;
	slim_int fReserved1;
	slim_byte fPixels[1];
};
typedef struct TPixelMapResource_ TPixelMapResource;

/* Accelerator support */
struct TAccelerator_ {
	slim_int fKeyCode;
	slim_int fModifiers;
	slim_int fActionID;
};
typedef struct TAccelerator_ TAccelerator;
slim_bool TWnd_HandleAccelerators(TWnd self, TEvent *inout_event, TAccelerator *in_accel);
slim_bool TWnd_SetAccelerators(TWnd self, TAccelerator *in_accel);
slim_handle TWnd_Accelerators(TWnd self);

/* EDGE UTIL */
#define WAVE_EDGE_WIDTH(x) ((x)[SLIM_EDGE_LEFT] + (x)[SLIM_EDGE_RIGHT])
#define WAVE_EDGE_HEIGHT(x) ((x)[SLIM_EDGE_TOP] + (x)[SLIM_EDGE_BOTTOM])
#define	WAVE_EDGE_MAX(x)	(SLIM_MAX(SLIM_MAX((x)[SLIM_EDGE_LEFT], (x)[SLIM_EDGE_RIGHT]),SLIM_MAX((x)[SLIM_EDGE_TOP], (x)[SLIM_EDGE_BOTTOM])))
#define	WAVE_EDGE_MIN(x)	(SLIM_MIN(SLIM_MIN((x)[SLIM_EDGE_LEFT], (x)[SLIM_EDGE_RIGHT]),SLIM_MIN((x)[SLIM_EDGE_TOP], (x)[SLIM_EDGE_BOTTOM])))

/* Wave Context */

enum {
	WAVE_CLASSCONTEXT_GENERIC,
	WAVE_CLASSCONTEXT_DESKTOP,
	WAVE_CLASSCONTEXT_BUTTON,
	WAVE_CLASSCONTEXT_TEXTBOX,
	WAVE_CLASSCONTEXT_TAB,
	WAVE_CLASSCONTEXT_LABEL,
	WAVE_CLASSCONTEXT_MENU,
	WAVE_CLASSCONTEXT_CHOICE,
	WAVE_CLASSCONTEXT_LIST,
	WAVE_CLASSCONTEXT_STATIC,
	WAVE_CLASSCONTEXT_PROGRESS,
	WAVE_CLASSCONTEXT_DIALOG,
	WAVE_CLASSCONTEXT_TABLE,
	WAVE_CLASSCONTEXT_TOOLBAR,

	WAVE_CLASSCONTEXTS
};

typedef TOpaqueArray TScreenArray;
typedef TOpaqueArray TSkinCache;

struct TWave_ {
	/* default font and charset */
	TString fFontFamily;
	TFontStyle fFontStyle;
	TFont fFont;
	slim_int fCharset;

	/* GUIStyle */
	TGUIStyle fGUIStyle;

	/* graphics */
	TScreenArray fScreens;
	TScreen *fPrimaryScreen;
	TWWWPixelMapClassPool fWWWPixelMapClassPool;

	/* WindowClass */
	TWndClassHeader	fWndClasses[WAVE_CONFIG_MAX_WNDCLASS];
	TWndClass fGenericWndClass;
	TWndClassHandle fGenericWndClassHandle;

	/* windows */
	TWnd fWndTree;
	TWnd fActiveDesktopWnd;	/* active desktop */
	TWnd fActiveWnd;
	TWnd fFocusWnd;
	TWnd fCaptureWnd;
	TWnd fFrameCaptureWnd;
	slim_bool fCancelModalState;
	slim_opaque fCancelModalStateResult;
	TWndScrollState fScrollState;
	TWndBorderState fBorderState;

	/* cursor */
	TCursorShapeList fCursorShapes;
	TCursorState fCursorState;
	TCursorShape fCursorShape;
	slim_int fCursorDisplayed;
	TWWWPixelMap fCursorBackPixels;

	/* event */
	slim_bool fSuspending;
	TSpecList fEventQueueList;
	TSpecList fWndTimerList;
	slim_int fWndTimerListSemaphore;
	slim_int fLastMouseMoveTime;
	slim_int fLastMouseMoveX;
	slim_int fLastMouseMoveY;
	slim_int fMouseMoveRate;
	slim_bool fForcePeriodicMouseMove;
	slim_int fMainMouseButton;
	EventCommandProcList *fEventCommandProcList;
	slim_int fMaxPaintDelay;
	slim_int fLastPaintTime;
	slim_int fLockScreen;
	slim_int fLastWndTimerCheckTime;
	slim_int fMinWndTimer;
	slim_bool (*fEventFilterProc)(struct TWave_ *in_wave, TEvent *inout_event);
	slim_int  (*fModalProgressProc)(struct TWave_ *in_wave, slim_opaque in_arg);
	slim_opaque fModalProgressArg;
	void (*fScreenStateCallbackProc)(struct TWave_ *in_wave, TScreen *in_screen, slim_int in_state);
	slim_int fScreenStateCallbackMask;
	void (*fCalc3DColorProc)(struct TWave_ *in_wave, TColor in_base, slim_bool in_raise, TColor *out_lt, TColor *out_rb);
	TWaveSystemPeerInterface fPeerProc;

	/* skin */
	TSkinCache fSkinCache;

	/* class contexts */
	slim_opaque (*fClassContexts);
};
typedef struct TWave_ TWave;

#define	TWave_ClassContext(wave, ctx) (wave->fClassContexts[ctx])
#define	TWave_SetClassContext(wave, ctx, v) (wave->fClassContexts[ctx] = v)

slim_bool wave_init_global_variables(void);
void wave_tidy_global_variables(void);

SLIM_END_C_LINKAGE

#endif
