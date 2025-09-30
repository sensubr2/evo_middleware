/*
	windw3pn.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef WINDOW_3PN_H
#define WINDOW_3PN_H

SLIM_BEGIN_C_LINKAGE

typedef struct iTWindow3PN_ **TWindow3PN;
typedef struct iTWindow3PN_ iTWindow3PN;

struct TMultiCast_ {
	TString	fName;
};
typedef struct TMultiCast_ TMultiCast;

struct TPolling_ {
	TString	fNotifyID;
};
typedef struct TPolling_ TPolling;

struct iTWindow3PN_ {
	slim_int	fType;
	TURLString	fNotifyURL;
	slim_int	fPriority;
	TAWSWindow	fWindow;
	union {
		TMultiCast	Multi;
		TPolling	Poll;
	} u;
};

#define Window3PN_New0() ((TWindow3PN)slim_handle_alloc(sizeof(iTWindow3PN)))
#define TWindow3PN_Delete0(self) (slim_handle_free((slim_handle)(self)))
#define TWindow3PN_Lock(self) ((iTWindow3PN *)slim_handle_lock((slim_handle)(self)))
#define TWindow3PN_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TWindow3PN_Locate(self) ((iTWindow3PN *)slim_handle_locate((slim_handle)(self)))
#define TWindow3PN_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

/* (TWindow3PN)->fType */
enum {
	SLIM_3PN_WINDOW_TYPE_MULTICAST
	, SLIM_3PN_WINDOW_TYPE_POLLING
	, SLIM_3PN_WINDOW_TYPES
};

/* (TWindow3PN)->fPriority */
/* big value means high priority */
enum {
	SLIM_3PN_PRIORITY_NONE
	, SLIM_3PN_PRIORITY_GENERAL
	, SLIM_3PN_PRIORITY_INFO
	, SLIM_3PN_PRIORITY_WARNING
	, SLIM_3PN_PRIORITY_FAULT
	, SLIM_3PN_PRIORITY_EMERGENCY
	, SLIM_3PN_PRIORITYS
};

slim_bool TStandardBrowser_3PN_Initialize(slim_opaque self);
void TStandardBrowser_3PN_Finalize(slim_opaque self);
void StandardBrowser_3PN_Multi_Process(slim_opaque self);
void TStandardBrowser_3PN_Close_Window(slim_opaque self, TURLString in_url);
void StandardBrowser_3PN_Delete_Window(slim_opaque self, TAWSWindow in_wnd);
slim_bool TStandardBrowser_3PN_Add_Window(slim_opaque self, slim_int in_type, TURLString in_url, slim_int in_priority, TAWSWindow in_wnd, TString in_name, TString in_id);
TString TStandardBrowser_3PN_Poll_LastNotifyID(slim_opaque self);
TAWSWindow TStandardBrowser_3PN_CheckPriority(slim_opaque self, slim_int in_priority);
hEBLPanel TStandardBrowser_3PN_OpenNewTab(slim_opaque self);
void TStandardBrowser_3PN_ActiveWindow(slim_opaque self, TAWSWindow in_wnd);

SLIM_END_C_LINKAGE

#endif /* WINDOW_3PN_H */
