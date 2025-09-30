/*
	profile.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBNF_PROFILE_H___PRIVATE
#define SLIM_LIBNF_PROFILE_H___PRIVATE

SLIM_BEGIN_C_LINKAGE

#define	SLIM_PROFILE_PATH_SEPARATOR SLIM_C('/')

enum {
	SLIM_PROFILE_TYPE_INTEGER,
	SLIM_PROFILE_TYPE_STRING,
	SLIM_PROFILE_TYPE_BINARY,
	SLIM_PROFILE_TYPE_MULTISTRING
};

/* Internal Data struct for profile library */
struct TMultiString_ {
	slim_int fSize;
	TString *fArray;
};

struct TProfileKey_ {
	struct TProfileKey_ *fNext;

	slim_int fType;
	TString fKeyName;
	slim_int fSize;
	union {
		slim_int fInteger;
		TString fString;
		slim_vhandle fBinary;
		struct TMultiString_ fMultiString;
	} fValue;
};

struct TProfileSection_ {
	struct TProfileSection_ *fParent;
	struct TProfileSection_ *fChildren;
	struct TProfileSection_ *fNext;

	TString fSectionName;
	slim_int fSize;
	slim_int fSizeToLoad;
	struct TProfileKey_ fKeys;
};

typedef struct TProfile_ {
	slim_int fUseCheckSum;
	slim_bool fDirtyFlag;

	struct TProfileSection_ fSectionList;
	struct {
		struct TProfile_ *fProfile;
		struct TProfileSection_ *fCurrentSection;
	} fSectionRef;

	slim_opaque (*fOpenFileProc)(slim_char *in_fname, slim_int in_flag);
	void (*fCloseFileProc)(slim_opaque fd);
	slim_int (*fWriteFileProc)(slim_opaque fd, void *buf, slim_int sz);
	slim_int (*fReadFileProc)(slim_opaque fd, void *header, slim_int sz);
} TProfile;


SLIM_END_C_LINKAGE

#endif /* SLIM_LIBNF_PROFILE_H__ */
