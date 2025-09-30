/*
	domevid.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_DOMEVID_H
#define SLIM_TOKEN_DOMEVID_H


SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_TKID_DOMEV_DOMFocusIn = 0,
	SLIM_TKID_DOMEV_DOMFocusOut,
	SLIM_TKID_DOMEV_DOMActivate,
	SLIM_TKID_DOMEV_click,
	SLIM_TKID_DOMEV_dblclick,
	SLIM_TKID_DOMEV_mousedown,
	SLIM_TKID_DOMEV_mouseup,
	SLIM_TKID_DOMEV_mouseover,
	SLIM_TKID_DOMEV_mousemove,
	SLIM_TKID_DOMEV_mouseout,
	SLIM_TKID_DOMEV_mousewheel,
	SLIM_TKID_DOMEV_contextmenu,
	SLIM_TKID_DOMEV_load,
	SLIM_TKID_DOMEV_unload,
	SLIM_TKID_DOMEV_abort,
	SLIM_TKID_DOMEV_error,
	SLIM_TKID_DOMEV_select,
	SLIM_TKID_DOMEV_change,
	SLIM_TKID_DOMEV_submit,
	SLIM_TKID_DOMEV_reset,
	SLIM_TKID_DOMEV_focus,
	SLIM_TKID_DOMEV_blur,
	SLIM_TKID_DOMEV_resize,
	SLIM_TKID_DOMEV_scroll,
	SLIM_TKID_DOMEV_wml_action,
	SLIM_TKID_DOMEV_pick,
	SLIM_TKID_DOMEV_keypress,
	SLIM_TKID_DOMEV_keydown,
	SLIM_TKID_DOMEV_keyup,
	SLIM_TKID_DOMEV_script_scheme,
	SLIM_TKID_DOMEV_smil_begin,
	SLIM_TKID_DOMEV_smil_end,
	SLIM_TKID_DOMEV_DOMMouseScroll,
	SLIM_TKID_DOMEV_user,
#ifdef SLIM_CONFIG_USE_HBBTV
	SLIM_TKID_DOMEV_StreamEvent,
	SLIM_TKID_DOMEV_FullScreenChange,
	SLIM_TKID_DOMEV_ChannelChangeError,
	SLIM_TKID_DOMEV_PlayStateChange,
	SLIM_TKID_DOMEV_ChannelChangeSucceeded,
	SLIM_TKID_DOMEV_LowMemory,
	SLIM_TKID_DOMEV_ApplicationLoaded,
	SLIM_TKID_DOMEV_ApplicationUnloaded,
	SLIM_TKID_DOMEV_DownloadStateChange,
	SLIM_TKID_DOMEV_PlaySpeedChanged,
	SLIM_TKID_DOMEV_PlayPositionChanged,
	SLIM_TKID_DOMEV_RecordingEvent,
	SLIM_TKID_DOMEV_ProgrammesChanged,
	SLIM_TKID_DOMEV_ParentalRatingChange,
	SLIM_TKID_DOMEV_ParentalRatingError,
	SLIM_TKID_DOMEV_DRMMessageResult,
#endif /*SLIM_CONFIG_USE_HBBTV*/
	SLIM_TKID_DOMEV_ENUMS
};

#define SLIM_TOKEN_DOMEV_TOKENS SLIM_TKID_DOMEV_ENUMS
#define SLIM_TOKEN_DOMEV_ENUMS SLIM_TKID_DOMEV_ENUMS


SLIM_END_C_LINKAGE
#endif
