/*
	brwjad.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef BRWJAD_H
#define BRWJAD_H

#ifdef BROWSERLIB_CONFIG_USE_JAD

SLIM_BEGIN_C_LINKAGE

#define SLIM_JAD_MIME_USER_EXTEND_ID_START (0x00080000)

enum {
	SLIM_MIME_APPLICATION_VND_OMA_DD_XML = SLIM_JAD_MIME_USER_EXTEND_ID_START,	/* application/vnd.oma.dd+xml .dd */
	SLIM_MIME_TEXT_VND_SUN_J2ME_APP_DESCRIPTOR,	/* text/vnd.sun.j2me.app-descriptor .jad */
	SLIM_MIME_APPLICATION_JAVA_ARCHIVE			/* application/java-archive .jar */
};

#define JAD_PLUGIN_NAME SLIM_T("jad plugin")
#define JAD_PLUGIN_DESC SLIM_T("jad plugin")
#define JAD_PLUGIN_CLASSID SLIM_T("x-oma-application:java-ams")
#define JAD_PLUGIN_MIMETYPE SLIM_T("text/vnd.sun.j2me.app-descriptor|application/vnd.sun.jad")
#define JAD_PLUGIN_SUFFIX SLIM_T("jad|jad")
#define JAD_PLUGIN_FILEOPENNAME SLIM_T("|")

struct TElementAttrsInfo_ {
	slim_int fArgc;
	slim_char **fArgn;
	slim_char **fArgv;
};
typedef struct TElementAttrsInfo_ TElementAttrsInfo;

struct TJAMAttrsInfo_ {
	TElementAttrsInfo *fObjectAttrsInfo;
	slim_char *fBaseURL;
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
};
typedef struct TJAMAttrsInfo_ TJAMAttrsInfo;

SLIM_END_C_LINKAGE

#endif /* BROWSERLIB_CONFIG_USE_JAD */

#endif /* BRWJAD_H */
