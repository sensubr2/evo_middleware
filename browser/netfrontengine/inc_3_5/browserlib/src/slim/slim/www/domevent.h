/*
	domevent.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_DOMEVENT_H
#define SLIM_WWW_DOMEVENT_H

SLIM_BEGIN_C_LINKAGE


struct iTDOMEvent_ {
	slim_int fFlag;
	slim_int fModule;
	TBrowserPane *fPane;
	TPageEvent fPageEvent;
};
typedef struct iTDOMEvent_ iTDOMEvent;
typedef struct iTDOMEvent_ **TDOMEvent;

SLIM_END_C_LINKAGE
#endif
