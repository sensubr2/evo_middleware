/*
	pref.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBNF_PREF_H___PRIVATE
#define SLIM_LIBNF_PREF_H___PRIVATE

SLIM_BEGIN_C_LINKAGE

struct TPrefData_ {
	slim_int fType;
	union {
		slim_int fInteger;
		TString fString;
		slim_vhandle fBinary;
	} fValue;
};
typedef struct TPrefData_ TPrefData;

struct TPref_ {
	TString fRootSection;
	TProfile *fProfile;
	TProfile fCurrent;
};
typedef struct TPref_ TPref;

struct TPrefItem_ {
  slim_int fPref;		/* 0: Common, 1: User, 2: Network */
  slim_char *fSection;
  slim_char *fName;

  slim_int fItemID;

  slim_int fParameterType;
  slim_opaque fDefault;

  slim_bool (*fConvertProc)(struct TPrefItem_ *in_param, slim_opaque in_control, TPrefData *inout_val, slim_int in_direction);
  slim_opaque fReserved;
};
typedef struct TPrefItem_ TPrefItem;

enum {
	PARAMETER_UPDATE_SAVE = slim_false,
	PARAMETER_UPDATE_LOAD = slim_true
};

struct TPrefSignal_{
	void *fSource;
	slim_int fID;
	slim_opaque fData;
};
typedef struct TPrefSignal_ TPrefSignal;

struct TPrefSignalSlot_{
	TTree	fSignalTree;
};
typedef struct TPrefSignalSlot_ TPrefSignalSlot;

struct TPrefSet_ {
	TPref **fPrefs;
	slim_int fnItems;
	TPrefItem *fItems;
	TPrefSignalSlot fSignalSlot;

	slim_opaque (*fFindItemProc)(struct TPrefSet_ *in_prefset, slim_opaque in_wnd, struct TPrefItem_ *in_prefitem);
	slim_bool (*fConvertProc)(struct TPrefItem_ *in_param, slim_opaque in_control, TPrefData *inout_val, slim_int in_direction);
};
typedef struct TPrefSet_ TPrefSet;

typedef void (*TPrefSignalReceiveProc)(TPrefSet *self, slim_opaque in_receiver, TPrefSignal *in_signal);

struct TPrefSignalReceiver_{
	slim_opaque	fReceiver;
	TPrefSignalReceiveProc fProc;
};
typedef struct TPrefSignalReceiver_ TPrefSignalReceiver;

enum {
	PREF_SIGNAL_VALUECHANGED,
	PREF_SIGNAL_ALLCHANGED,

	PREF_SIGNALS
};

SLIM_END_C_LINKAGE

#endif /* SLIM_LIBNF_PREF_H__ */

