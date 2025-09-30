/*
	domevent.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_DOMEVENT_H
#define SLIM_WWW_DOMEVENT_H

SLIM_BEGIN_C_LINKAGE

#ifdef STB_PATCHES_ST20
sii_wchar * DOM1EventInfo_GetEventName(slim_int event_id);
slim_int DOM1EventInfo_GetEventNameLen(slim_int event_id);
slim_int DOM1EventInfo_GetEventId(sii_wchar* in_s, slim_int in_slen);
#endif

#ifdef SLIM_CONFIG_DOM

struct iTDOMEvent_ {
	slim_int fFlag;
	slim_int fModule;
	TBrowserPane *fPane;
	TPageEvent fPageEvent;
#ifdef SLIM_CONFIG_LOOM
	slim_int fEventPhase;
#endif
};
typedef struct iTDOMEvent_ iTDOMEvent;
typedef struct iTDOMEvent_ **TDOMEvent;

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE
#endif
