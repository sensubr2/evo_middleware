/*
	smilctrl.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef _SMIL_CTRL_H_
#define _SMIL_CTRL_H_

SLIM_BEGIN_C_LINKAGE

/*
 * predefined test attributes
 */
enum {
	SLIM_SMIL_TEST_ATTR_SYSTEM_AUDIO_DESC = 0,      /* systemAudioDesc           */
	SLIM_SMIL_TEST_ATTR_SYSTEM_BITRATE,             /* systemBitrate             */
	SLIM_SMIL_TEST_ATTR_SYSTEM_CAPTIONS,            /* systemCaptions            */
	SLIM_SMIL_TEST_ATTR_SYSTEM_COMPONENT,           /* systemComponent           */
	SLIM_SMIL_TEST_ATTR_SYSTEM_CPU,                 /* systemCPU                 */
	SLIM_SMIL_TEST_ATTR_SYSTEM_LANGUAGE,            /* systemLanguage            */
	SLIM_SMIL_TEST_ATTR_SYSTEM_OPERATING_SYSTEM,    /* systemOperatingSystem     */
	SLIM_SMIL_TEST_ATTR_SYSTEM_OVERDUB_OR_SUBTITLE, /* systemOverdubOrSubtitle   */
	SLIM_SMIL_TEST_ATTR_SYSTEM_OVERDUB_OR_CAPTION,  /* system-overdub-or-caption */
	SLIM_SMIL_TEST_ATTR_SYSTEM_REQUIRED,            /* systemRequired            */
	SLIM_SMIL_TEST_ATTR_SYSTEM_SCREEN_DEPTH,        /* systemScreenDepth         */
	SLIM_SMIL_TEST_ATTR_SYSTEM_SCREEN_SIZE,         /* systemScreenSize          */
	SLIM_SMIL_TEST_ATTRS
};

/*
 * values for predefined test attributes
 */
enum {
	SLIM_SMIL_TEST_VALUE_ENUM_ON,
	SLIM_SMIL_TEST_VALUE_ENUM_OFF,
	SLIM_SMIL_TEST_VALUE_ENUM_OVERDUB,
	SLIM_SMIL_TEST_VALUE_ENUM_SUBTITLE,
	SLIM_SMIL_TEST_VALUE_ENUM_CAPTION
};

/*
 * test value tuple
 */
enum {
	SLIM_SMIL_TEST_VALUE_TYPE_ENUM,
	SLIM_SMIL_TEST_VALUE_TYPE_INTEGER,
	SLIM_SMIL_TEST_VALUE_TYPE_INTEGERPAIR,
	SLIM_SMIL_TEST_VALUE_TYPE_STRING,
	SLIM_SMIL_TEST_VALUE_TYPE_STRINGLIST,
	SLIM_SMIL_TEST_VALUE_TYPES
};

struct TSMILTestValueTuple_Object_ {
	slim_int fType;
};
typedef struct TSMILTestValueTuple_Object_ TSMILTestValueTuple_Object;

struct TSMILTestValueTuple_Enum_ {
	slim_int  fType;
	slim_bool fIsDefined;
	slim_int  fEnum;
};
typedef struct TSMILTestValueTuple_Enum_ TSMILTestValueTuple_Enum;

struct TSMILTestValueTuple_Integer_ {
	slim_int  fType;
	slim_bool fIsDefined;
	slim_int  fInteger;
};
typedef struct TSMILTestValueTuple_Integer_ TSMILTestValueTuple_Integer;

struct TSMILTestValueTuple_IntegerPair_ {
	slim_int  fType;
	slim_bool fIsDefined;
	slim_int  fInteger1;
	slim_int  fInteger2;
};
typedef struct TSMILTestValueTuple_IntegerPair_ TSMILTestValueTuple_IntegerPair;

struct TSMILTestValueTuple_String_ {
	slim_int fType;
	TString  fString;
};
typedef struct TSMILTestValueTuple_String_ TSMILTestValueTuple_String;

struct TSMILTestValueTuple_StringList_ {
	slim_int fType;
	slim_pix fRoot;
};
typedef struct TSMILTestValueTuple_StringList_ TSMILTestValueTuple_StringList;

struct TSMILTestValue_StringListEntry_ {
	TString fString;
};
typedef struct TSMILTestValue_StringListEntry_ TSMILTestValue_StringListEntry;

union TSMILTestValueTuple_ {
	TSMILTestValueTuple_Object      uObject;
	TSMILTestValueTuple_Enum        uEnum;
	TSMILTestValueTuple_Integer     uInteger;
	TSMILTestValueTuple_IntegerPair uIntegerPair;
	TSMILTestValueTuple_String      uString;
	TSMILTestValueTuple_StringList  uStringList;
};
typedef union TSMILTestValueTuple_ TSMILTestValueTuple;


/*
 * TSMILTestValueDB
 */
struct TSMILTestValueDB_ {
	TTree fAllocator;
	TSMILTestValueTuple fValues[SLIM_SMIL_TEST_ATTRS];
};
typedef struct TSMILTestValueDB_ TSMILTestValueDB;

SLIM_END_C_LINKAGE
#endif
